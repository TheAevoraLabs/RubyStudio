#include "ruby_main_window.h"
#include "native_scene_clipboard.h"
#include "native_scene_tools.h"

#include "scene_resources.h"
#include "studio/recaver_viewport.h"
#include "caver/proto/Scene.pb.h"
#include "tools/pod_loader.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QTimer>
#include <QMimeData>
#include <QSet>

namespace ruby {
namespace {

constexpr auto SceneMime = "application/x-rubygx-scene-objects";
constexpr auto ComponentMime = "application/x-ruby-components";

class SceneClipboard final : public QMimeData {
public:
    SceneClipboard(const QByteArray& bytes, std::shared_ptr<SceneResources> source,
                   const char* format = SceneMime)
        : resources(std::move(source)) {
        setData(format, bytes);
    }

    const std::shared_ptr<SceneResources> resources;
};

QMap<QString, QString> clipboardResources(const QByteArray& bytes, const QString& directory) {
    Caver::Proto::Scene fragment;
    if (!fragment.ParseFromArray(bytes.constData(), bytes.size())) return {};
    const QDir source(directory);
    QMap<QString, QString> files;
    QSet<QString> textures, models;
    const auto add = [&](const QString& relative) {
        if (relative.isEmpty() || QDir::cleanPath(relative) != relative ||
            QDir::isAbsolutePath(relative) || relative.startsWith("../") ||
            relative == ".." || relative.contains('\\'))
            return false;
        const auto path = source.filePath(relative);
        if (!QFileInfo(path).isFile()) return false;
        files.insert(relative, path);
        return true;
    };
    const auto collect = [&](const Caver::Proto::SceneObject& object) {
        using namespace Caver::Proto;
        for (int i = 0; i < object.component_size(); ++i) {
            const auto& c = object.component(i);
            if (c.HasExtension(ModelComponent::extension))
                models.insert(QString::fromStdString(c.GetExtension(ModelComponent::extension).name()));
            const auto texture = [&](const auto& extension) {
                if (c.HasExtension(extension))
                    textures.insert(QString::fromStdString(c.GetExtension(extension).texture_name()));
            };
            texture(SpriteComponent::extension);
            texture(TextureMappingComponent::extension);
            texture(BackgroundComponent::extension);
            texture(ParticleComponent::extension);
            if (c.HasExtension(GroundMeshComponent::extension)) {
                const auto& ground = c.GetExtension(GroundMeshComponent::extension);
                const auto meshTextures = [&](const auto& meshes) {
                    for (int j = 0; j < meshes.size(); ++j)
                        textures.insert(QString::fromStdString(meshes.Get(j).material().texture().name()));
                };
                meshTextures(ground.mesh());
                meshTextures(ground.surface_mesh());
                meshTextures(ground.front_mesh());
            }
        }
    };
    for (int i = 0; i < fragment.object_size(); ++i)
        collect(fragment.object(i));
    const auto& library = fragment.object_library();
    for (int i = 0; i < library.template__size(); ++i)
        collect(library.template_(i).object());
    for (const auto& model : models) {
        if (model.isEmpty() || add(model + ".glb")) continue;
        const auto relative = model + ".pod";
        if (!add(relative)) continue;
        const auto pod = av::pod_load(files.value(relative).toStdString());
        for (const auto& filename : pod.texture_filenames) {
            const auto name = QString::fromStdString(filename);
            const auto dot = name.lastIndexOf('.');
            textures.insert(dot > name.lastIndexOf('/') ? name.left(dot) : name);
        }
    }
    for (const auto& texture : textures) {
        if (texture.isEmpty()) continue;
        add(texture);
        for (const auto& suffix : {".tex.png", ".pvr", ".png", ".mp4"}) {
            add(texture + suffix);
            add(texture + "_2x" + suffix);
        }
    }
    return files;
}

} // namespace

bool hasNativeComponentClipboard() {
    const auto* mime = QApplication::clipboard()->mimeData();
    return mime && mime->hasFormat(ComponentMime);
}

void copyNativeComponents(const QByteArray& bytes, const std::shared_ptr<SceneResources>& source) {
    QApplication::clipboard()->setMimeData(new SceneClipboard(bytes, source, ComponentMime));
}

bool pasteNativeComponents(RecaverViewport& viewport, const QList<int>& targets,
                           const std::shared_ptr<SceneResources>& destination, QString& error) {
    if (!hasNativeComponentClipboard()) return false;
    const auto* mime = QApplication::clipboard()->mimeData();
    const auto bytes = mime->data(ComponentMime);
    const auto components = native_scene::serializedComponents(bytes);
    QStringList created;
    const auto* source = dynamic_cast<const SceneClipboard*>(mime);
    if (source && source->resources && destination &&
        source->resources->directory() != destination->directory()) {
        Caver::Proto::Scene fragment;
        if (!fragment.add_object()->ParseFromArray(bytes.constData(), bytes.size()) ||
            !destination->stageResources(clipboardResources(
                QByteArray::fromStdString(fragment.SerializeAsString()), source->resources->directory()),
                created, error))
            return false;
    }
    if (viewport.appendComponents(targets, components, error)) return true;
    for (const auto& path : created) QFile::remove(path);
    return false;
}

bool RubyMainWindow::native_scene_editable() const {
    const auto* viewport = active_native_viewport();
    return viewport && viewport->hasScene() && !viewport->isSimulating() &&
           !viewport->hasPlacementDraft() && !scene_has_user_text_edits(m_docs[m_active_doc].path);
}

void RubyMainWindow::copy_native_selection(bool cut) {
    auto* viewport = active_native_viewport();
    if (!viewport || viewport->selectedObjectIndices().isEmpty()) return;
    if (cut && (!native_scene_editable() || !viewport->selectionCanBeRemoved())) {
        set_status_indication(tr("Cut requires an editable selection with no locked objects."), "#F59E0B", 4500);
        return;
    }
    const auto bytes = viewport->copySelection();
    const auto count = viewport->selectedObjectIndices().size();
    if (bytes.isEmpty() || (cut && !viewport->removeSelection())) {
        set_status_indication(tr("Could not copy the selected scene objects."), "#EF4444", 4500);
        return;
    }
    const auto resources = m_native_scenes.value(m_docs[m_active_doc].path).resources;
    QApplication::clipboard()->setMimeData(new SceneClipboard(bytes, resources));
    set_status_indication(cut ? tr("Cut %n scene object(s).", nullptr, count)
                              : tr("Copied %n scene object(s).", nullptr, count), "#22C55E", 3000);
}

void RubyMainWindow::paste_native_selection(bool duplicate) {
    if (!native_scene_editable()) {
        set_status_indication(tr("Finish the current scene edit before pasting objects."), "#F59E0B", 4500);
        return;
    }
    auto* viewport = active_native_viewport();
    const auto* mime = QApplication::clipboard()->mimeData();
    const auto bytes = duplicate ? viewport->copySelection() : mime ? mime->data(SceneMime) : QByteArray();
    if (bytes.isEmpty()) return;
    QString error;
    QStringList created;
    const auto* clipboard = duplicate ? nullptr : dynamic_cast<const SceneClipboard*>(mime);
    const auto destination = m_native_scenes.value(m_docs[m_active_doc].path).resources;
    if (clipboard && clipboard->resources && destination &&
        clipboard->resources->directory() != destination->directory() &&
        !destination->stageResources(clipboardResources(bytes, clipboard->resources->directory()), created, error)) {
        set_status_indication(error, "#EF4444", 6000);
        return;
    }
    if (!viewport->pasteSelection(bytes, duplicate)) {
        for (const auto& file : created) QFile::remove(file);
        set_status_indication(tr("Could not paste these objects or resolve their templates."), "#EF4444", 5000);
        return;
    }
    const auto count = viewport->selectedObjectIndices().size();
    set_status_indication(tr("Placed %n scene object(s).", nullptr, count), "#22C55E", 3000);
}

void RubyMainWindow::delete_native_selection() {
    if (auto* viewport = active_native_viewport(); viewport && native_scene_editable())
        viewport->removeSelection();
}

QString RubyMainWindow::native_object_glb(int index) const {
    const auto* viewport = active_native_viewport();
    if (!viewport || m_active_doc < 0) return {};
    const auto info = viewport->inspectObject(index);
    if (!info) return {};
    const auto& doc = m_docs[m_active_doc];
    const auto resources = m_native_scenes.value(doc.path).resources;
    QStringList roots = SceneResources::lookupDirectories(doc.path, workspace_root(), {});
    if (resources) roots.prepend(resources->directory());
    for (const auto& mesh : info->meshes) {
        if (!mesh.endsWith(QStringLiteral(".glb"), Qt::CaseInsensitive) &&
            !QFileInfo(mesh).suffix().isEmpty()) continue;
        const auto path = mesh.endsWith(QStringLiteral(".glb"), Qt::CaseInsensitive)
            ? mesh : mesh + QStringLiteral(".glb");
        for (const auto& root : roots) {
            const QFileInfo candidate(QDir(root).filePath(path));
            if (candidate.isFile()) return candidate.canonicalFilePath();
        }
    }
    return {};
}

void RubyMainWindow::show_native_object_menu(int index, const QPoint& position) {
    auto* viewport = active_native_viewport();
    if (!viewport || viewport->isSimulating() || index < 0 || index >= viewport->objectCount()) return;
    auto selection = viewport->selectedObjectIndices();
    if (!selection.contains(index)) selection = {index};
    viewport->selectObjects(selection, index);
    const bool editable = native_scene_editable();
    const bool removable = editable && viewport->selectionCanBeRemoved();
    const auto* mime = QApplication::clipboard()->mimeData();

    QMenu menu(this);
    menu.addAction(tr("Select Under Cursor"), viewport, [viewport, position] {
        QTimer::singleShot(0, viewport, [viewport, position] { viewport->showObjectsUnderCursor(position); });
    });
    const auto glb = native_object_glb(index);
    if (!glb.isEmpty())
        menu.addAction(tr("Edit Model"), this, [this, glb] { edit_native_model(glb); });
    menu.addSeparator();
    menu.addAction(tr("Copy"), this, [this] { copy_native_selection(); });
    menu.addAction(tr("Cut"), this, [this] { copy_native_selection(true); })->setEnabled(removable);
    menu.addAction(tr("Paste"), this, [this] { paste_native_selection(); })
        ->setEnabled(editable && mime && mime->hasFormat(SceneMime));
    menu.addAction(tr("Duplicate"), this, [this] { paste_native_selection(true); })->setEnabled(editable);
    menu.addSeparator();
    const auto info = viewport->inspectObject(index);
    menu.addAction(tr("Add Lua Script…"), viewport, [this, viewport, index] {
        viewport->openLuaHookEditor(index, this);
    })->setEnabled(editable && info && !info->locked);
    if (info && info->templateSourceAvailable) {
        const auto applyLink = [this, viewport, index](bool unlink) {
            QString error;
            if (!viewport->changeTemplateLink(index, unlink, error))
                set_status_indication(error, "#EF4444", 5500);
        };
        auto* unlink = menu.addAction(tr("Unlink and Keep Components"), viewport, [applyLink] { applyLink(true); });
        unlink->setEnabled(editable && !info->locked && !info->templateCollision);
        menu.addAction(tr("Make Unique Scene Template"), viewport, [applyLink] { applyLink(false); })
            ->setEnabled(editable && !info->locked);
    }
    menu.addSeparator();
    menu.addAction(tr("Add Collision"), this, &RubyMainWindow::onAddModelCollision)
        ->setEnabled(editable && info && info->canAddModelCollision && !info->modelCollision);
    menu.addAction(tr("Delete"), this, &RubyMainWindow::delete_native_selection)->setEnabled(removable);
    menu.exec(position);
}

} // namespace ruby
