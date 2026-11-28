#include "scene_resources.h"

#include <QDir>
#include <QDirIterator>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QMap>

namespace ruby {

namespace {

QStringList looseResourceRoots(const QString& sceneDir, const QString& workspace) {
    if (workspace.isEmpty()) return {};
    const auto root = QDir(workspace).canonicalPath();
    const auto relative = QDir(root).relativeFilePath(sceneDir);
    if (root.isEmpty() || QDir::isAbsolutePath(relative) || relative == ".." || relative.startsWith("../"))
        return {};

    QStringList ancestors{sceneDir};
    for (QDir dir(sceneDir); dir.absolutePath() != root && dir.cdUp(); )
        ancestors.prepend(dir.absolutePath());

    QStringList roots;
    const auto add = [&roots](const QString& candidate) {
        const auto path = QDir(candidate).canonicalPath();
        if (path.isEmpty()) return;
        roots.removeAll(path);
        roots.append(path);
    };
    add(root);
    for (const auto& ancestor : ancestors) {
        const QDir dir(ancestor);
        add(dir.filePath("assets/resources"));
        add(dir.filePath("resources"));
    }
    add(sceneDir);
    return roots;
}

} // namespace

SceneResources::SceneResources() = default;
SceneResources::~SceneResources() = default;

QStringList SceneResources::lookupDirectories(const QString& scenePath, const QString& workspace,
                                                const QString& fallback) {
    const auto sceneDir = QFileInfo(scenePath).absoluteDir().canonicalPath();
    auto layers = looseResourceRoots(sceneDir, workspace);
    if (layers.isEmpty() && !sceneDir.isEmpty()) layers.append(sceneDir);
    QStringList paths;
    const auto add = [&](const QString& path) {
        const auto canonical = path.isEmpty() ? QString() : QDir(path).canonicalPath();
        if (!canonical.isEmpty() && !paths.contains(canonical)) paths.append(canonical);
    };
    for (auto it = layers.crbegin(); it != layers.crend(); ++it) {
        add(*it);
        const QDir root(*it);
        for (const auto* child : {"libraries", "models", "textures"})
            add(root.filePath(QLatin1String(child)));
    }
    add(fallback);
    return paths;
}

bool SceneResources::prepare(const QString& scenePath, const QStringList& baseCandidates,
                             const QString& projectResources, bool requireGameResources, QString& error,
                             const QString& looseRoot) {
    const QFileInfo scene(scenePath);
    if (!scene.isFile()) {
        error = QObject::tr("Cannot open %1").arg(scenePath);
        return false;
    }
    const QString sceneDir = scene.absoluteDir().canonicalPath();
    const auto layers = looseResourceRoots(sceneDir, looseRoot);
    QStringList candidates{sceneDir};
    for (auto it = layers.crbegin(); it != layers.crend(); ++it)
        candidates.append(*it);
    candidates.append(baseCandidates);
    QString base;
    for (const QString& candidate : candidates) {
        if (candidate.isEmpty()) continue;
        QDir dir(candidate);
        if (dir.exists("menu.scene") && dir.exists("game_common_atlas.atlas")) {
            base = dir.canonicalPath();
            break;
        }
    }
    if (base.isEmpty() && requireGameResources) {
        error = QObject::tr("Choose a game assets folder from Run > Game Assets, then launch the scene again.");
        return false;
    }
    const QString project = projectResources.isEmpty() ? QString() : QDir(projectResources).canonicalPath();
    const QString authoringDirectory = project.isEmpty() ? sceneDir : project;
    if (layers.size() <= 1 && (base.isEmpty() || sceneDir == base) &&
        (project.isEmpty() || project == sceneDir)) {
        m_staging.reset();
        m_directory = sceneDir;
        m_authoringDirectory = authoringDirectory;
        return true;
    }

    auto staging = std::make_unique<QTemporaryDir>();
    const QString resources = staging->filePath("assets/resources");
    if (!staging->isValid() || !QDir().mkpath(resources)) {
        error = QObject::tr("Cannot prepare the game's temporary resource directory.");
        return false;
    }
    QMap<QString, QString> files;
    const auto includeFile = [&](const QString& relative, const QString& path) {
        files.insert(relative, path);
        if (layers.isEmpty()) return;
        const auto suffix = QFileInfo(relative).suffix();
        const auto lower = suffix.toLower();
        if (suffix != lower && (lower == "scl" || lower == "pod" || lower == "glb") &&
            !QFileInfo(path.chopped(suffix.size()) + lower).isFile()) {
            files.insert(relative.chopped(suffix.size()) + lower, path);
        }
    };
    const auto includeTree = [&includeFile](const QString& root, const QString& prefix) {
        if (root.isEmpty()) return;
        QDir dir(root);
        QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            includeFile(prefix + dir.relativeFilePath(path), path);
        }
    };
    if (!base.isEmpty()) {
        const QDir assetDir = QFileInfo(base).dir();
        includeTree(assetDir.filePath("fonts"), "fonts/");
        includeTree(assetDir.filePath("music"), "music/");
        if (!layers.contains(base)) {
            if (assetDir.dirName() == "assets")
                includeTree(assetDir.filePath("worlds"), "resources/worlds/");
            includeTree(base, "resources/");
        }
    }
    if (!project.isEmpty() && project != base && !layers.contains(project)) includeTree(project, "resources/");
    // Loose scenes can sit beside local templates and models. Only traverse a
    // designated resources tree, since a loose file can also live in HOME.
    if (!layers.isEmpty()) {
        for (const auto& layer : layers) {
            const QDir dir(layer);
            if (dir.dirName().compare("resources", Qt::CaseInsensitive) == 0) {
                const auto assets = QFileInfo(layer).dir();
                if (assets.dirName() == "assets")
                    includeTree(assets.filePath("worlds"), "resources/worlds/");
                includeTree(layer, "resources/");
                continue;
            }
            for (const auto& entry : dir.entryInfoList(QDir::Files | QDir::Readable))
                includeFile("resources/" + entry.fileName(), entry.absoluteFilePath());
            for (const auto* child : {"models", "textures", "libraries", "worlds", "scenes", "sounds"})
                includeTree(dir.filePath(child), "resources/" + QString::fromLatin1(child) + "/");
        }
    } else if (sceneDir != project && sceneDir != base) {
        if (QFileInfo(sceneDir).fileName() == "resources")
            includeTree(sceneDir, "resources/");
        else {
            includeTree(QDir(sceneDir).filePath("models"), "resources/models/");
            QDirIterator ancillary(sceneDir, {"*.tex", "*.pvr", "*.png", "*.scl", "*.glb", "*.pod"}, QDir::Files);
            while (ancillary.hasNext()) {
                const QString path = ancillary.next();
                files.insert("resources/" + QFileInfo(path).fileName(), path);
            }
        }
    }
    files.insert("resources/" + scene.fileName(), scene.absoluteFilePath());
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QString dest = staging->filePath("assets/" + it.key());
        bool ready = QDir().mkpath(QFileInfo(dest).absolutePath());
#ifdef Q_OS_UNIX
        if (ready) ready = QFile::link(it.value(), dest);
#else
        if (ready) ready = QFile::copy(it.value(), dest);
#endif
        if (!ready) {
            error = QObject::tr("Could not stage game resource %1").arg(it.key());
            return false;
        }
    }
    m_staging = std::move(staging);
    m_directory = resources;
    m_authoringDirectory = authoringDirectory;
    return true;
}

