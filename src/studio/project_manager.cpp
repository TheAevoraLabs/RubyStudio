// ============================================================================
// project_manager.cpp — Mod Project Management
// ============================================================================

#include "project_manager.h"
#include "platform/zip_archive.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSaveFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDateTime>
#include <QTextStream>
#include <QSettings>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QProcess>
#include <QCoreApplication>

namespace {
bool is_executable_file(const QString& path) {
    const QFileInfo file(path);
    return !path.isEmpty() && file.isFile() && file.isExecutable();
}
}

ProjectManager& ProjectManager::instance() {
    static ProjectManager inst;
    return inst;
}

ProjectManager::ProjectManager(QObject* parent) : QObject(parent) {}

QString ProjectManager::projects_base_dir() const {
    QString base = QDir::homePath() + "/SwordigoStudio/projects";
    QDir().mkpath(base);
    return base;
}

QString ProjectManager::recaver_executable() const {
    const QSettings settings("TheAevoraLabs", "RubyStudio");
    for (const auto& path : {settings.value("recaver_executable_path").toString(),
                             qEnvironmentVariable("RECAVER_BIN")}) {
        if (is_executable_file(path)) return QFileInfo(path).absoluteFilePath();
    }
    const QString app = QCoreApplication::applicationDirPath();
    for (const auto& folder : {app, QDir(app).filePath("../libexec")}) {
        for (const auto* name : {"run-stable.sh", "ReCaver-stable", "ReCaver", "ReCaver.exe", "recaver", "ReCaver-nightly"}) {
            const auto path = QDir(folder).filePath(QString::fromLatin1(name));
            if (is_executable_file(path)) return QFileInfo(path).absoluteFilePath();
        }
    }
    for (const auto* name : {"ReCaver", "recaver", "ReCaver-stable", "ReCaver-nightly"}) {
        const auto path = QStandardPaths::findExecutable(QString::fromLatin1(name));
        if (!path.isEmpty()) return path;
    }
    return {};
}

bool ProjectManager::choose_recaver_executable(QWidget* parent) {
    const auto current = recaver_executable();
    QString directory = current.isEmpty() ? QDir::homePath() : QFileInfo(current).absolutePath();
    for (;;) {
        const auto path = QFileDialog::getOpenFileName(parent, tr("Locate ReCaver Executable"),
                                                      directory, tr("All files (*)"));
        if (path.isEmpty()) return false;
        const QFileInfo file(path);
        if (!is_executable_file(path)) {
            directory = file.absolutePath();
            QMessageBox::warning(parent, tr("ReCaver"), tr("Choose an executable ReCaver binary or launcher script."));
            continue;
        }
        QSettings settings("TheAevoraLabs", "RubyStudio");
        settings.setValue("recaver_executable_path", file.absoluteFilePath());
        settings.sync();
        if (settings.status() == QSettings::NoError) return true;
        QMessageBox::warning(parent, tr("ReCaver"), tr("Could not save the ReCaver executable path."));
        return false;
    }
}

QString ProjectManager::normalized_game_resources(const QString& path) const {
    if (path.isEmpty()) return {};
    const QDir root(path);
    for (const auto& candidate : {root.absolutePath(), root.filePath("resources"),
                                  root.filePath("assets/resources")}) {
        const QDir dir(candidate);
        if (QFileInfo(dir.filePath("menu.scene")).isFile() &&
            QFileInfo(dir.filePath("game_common_atlas.atlas")).isFile())
            return dir.canonicalPath();
    }
    return {};
}

QString ProjectManager::vanilla_resources_dir() const {
    const QSettings settings("TheAevoraLabs", "RubyStudio");
    const QString app = QCoreApplication::applicationDirPath();
    const auto engine = recaver_executable();
    for (const auto& candidate : {settings.value("recaver_resources_path").toString(),
                                  qEnvironmentVariable("RECAVER_ASSETS"),
                                  engine.isEmpty() ? QString() : QFileInfo(engine).absolutePath(),
                                  app, QDir(app).filePath("../../resources"),
                                  QDir::current().filePath("resources"),
                                  QDir::home().filePath(".local/share/SwordigoStudio/vanilla_resources"),
                                  QDir::home().filePath("SwordigoStudio/resources")}) {
        const auto path = normalized_game_resources(candidate);
        if (!path.isEmpty()) return path + '/';
    }
    return {};
}

