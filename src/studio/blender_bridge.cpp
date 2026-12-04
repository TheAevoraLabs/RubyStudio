#include "blender_bridge.h"
#include "tools/gltf_glb.h"
#include "tools/pod_loader.h"
#include "platform/pvr_loader.h"
#if AEVORA_HAS_RECAVER
#include "caver/render/WorldMeshAsset.h"
#endif

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHash>
#include <QUuid>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <cmath>
#include <cstring>
#include <memory>
#include <map>
#include <set>

namespace ruby {
namespace {

constexpr qint64 kAssetLimit = 512 * 1024 * 1024;

QByteArray readFile(const QString& path, qint64 limit = kAssetLimit) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > limit)
        return {};
    const auto size = file.size();
    auto bytes = file.readAll();
    return bytes.size() == size ? bytes : QByteArray();
}

bool writeFile(const QString& path, const QByteArray& bytes) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

QByteArray fingerprint(const QByteArray& bytes) {
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
}

bool decodeTexture(const QString& path, av::GLTFTextureImage& image) {
    const auto suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "pvr" || suffix == "tex" || path.endsWith(".tex.png", Qt::CaseInsensitive)) {
        const auto bytes = readFile(path);
        if (!bytes.isEmpty() && pvr_decode_to_rgba(reinterpret_cast<const uint8_t*>(bytes.constData()),
                bytes.size(), image.rgba, image.w, image.h))
            return true;
    }
    const auto decoded = QImage(path).convertToFormat(QImage::Format_RGBA8888);
    if (decoded.isNull()) return false;
    image.w = decoded.width();
    image.h = decoded.height();
    image.rgba.assign(decoded.constBits(), decoded.constBits() + decoded.sizeInBytes());
    return true;
}