namespace {

QByteArray resourceDigest(const QString& path) {
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return file.open(QIODevice::ReadOnly) && hash.addData(&file) ? hash.result() : QByteArray();
}

bool sameFile(const QString& a, const QString& b) {
    const auto firstPath = QFileInfo(a).canonicalFilePath();
    if (!firstPath.isEmpty() && firstPath == QFileInfo(b).canonicalFilePath()) return true;
    const auto digest = resourceDigest(a);
    return !digest.isEmpty() && digest == resourceDigest(b);
}

} // namespace

QString SceneResources::publishModel(const QString& source, const QMap<QString, QString>& sidecars,
                                    QStringList& created, QString& error) const {
    const QDir output(m_authoringDirectory), staged(m_directory);
    const QFileInfo input(source);
    const auto extension = input.suffix().toLower();
    if (m_authoringDirectory.isEmpty() || !input.isFile() ||
        (extension != "pod" && extension != "glb")) {
        error = QObject::tr("The model must be a readable GLB or POD file.");
        return {};
    }
    if (extension == "glb") {
        // A model already visible through the scene's resource overlay needs
        // no copy. Keep the spelling the engine will look up on disk.
        for (const auto& root : {staged, output}) {
            const auto relative = root.relativeFilePath(input.absoluteFilePath());
            if (!QDir::isAbsolutePath(relative) && !relative.startsWith("../") &&
                relative.endsWith(".glb") && staged.exists(relative) &&
                sameFile(staged.filePath(relative), source))
                return relative.chopped(4);
        }
    }
    const QString stem = "models/" + input.completeBaseName();
    QString key = stem;
    const auto used = [&](const QString& path) {
        return staged.exists(path + ".glb") || staged.exists(path + ".pod") ||
               output.exists(path + ".glb") || output.exists(path + ".pod");
    };
    for (int suffix = 2; used(key); ++suffix) {
        const auto path = staged.filePath(key + ".glb");
        if (extension == "glb" && QFileInfo(path).isFile() && sameFile(path, source))
            return key;
        key = stem + "_" + QString::number(suffix);
    }
    auto files = sidecars;
    files.insert(key + "." + extension, source);
    return stageResources(files, created, error) ? key : QString();
}