bool ProjectManager::set_game_resources(const QString& path) {
    const auto resources = normalized_game_resources(path);
    if (resources.isEmpty()) return false;
    QSettings("TheAevoraLabs", "RubyStudio").setValue("recaver_resources_path", resources);
    m_vanilla_hashes.clear();
    return true;
}

bool ProjectManager::is_project_directory(const QString& path) const {
    if (path.isEmpty()) return false;
    const QDir dir(path);
    return QFileInfo(dir.filePath("properties.toml")).isFile() ||
           QFileInfo(dir.filePath(".studio/project.json")).isFile() ||
           QFileInfo(dir.filePath("project.json")).isFile();
}

QString ProjectManager::studio_cache_dir() const {
    QString base;
    if (m_has_project && !m_current.local_path.isEmpty()) {
        base = m_current.local_path + ".studio/cache/";
    } else {
        base = QDir::homePath() + "/.local/share/SwordigoStudio/cache/";
    }
    QDir().mkpath(base);
    return base;
}

bool ProjectManager::is_vanilla_resource(const QString& path) const {
    const auto root = vanilla_resources_dir();
    return !path.isEmpty() && !root.isEmpty() && QFileInfo(path).absoluteFilePath().startsWith(root);
}

QString ProjectManager::project_resource_path_for_vanilla(const QString& vanilla_path) const {
    if (!m_has_project || !is_vanilla_resource(vanilla_path)) return {};
    const auto relative = QDir(vanilla_resources_dir()).relativeFilePath(vanilla_path);
    return QDir(m_current.local_path).filePath("resources/" + relative);
}

QString ProjectManager::sanitize_id(const QString& raw) const {
    QString s = raw.trimmed();
    static QRegularExpression re("[^a-zA-Z0-9._-]");
    s.replace(re, "_");
    return s;
}

bool ProjectManager::has_local_vanilla_resources() const {
    return !vanilla_resources_dir().isEmpty();
}