std::vector<av::GLTFTextureImage> textureImages(const av::PODModel& model,
                                               const QStringList& roots, QJsonArray& missing) {
    std::vector<QHash<QString, QString>> directories;
    for (const auto& root : roots) {
        if (root.isEmpty()) continue;
        QHash<QString, QString> paths;
        for (const auto& file : QDir(root).entryInfoList(QDir::Files | QDir::Readable, QDir::Name))
            paths.insert(file.fileName().toLower(), file.absoluteFilePath());
        directories.push_back(std::move(paths));
    }
    std::vector<av::GLTFTextureImage> images;
    for (const auto& name : model.texture_filenames) {
        // GeoPOD records authoring names like face.png. The game ships those
        // same textures under runtime names such as face_2x.pvr.
        auto base = QFileInfo(QString::fromStdString(name).replace('\\', '/')).fileName().toLower();
        auto stem = base;
        for (const auto* suffix : {".tex.png", ".pvr.png", ".jpeg", ".png", ".jpg", ".pvr", ".tex"}) {
            if (stem.endsWith(suffix)) {
                stem.chop(static_cast<int>(std::strlen(suffix)));
                break;
            }
        }
        const auto alternate = stem.endsWith("_2x") ? stem.chopped(3) : stem + "_2x";
        QStringList candidates{base};
        for (const auto& key : {stem, alternate}) {
            if (key.isEmpty()) continue;
            for (const auto* suffix : {".pvr", ".tex", ".tex.png", ".pvr.png", ".png", ".jpg", ".jpeg"})
                candidates.append(key + suffix);
        }
        candidates.removeDuplicates();
        av::GLTFTextureImage image;
        image.name = name;
        bool found = false;
        for (const auto& directory : directories) {
            for (const auto& candidate : candidates) {
                const auto path = directory.value(candidate);
                if (!path.isEmpty() && decodeTexture(path, image)) {
                    images.push_back(std::move(image));
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (!found) missing.append(QString::fromStdString(name));
    }
    return images;
}

av::PODModel readPod(const QString& path) {
    const auto bytes = readFile(path);
    return av::pod_parse(reinterpret_cast<const uint8_t*>(bytes.constData()), bytes.size());
}

QString removeResolutionSuffix(QString stem) {
    if (stem.endsWith("_2x", Qt::CaseInsensitive)) stem.chop(3);
    return stem;
}

QString companionRig(const QFileInfo& clip, const QString& resources) {
    const auto stem = removeResolutionSuffix(clip.completeBaseName());
    for (qsizetype split = stem.lastIndexOf('_'); split > 0; split = stem.lastIndexOf('_', split - 1)) {
        const auto prefix = stem.first(split);
        for (const auto& root : {clip.absolutePath(), resources}) {
            if (root.isEmpty()) continue;
            const auto candidates = QDir(root).entryInfoList(QDir::Files | QDir::Readable);
            for (const auto& candidate : candidates) {
                if (candidate.suffix().compare("pod", Qt::CaseInsensitive) == 0 &&
                    removeResolutionSuffix(candidate.completeBaseName()).compare(prefix, Qt::CaseInsensitive) == 0 &&
                    !readPod(candidate.absoluteFilePath()).meshes.empty()) {
                    return candidate.absoluteFilePath();
                }
            }
        }
    }
    return {};
}

av::PODModel joinClip(av::PODModel rig, const av::PODModel& clip, std::vector<int>& sourceNodeIds) {
    std::map<std::string, int> ids;
    for (int i = 0; i < static_cast<int>(clip.nodes.size()); ++i) {
        const auto inserted = ids.emplace(clip.nodes[i].name, i);
        if (!inserted.second) inserted.first->second = -1;
    }
    sourceNodeIds.clear();
    int matched = 0;
    for (size_t i = 0; i < rig.nodes.size(); ++i) {
        auto& node = rig.nodes[i];
        av::get_node_matrix(rig, static_cast<int>(i), 0.0f, node.bind_matrix);
    }
    for (auto& node : rig.nodes) {
        node.has_bind_matrix = true;
        const auto found = ids.find(node.name);
        const int id = found == ids.end() ? -1 : found->second;
        sourceNodeIds.push_back(id);
        if (id < 0) continue;
        const auto& source = clip.nodes[id];
        node.anim_translation = source.anim_translation;
        node.anim_rotation = source.anim_rotation;
        node.anim_scale = source.anim_scale;
        node.anim_matrix = source.anim_matrix;
        node.anim_translation_idx = source.anim_translation_idx;
        node.anim_rotation_idx = source.anim_rotation_idx;
        node.anim_scale_idx = source.anim_scale_idx;
        node.anim_matrix_idx = source.anim_matrix_idx;
        node.anim_flags = source.anim_flags;
        if (!node.anim_translation.empty() || !node.anim_rotation.empty() ||
            !node.anim_scale.empty() || !node.anim_matrix.empty()) {
            node.has_matrix = false;
            ++matched;
        }
    }
    if (!matched) return {};
    rig.num_frames = clip.num_frames;
    rig.fps = clip.fps;
    return rig;
}

// Export sibling tracks without copying the rig's mesh or textures into every
// animation. Blender assembles the clips into one GLB against the selected rig.
QJsonArray stageSiblingClips(const QFileInfo& source, const QString& rigPath,
                             const QString& resources, const QTemporaryDir& session,
                             QHash<QString, QString>& paths, QHash<QString, QByteArray>& hashes) {
    QJsonArray clips;
    if (rigPath.isEmpty()) return clips;
    const QFileInfo rig(rigPath);
    const auto prefix = removeResolutionSuffix(rig.completeBaseName()) + '_';
    std::set<QString> names{source.completeBaseName().toLower()};
    for (const auto& root : {source.absolutePath(), rig.absolutePath(), resources}) {
        if (root.isEmpty()) continue;
        const auto files = QDir(root).entryInfoList(QDir::Files | QDir::Readable, QDir::Name);
        for (const auto& file : files) {
            const auto name = file.completeBaseName();
            if (file.suffix().compare("pod", Qt::CaseInsensitive) != 0 ||
                !name.startsWith(prefix, Qt::CaseInsensitive) ||
                !names.insert(name.toLower()).second) continue;
            const auto bytes = readFile(file.absoluteFilePath());
            const auto clip = bytes.isEmpty() ? av::PODModel{} : av::pod_parse(
                reinterpret_cast<const uint8_t*>(bytes.constData()), bytes.size());
            if (!clip.meshes.empty() || clip.nodes.empty() || clip.num_frames < 2) continue;
            const auto staged = QStringLiteral("clip_%1.glb").arg(clips.size());
            const auto snapshot = QStringLiteral("clip_%1.pod").arg(clips.size());
            const auto path = file.canonicalFilePath();
            if (path.isEmpty() ||
                !av::gltf_export_glb(clip, {}, session.filePath(staged).toStdString(), nullptr, true, true) ||
                !writeFile(session.filePath(snapshot), bytes))
                continue;
            clips.append(QJsonObject{{"file", staged}, {"pod", snapshot}, {"name", name}, {"fps", clip.fps}});
            paths.insert(name, path);
            hashes.insert(path, fingerprint(bytes));
        }
    }
    return clips;
}

#if AEVORA_HAS_RECAVER
av::PODModel worldMeshForExport(const QByteArray& bytes) {
    av::PODModel model;
    Caver::WorldMeshAsset asset;
    if (!asset.LoadFromBytes(reinterpret_cast<const uint8_t*>(bytes.constData()), bytes.size()))
        return model;
    for (const auto& source : asset.Materials()) {
        av::PODMaterial material;
        material.diffuse[0] = source.tint.r;
        material.diffuse[1] = source.tint.g;
        material.diffuse[2] = source.tint.b;
        material.opacity = source.tint.a;
        material.export_roughness = source.roughness;
        material.export_double_sided = source.doubleSided;
        if (!source.albedoTextureName.empty()) {
            material.diffuse_texture_index = static_cast<int>(model.texture_filenames.size());
            model.texture_filenames.push_back(source.albedoTextureName);
        }
        model.materials.push_back(std::move(material));
    }
    for (const auto& source : asset.Submeshes()) {
        if (source.vertices.empty() || source.indices.empty()) continue;
        av::PODNode node;
        node.name = source.name;
        node.object_index = static_cast<int>(model.meshes.size());
        node.material_index = static_cast<int>(source.materialIndex);
        av::PODMesh mesh;
        mesh.num_vertices = static_cast<int>(source.vertices.size());
        mesh.num_faces = static_cast<int>(source.indices.size() / 3);
        mesh.indices = source.indices;
        for (const auto& v : source.vertices) {
            mesh.positions.insert(mesh.positions.end(), v.pos, v.pos + 3);
            mesh.normals.insert(mesh.normals.end(), v.normal, v.normal + 3);
            if (source.materialIndex < asset.Materials().size()) {
                const auto& scale = asset.Materials()[source.materialIndex].uvScale;
                mesh.uvs.insert(mesh.uvs.end(), {v.uv[0] * scale.x, v.uv[1] * scale.y});
            } else {
                mesh.uvs.insert(mesh.uvs.end(), v.uv, v.uv + 2);
            }
            if (asset.Flags() & Caver::WorldMeshFlagHasVertexColors)
                mesh.export_colors.insert(mesh.export_colors.end(), v.color, v.color + 4);
        }
        model.nodes.push_back(std::move(node));
        model.meshes.push_back(std::move(mesh));
    }
    model.num_mesh_nodes = static_cast<int>(model.nodes.size());
    return model;
}
#endif

#if AEVORA_HAS_RECAVER
QByteArray worldMeshReturn(const QString& model, const QString& original) {
    Caver::WorldMeshAsset source;
    Caver::WorldMeshAsset result;
    if (!source.LoadFromWMesh(original.toStdString()) || !result.ImportFromGLB(model.toStdString()))
        return {};
    auto flags = result.Flags() & ~static_cast<uint32_t>(Caver::WorldMeshFlagHasCollision);
    flags |= source.Flags() & (Caver::WorldMeshFlagHasCollision | Caver::WorldMeshFlagDoubleSided);
    result.SetFlags(flags);
    if (flags & Caver::WorldMeshFlagHasCollision)
        result.RebuildCollision();
    else
        for (auto& part : result.Submeshes()) part.collisionTriangles.clear();
    std::vector<uint8_t> bytes;
    if (!result.SaveToBytes(bytes))
        return {};
    return QByteArray(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}
#endif

QString blenderExecutable(QWidget* parent) {
    QSettings settings;
    auto executable = settings.value("ruby_gg/blenderExecutable").toString();
    if (executable.isEmpty() || !QFileInfo(executable).isExecutable())
        executable = QStandardPaths::findExecutable(QStringLiteral("blender"));
    if (!executable.isEmpty())
        return executable;
    executable = QFileDialog::getOpenFileName(parent, QObject::tr("Select the Blender executable"));
    if (QFileInfo(executable).isExecutable()) {
        settings.setValue("ruby_gg/blenderExecutable", executable);
        return executable;
    }
    return {};
}

bool installSessionScripts(const QTemporaryDir& session) {
    if (!QDir(session.path()).mkdir("rubyforge"))
        return false;
    for (const auto& script : {QStringLiteral("bootstrap.py"), QStringLiteral("rubyforge/__init__.py"),
                              QStringLiteral("rubyforge/pod_patch.py"), QStringLiteral("rubyforge/gltf_tracks.py")}) {
        const auto data = readFile(QStringLiteral(":/ruby/blender/") + script);
        if (data.isEmpty() || !writeFile(session.filePath(script), data))
            return false;
    }
    return true;
}

} // namespace

bool blenderSupports(const QString& path) {
    const auto ext = QFileInfo(path).suffix().toLower();
    return ext == "glb" || ext == "pod"
#if AEVORA_HAS_RECAVER
           || ext == "wmesh"
#endif
        ;
}

void openBlenderBridge(QWidget* parent, const QString& path, const QString& resources,
                       std::function<bool(const QString&)> canSave,
                       std::function<void(const QString&)> saved,
                       std::function<void(const QString&, bool)> notify) {
    const auto source = QFileInfo(path).canonicalFilePath();
    const auto sourceBytes = readFile(source);
    if (sourceBytes.isEmpty() || !blenderSupports(source)) {
        QMessageBox::warning(parent, QObject::tr("RubyForge"), QObject::tr("The model could not be read."));
        return;
    }
    const auto executable = blenderExecutable(parent);
    if (executable.isEmpty()) return;

    const QFileInfo info(source);
    const auto suffix = info.suffix().toLower();
    const bool pod = suffix == "pod";
    const bool world = suffix == "wmesh";
    const auto session = std::make_shared<QTemporaryDir>();
    if (!session->isValid() || !installSessionScripts(*session)) {
        QMessageBox::warning(parent, QObject::tr("RubyForge"), QObject::tr("Ruby could not create a Blender session."));
        return;
    }
    float fps = 30.0f;
    bool motionOnly = false;
    QJsonArray clips;
    QHash<QString, QString> siblingPaths;
    QHash<QString, QByteArray> hashes{{source, fingerprint(sourceBytes)}};
    int decodedTextures = 0;
    int textureSources = 0;
    QJsonArray missingTextures;
    QString rigPath;
    if (pod || world) {
        av::PODModel model;
        if (pod)
            model = av::pod_parse(reinterpret_cast<const uint8_t*>(sourceBytes.constData()), sourceBytes.size());
#if AEVORA_HAS_RECAVER
        else
            model = worldMeshForExport(sourceBytes);
#endif
        if (std::isfinite(model.fps) && model.fps > 0.0f)
            fps = model.fps;
        std::vector<int> sourceNodeIds;
        motionOnly = pod && model.meshes.empty();
        if (motionOnly && !model.nodes.empty()) {
            rigPath = companionRig(info, resources);
            if (rigPath.isEmpty()) {
                rigPath = QFileDialog::getOpenFileName(parent,
                    QObject::tr("Choose a Companion POD Rig or Cancel to Open Motion Only"),
                    info.absolutePath(), QObject::tr("POD models (*.pod *.POD)"));
            }
            if (!rigPath.isEmpty()) {
                auto preview = joinClip(readPod(rigPath), model, sourceNodeIds);
                if (!preview.meshes.empty()) model = std::move(preview);
                else {
                    sourceNodeIds.clear();
                    rigPath.clear();
                }
            }
        } else if (pod) {
            rigPath = source;
        }
        if (pod && !rigPath.isEmpty())
            clips = stageSiblingClips(info, rigPath, resources, *session, siblingPaths, hashes);
        QStringList textureRoots{info.absolutePath(), resources};
        if (!rigPath.isEmpty()) textureRoots.append(QFileInfo(rigPath).absolutePath());
        textureRoots.removeDuplicates();
        auto textures = textureImages(model, textureRoots, missingTextures);
        decodedTextures = static_cast<int>(textures.size());
        textureSources = static_cast<int>(model.texture_filenames.size());
        std::string error;
        if (model.nodes.empty() || !av::gltf_export_glb(model, textures,
                session->filePath("input.glb").toStdString(), &error, pod, pod,
                sourceNodeIds.empty() ? nullptr : &sourceNodeIds) ||
            (pod && !writeFile(session->filePath("source.pod"), sourceBytes)) ||
            (world && !writeFile(session->filePath("source.wmesh"), sourceBytes))) {
            QMessageBox::warning(parent, QObject::tr("RubyForge"), QObject::tr("Could not stage the model. %1")
                .arg(QString::fromStdString(error)));
            return;
        }
    }
    const auto checkpointDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("blender-sessions/") + QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!QDir().mkpath(checkpointDir)) {
        QMessageBox::warning(parent, QObject::tr("RubyForge"), QObject::tr("Ruby could not create the Blender recovery folder."));
        return;
    }
    const auto checkpoint = QDir(checkpointDir).filePath(info.completeBaseName() + ".blend");
    const auto message = QJsonDocument(QJsonObject{{"version", 1},
        {"format", pod ? "pod" : "glb"}, {"name", info.fileName()}, {"fps", fps},
        {"motion_only", motionOnly}, {"selected_clip", info.completeBaseName()},
        {"clips", clips}, {"rig", QFileInfo(rigPath).fileName()}, {"textures", decodedTextures},
        {"texture_sources", textureSources}, {"missing_textures", missingTextures},
        {"mcp", QSettings().value("ruby_gg/blenderMcp", false).toBool()},
        {"source", world ? session->filePath("input.glb") : source}, {"checkpoint", checkpoint}}).toJson();
    QStringList arguments{"--factory-startup"};
    if (QSettings().value("ruby_gg/blenderMcp", false).toBool())
        arguments << "--online-mode";
    arguments << "--python" << session->filePath("bootstrap.py") << "--" << session->path();
    if (!writeFile(session->filePath("request.json"), message) ||
        !QProcess::startDetached(executable, arguments)) {
        QMessageBox::warning(parent, QObject::tr("RubyForge"), QObject::tr("Blender could not be started."));
        return;
    }
    if (notify) notify(QObject::tr("Opening %1 in Blender. Ctrl+S saves back to Ruby.").arg(info.fileName()), false);
    const auto rigStem = removeResolutionSuffix(QFileInfo(rigPath).completeBaseName());
    auto* watcher = new QFileSystemWatcher(parent);
    watcher->addPath(session->path());
    auto* timer = new QTimer(watcher);
    auto process = [session, source, info, pod, world, rigStem, checkpointDir, hashes = std::move(hashes),
                    siblings = std::move(siblingPaths), newTargets = QHash<QString, QString>(),
                    canSave = std::move(canSave), saved = std::move(saved), notify = std::move(notify),
                    lastStartupError = QByteArray()]() mutable {
        const QDir directory(session->path());
        static const QRegularExpression requestPattern(QStringLiteral(
            "\\Asave-([0-9]{19,20}-[a-f0-9]{32})\\.json\\z"));
        static const QRegularExpression clipPattern(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_-]{0,47}\\z"));
        const auto files = directory.entryList({QStringLiteral("save-*.json")}, QDir::Files, QDir::Name);
        for (const auto& file : files) {
            const auto match = requestPattern.match(file);
            if (!match.hasMatch()) continue;
            const auto manifest = directory.filePath(file);
            const auto result = QJsonDocument::fromJson(readFile(manifest, 1024 * 1024)).object();
            const auto revision = match.captured(1);
            QString status = result.value("status").toString();
            QString message = result.value("message").toString();
            QString target;
            const auto destination = result.value("target").toString();
            const bool glbCopy = destination == "glb_copy";
            const bool podOutput = pod && !glbCopy;
            const auto ext = podOutput ? QStringLiteral(".pod") : QStringLiteral(".glb");
            const auto payload = directory.filePath(QStringLiteral("save-") + revision + ext);
            if (status == "ready") {
                auto output = readFile(payload);
                target = source;
                const auto clip = result.value("clip").toString();
                auto fail = [&](const QString& text) {
                    status = QStringLiteral("error");
                    message = text;
                };
                auto copyTarget = [&](const QString& key, const QString& stem) {
                    auto path = newTargets.value(key);
                    if (!path.isEmpty()) return path;
                    const auto assets = info.absoluteDir();
                    const auto existing = assets.entryList(QDir::Files | QDir::Hidden);
                    path = assets.filePath(stem + ext);
                    for (int i = 2; existing.contains(QFileInfo(path).fileName(), Qt::CaseInsensitive); ++i)
                        path = assets.filePath(stem + '_' + QString::number(i) + ext);
                    newTargets.insert(key, path);
                    return path;
                };
                if (destination == "sibling") {
                    target = siblings.value(clip);
                    if (!pod || target.isEmpty())
                        fail(QObject::tr("Ruby could not match the selected animation to a source asset."));
                } else if (destination == "new_clip") {
                    if (!pod || !clipPattern.match(clip).hasMatch()) {
                        fail(QObject::tr("Ruby could not use the new clip's filename."));
                    } else {
                        QString stem = clip;
                        const auto prefix = rigStem + '_';
                        if (!rigStem.isEmpty() && !stem.startsWith(prefix, Qt::CaseInsensitive))
                            stem.prepend(prefix);
                        target = copyTarget(clip, stem);
                    }
                } else if (glbCopy) {
                    target = copyTarget(QStringLiteral("glb-copy"), info.completeBaseName() + "_blender");
                } else if (destination != "source") {
                    fail(QObject::tr("Ruby received an unknown save destination."));
                }
                if (status == "ready" && (output.isEmpty() ||
                    (podOutput ? !output.startsWith(QByteArray::fromHex("e8030000")) : !output.startsWith("glTF"))))
                    fail(QObject::tr("Ruby received an invalid Blender export."));
#if AEVORA_HAS_RECAVER
                if (status == "ready" && world && !glbCopy) {
                    output = worldMeshReturn(payload, session->filePath("source.wmesh"));
                    if (output.isEmpty())
                        fail(QObject::tr("Caver could not build a WorldMesh from the exported triangles."));
                }
#endif
                if (status == "ready") {
                    const bool existed = QFileInfo::exists(target);
                    const auto onDisk = existed ? readFile(target) : QByteArray();
                    const auto backup = QDir(checkpointDir).filePath(QFileInfo(target).fileName() + ".original");
                    if (existed != hashes.contains(target) ||
                        (existed && (onDisk.isEmpty() || fingerprint(onDisk) != hashes.value(target)))) {
                        fail(QObject::tr("%1 changed outside this Blender session. Ruby kept both versions.")
                            .arg(QFileInfo(target).fileName()));
                    } else if (canSave && !canSave(target)) {
                        fail(QObject::tr("%1 has unsaved changes in Ruby. Save or close that sketch and retry.")
                            .arg(QFileInfo(target).fileName()));
                    } else if (output == onDisk) {
                        status = QStringLiteral("unchanged");
                        message = QObject::tr("%1 is already up to date.").arg(QFileInfo(target).fileName());
                    } else if (existed && !QFileInfo::exists(backup) && !writeFile(backup, onDisk)) {
                        fail(QObject::tr("Ruby could not preserve the original %1.").arg(QFileInfo(target).fileName()));
                    } else if (!writeFile(target, output)) {
                        fail(QObject::tr("Ruby could not write %1.").arg(QFileInfo(target).fileName()));
                    } else {
                        status = QStringLiteral("saved");
                        hashes.insert(target, fingerprint(output));
                        message = QObject::tr("Saved %1. %2").arg(QFileInfo(target).fileName(), message);
                        if (saved) saved(target);
                    }
                }
            }
            const QJsonObject receipt{{"revision", revision}, {"status", status}, {"message", message},
                {"path", target}, {"warnings", result.value("warnings")}};
            if (writeFile(session->filePath("receipt.json"), QJsonDocument(receipt).toJson())) {
                QFile::remove(manifest);
                QFile::remove(payload);
            }
            if (notify && !message.isEmpty()) notify(message, status == "error" || status == "blocked");
        }
        const auto error = readFile(session->filePath("startup-error.json"), 1024 * 1024);
        if (!error.isEmpty() && error != lastStartupError) {
            lastStartupError = error;
            if (notify) notify(QJsonDocument::fromJson(error).object().value("message").toString(), true);
        }
    };
    QObject::connect(timer, &QTimer::timeout, watcher, [timer, process = std::move(process)]() mutable {
        process();
        if (timer->interval() != 1000) timer->start(1000);
    });
    QObject::connect(watcher, &QFileSystemWatcher::directoryChanged, timer, [timer] { timer->start(150); });
    timer->start(1000);
}

} // namespace ruby