bool SceneResources::stageResources(const QMap<QString, QString>& files, QStringList& created,
                                    QString& error) const {
    const QDir output(m_authoringDirectory), staged(m_directory);
    if (files.isEmpty()) return true;
    if (m_authoringDirectory.isEmpty()) {
        error = QObject::tr("This scene has no writable resource directory.");
        return false;
    }
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QString relative = QDir::cleanPath(it.key());
        if (relative.isEmpty() || relative != it.key() || QDir::isAbsolutePath(relative) ||
            relative == ".." || relative.startsWith("../") || relative.contains('\\')) {
            error = QObject::tr("Invalid resource path %1.").arg(it.key());
            break;
        }
        const auto target = output.filePath(relative);
        const auto overlay = staged.filePath(relative);
        if (QFile::exists(overlay)) {
            if (sameFile(overlay, it.value())) continue;
            error = QObject::tr("Resource %1 conflicts with an existing file.").arg(relative);
            break;
        }
        if (!QFile::exists(target)) {
            if (!QDir().mkpath(QFileInfo(target).absolutePath()) || !QFile::copy(it.value(), target)) {
                error = QObject::tr("Could not copy resource %1.").arg(relative);
                break;
            }
            created.append(target);
        } else if (!sameFile(target, it.value())) {
            error = QObject::tr("Resource %1 conflicts with an existing file.").arg(relative);
            break;
        }
        if (target != overlay) {
            bool ready = QDir().mkpath(QFileInfo(overlay).absolutePath());
#ifdef Q_OS_UNIX
            if (ready) ready = QFile::link(target, overlay);
#else
            if (ready) ready = QFile::copy(target, overlay);
#endif
            if (!ready) {
                error = QObject::tr("Could not stage resource %1.").arg(relative);
                break;
            }
            created.append(overlay);
        }
    }
    if (error.isEmpty()) return true;
    for (const auto& path : created)
        QFile::remove(path);
    created.clear();
    return false;
}

}