bool ProjectManager::write_properties_toml(const ModProject& proj) {
    QString toml_path = proj.local_path + "properties.toml";
    QSaveFile f(toml_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream s(&f);
    s << "[mod]\n";
    s << "# ID of the Mod\n";
    s << "id = \"" << proj.id << "\"\n";
    s << "# Name of the Mod\n";
    s << "name = \"" << proj.name << "\"\n";
    s << "# Version\n";
    s << "version = \"" << (proj.version.isEmpty() ? "1.0" : proj.version) << "\"\n";
    s << "# Description of the Mod (Supports custom MD)\n";
    s << "description = \"\"\"\n" << proj.description << "\n\"\"\"\n";
    s << "# Author of Mod\n";
    s << "author = \"" << proj.author << "\"\n";
    s.flush();
    return s.status() == QTextStream::Ok && f.commit();
}

QByteArray ProjectManager::compute_file_hash(const QString& file_path) const {
    QFile f(file_path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (hash.addData(&f)) return hash.result().toHex();
    return QByteArray();
}

void ProjectManager::load_vanilla_manifest(const QString& manifest_path) {
    m_vanilla_hashes.clear();
    QFile mf(manifest_path);
    if (!mf.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(mf.readAll());
    mf.close();
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        m_vanilla_hashes[it.key()] = it.value().toString();
    }
}

bool ProjectManager::is_file_modified(const QString& local_file) const {
    if (!m_has_project) return false;
    QDir res_dir(m_current.local_path + "resources");
    QString rel = res_dir.relativeFilePath(local_file);
    auto original = m_vanilla_hashes.value(rel).toLatin1();
    if (original.isEmpty()) {
        const auto root = vanilla_resources_dir();
        if (!root.isEmpty()) original = compute_file_hash(QDir(root).filePath(rel));
    }
    return original.isEmpty() || compute_file_hash(local_file) != original;
}

void ProjectManager::revert_to_vanilla(const QString& local_file) {
    if (!m_has_project) return;
    QDir res_dir(m_current.local_path + "resources");
    QString rel = res_dir.relativeFilePath(local_file);
    QString pristine = m_current.local_path + ".studio/vanilla_resources/" + rel;
    if (QFile::exists(pristine)) {
        QFile::remove(local_file);
        QFile::copy(pristine, local_file);
        emit statusMessage(QString("Reverted %1 to vanilla.").arg(rel), "success");
    }
}

bool ProjectManager::create_project(ModProject& proj, QString* out_error) {
    if (proj.id.isEmpty() || proj.id == "." || proj.id == ".." || sanitize_id(proj.id) != proj.id) {
        if (out_error) *out_error = tr("Enter a valid project ID.");
        return false;
    }
    const QDir projects(projects_base_dir());
    const QString root = projects.filePath(proj.id);
    if (!projects.mkdir(proj.id)) {
        if (out_error) *out_error = QFileInfo::exists(root) ? tr("A project already exists at %1.").arg(root) :
                                                            tr("Could not create %1.").arg(root);
        return false;
    }
    proj.local_path = root + '/';
    const auto fail = [&](const QString& error) {
        QDir(root).removeRecursively();
        if (out_error) *out_error = error;
        return false;
    };
    const QDir folder(root);
    if (!folder.mkdir("resources") || !folder.mkdir(".studio"))
        return fail(tr("Could not create the project folders."));
    if (!write_properties_toml(proj))
        return fail(tr("Could not save properties.toml."));

    // Store a local copy of the optional project icon.
    if (!proj.icon_path.isEmpty() && QFile::exists(proj.icon_path)) {
        QPixmap pm(proj.icon_path);
        if (!pm.isNull()) {
            QPixmap scaled = pm.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            scaled.save(proj.local_path + "icon.png", "PNG");
        }
    }

    // Save project metadata.
    QJsonObject json;
    json["id"]          = proj.id;
    json["name"]        = proj.name;
    json["version"]     = proj.version;
    json["description"] = proj.description;
    json["author"]      = proj.author;
    json["icon_path"]   = proj.icon_path;
    json["local_path"]  = proj.local_path;
    json["created_at"]  = QDateTime::currentDateTime().toString(Qt::ISODate);

    QSaveFile jf(proj.local_path + ".studio/project.json");
    const auto metadata = QJsonDocument(json).toJson(QJsonDocument::Indented);
    if (!jf.open(QIODevice::WriteOnly) || jf.write(metadata) != metadata.size() || !jf.commit())
        return fail(tr("Could not save project metadata."));
    // Also save copy in root for backwards compat
    QFile::copy(proj.local_path + ".studio/project.json", proj.local_path + "project.json");

    save_recent(proj);

    m_current     = proj;
    m_has_project = true;
    load_vanilla_manifest(proj.local_path + ".studio/manifest.json");
    emit projectOpened(proj);
    emit statusMessage(QString("Project '%1' created successfully.").arg(proj.name), "success");
    return true;
}

bool ProjectManager::open_project(const QString& local_path) {
    QString norm = local_path;
    if (!norm.endsWith('/')) norm += '/';

    QString json_path = norm + ".studio/project.json";
    if (!QFile::exists(json_path)) json_path = norm + "project.json";

    ModProject proj;
    if (QFile::exists(json_path)) {
        proj = load_project_json(json_path);
    } else if (QFile::exists(norm + "properties.toml")) {
        proj = load_properties_toml(norm + "properties.toml", norm);
    }
    if (proj.id.isEmpty()) return false;

    proj.local_path = norm;
    m_current       = proj;
    m_has_project   = true;

    // Ensure .studio/project.json is written and up to date
    QDir(norm).mkpath(".studio");
    QJsonObject json;
    json["id"]          = proj.id;
    json["name"]        = proj.name;
    json["version"]     = proj.version;
    json["description"] = proj.description;
    json["author"]      = proj.author;
    json["icon_path"]   = proj.icon_path;
    json["local_path"]  = proj.local_path;
    QFile jf(norm + ".studio/project.json");
    if (jf.open(QIODevice::WriteOnly)) {
        jf.write(QJsonDocument(json).toJson(QJsonDocument::Indented));
        jf.close();
    }

    // Load manifest
    load_vanilla_manifest(norm + ".studio/manifest.json");

    save_recent(proj);
    emit projectOpened(proj);
    emit statusMessage(QString("Project '%1' opened.").arg(proj.name), "info");
    return true;
}

void ProjectManager::close_project() {
    m_has_project = false;
    m_current     = ModProject{};
    m_vanilla_hashes.clear();
    emit projectClosed();
}

ModProject ProjectManager::load_properties_toml(const QString& path, const QString& local_path) {
    ModProject proj;
    proj.local_path = local_path;
    if (!proj.local_path.endsWith('/')) proj.local_path += '/';
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return proj;

    QString content = QString::fromUtf8(f.readAll());
    f.close();

    auto extract_val = [&](const QString& key) -> QString {
        QRegularExpression re(QString(R"raw(%1\s*=\s*"([^"]*)")raw").arg(key));
        auto m = re.match(content);
        if (m.hasMatch()) return m.captured(1).trimmed();
        return QString();
    };

    proj.id = extract_val("id");
    proj.name = extract_val("name");
    proj.version = extract_val("version");
    if (proj.version.isEmpty()) proj.version = "1.0";
    proj.author = extract_val("author");

    QRegularExpression desc_multi(R"raw(description\s*=\s*"""([\s\S]*?)""")raw");
    auto mm = desc_multi.match(content);
    if (mm.hasMatch()) {
        proj.description = mm.captured(1).trimmed();
    } else {
        proj.description = extract_val("description");
    }

    if (proj.id.isEmpty()) {
        proj.id = QFileInfo(proj.local_path).fileName();
    }
    if (proj.name.isEmpty()) proj.name = proj.id;

    if (QFile::exists(proj.local_path + "icon.png")) {
        proj.icon_path = proj.local_path + "icon.png";
    }

    return proj;
}

ModProject ProjectManager::load_project_json(const QString& path) {
    ModProject proj;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return proj;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) return proj;
    QJsonObject obj = doc.object();
    proj.id          = obj["id"].toString();
    proj.name        = obj["name"].toString();
    proj.version     = obj["version"].toString("1.0");
    proj.description = obj["description"].toString();
    proj.author      = obj["author"].toString();
    proj.icon_path   = obj["icon_path"].toString();
    proj.local_path  = obj["local_path"].toString();
    return proj;
}

QList<ModProject> ProjectManager::list_recent_projects() {
    QList<ModProject> result;
    QString base = projects_base_dir();
    QDir dir(base);
    for (const QString& sub : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QString p = base + "/" + sub;
        QString json_path = p + "/.studio/project.json";
        if (!QFile::exists(json_path)) json_path = p + "/project.json";
        if (QFile::exists(json_path)) {
            ModProject pr = load_project_json(json_path);
            if (!pr.id.isEmpty()) {
                result.append(pr);
                continue;
            }
        }
        // Fallback: check properties.toml
        QString toml_path = p + "/properties.toml";
        if (QFile::exists(toml_path)) {
            ModProject pr = load_properties_toml(toml_path, p + "/");
            if (!pr.id.isEmpty()) {
                result.append(pr);
            }
        }
    }
    return result;
}

void ProjectManager::save_recent(const ModProject& proj) {
    QString p = proj.local_path + ".studio/project.json";
    QFile jf(p);
    QJsonObject obj;
    if (jf.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(jf.readAll());
        jf.close();
        if (doc.isObject()) obj = doc.object();
    }
    obj["id"]           = proj.id;
    obj["name"]         = proj.name;
    obj["version"]      = proj.version;
    obj["description"]  = proj.description;
    obj["author"]       = proj.author;
    obj["icon_path"]    = proj.icon_path;
    obj["local_path"]   = proj.local_path;
    obj["last_opened"]  = QDateTime::currentDateTime().toString(Qt::ISODate);
    if (jf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        jf.write(QJsonDocument(obj).toJson());
        jf.close();
    }
}

ModProject ProjectManager::current_project() const {
    return m_current;
}

bool ProjectManager::has_project() const {
    return m_has_project;
}

bool ProjectManager::export_mod_zip(const QString& dest_zip_path) {
    if (!m_has_project) return false;

    // Structure of zip:
    // properties.toml (at root)
    // icon.png (optional, at root)
    // resources/... (only modified/added files)
    QString staging = m_current.local_path + ".studio/staging_zip";
    QDir(staging).removeRecursively();
    QDir().mkpath(staging);

    // 1. Copy properties.toml
    if (QFile::exists(m_current.local_path + "properties.toml")) {
        QFile::copy(m_current.local_path + "properties.toml", staging + "/properties.toml");
    }

    // 2. Copy icon.png if exists
    if (QFile::exists(m_current.local_path + "icon.png")) {
        QFile::copy(m_current.local_path + "icon.png", staging + "/icon.png");
    }

    // 3. Copy modified resources into staging/resources/...
    QDir res_dir(m_current.local_path + "resources");
    QDirIterator it(m_current.local_path + "resources", QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        QString f = it.filePath();
        if (is_file_modified(f)) {
            QString rel = res_dir.relativeFilePath(f);
            QString dest = staging + "/resources/" + rel;
            QDir().mkpath(QFileInfo(dest).path());
            QFile::copy(f, dest);
        }
    }

    QProcess proc;
    proc.setWorkingDirectory(staging);
    proc.start("zip", {"-r", dest_zip_path, "."});
    bool ok = proc.waitForFinished(60000) && proc.exitCode() == 0;

    QDir(staging).removeRecursively();

    if (!ok) {
        emit statusMessage("Failed to export mod as zip.", "error");
        return false;
    }

    emit statusMessage(QString("Mod exported successfully to %1").arg(dest_zip_path), "success");
    return true;
}

bool ProjectManager::update_project_metadata(const ModProject& updated) {
    if (!m_has_project) return false;
    m_current.name = updated.name;
    m_current.version = updated.version;
    m_current.author = updated.author;
    m_current.description = updated.description;
    m_current.icon_path = updated.icon_path;

    if (!write_properties_toml(m_current)) return false;

    // Synchronize .studio/project.json
    QJsonObject json;
    json["id"]          = m_current.id;
    json["name"]        = m_current.name;
    json["version"]     = m_current.version;
    json["description"] = m_current.description;
    json["author"]      = m_current.author;
    json["icon_path"]   = m_current.icon_path;
    json["local_path"]  = m_current.local_path;
    QDir(m_current.local_path).mkpath(".studio");
    QFile jf(m_current.local_path + ".studio/project.json");
    if (jf.open(QIODevice::WriteOnly)) {
        jf.write(QJsonDocument(json).toJson(QJsonDocument::Indented));
        jf.close();
    }

    save_recent(m_current);
    emit statusMessage(tr("Project settings saved."), "success");
    return true;
}

bool ProjectManager::delete_mod(const QString& mod_id_or_path, QString* out_error) {
    if (mod_id_or_path.isEmpty()) return false;
    const auto candidate = QDir(mod_id_or_path).exists() ? mod_id_or_path :
        QDir(projects_base_dir()).filePath(sanitize_id(mod_id_or_path));
    const auto path = QDir(candidate).canonicalPath();
    if (path == QDir::rootPath() || path == QDir::home().canonicalPath() ||
        path == QDir(projects_base_dir()).canonicalPath() || !is_project_directory(path)) {
        if (out_error) *out_error = tr("Choose a local folder with project metadata.");
        return false;
    }
    const bool active = m_has_project && QDir(m_current.local_path).canonicalPath() == path;
    if (!QDir(path).removeRecursively()) {
        if (out_error) *out_error = tr("Could not remove %1.").arg(path);
        return false;
    }
    if (active) close_project();
    emit statusMessage(tr("Deleted %1.").arg(path), "success");
    return true;
}
