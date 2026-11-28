#include "ruby_main_window.h"

#include "scene_resources.h"
#include "studio/recaver_viewport.h"
#include "studio/studio_theme.h"
#include "caver/proto/Scene.pb.h"
#include "native_scene_tools.h"
#include "tools/scene_loader.h"

#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QQuickItem>
#include <QQuickWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <algorithm>
#include <unordered_set>

namespace ruby {
namespace {

struct Catalog {
    std::vector<av::TemplateSourceEntry> entries;
    QStringList missing;
};

void collectTemplates(const Caver::Proto::ObjectLibrary& library, const QDir& resources,
                      const QString& source, std::unordered_set<std::string>& names,
                      QSet<QString>& imports, Catalog& catalog) {
    for (int i = 0; i < library.template__size(); ++i) {
        const auto& entry = library.template_(i);
        const auto& name = entry.object().identifier();
        if (name.empty() || !names.insert(name).second) continue;
        catalog.entries.push_back({source.isEmpty() ? av::TemplateSourceEntry::SceneEmbedded
                                                   : av::TemplateSourceEntry::Template,
                                   name, source.toStdString(), entry.scaling()});
    }

    for (int i = 0; i < library.imported_library_size(); ++i) {
        const auto name = QString::fromStdString(library.imported_library(i));
        if (name.isEmpty() || imports.contains(name)) continue;
        imports.insert(name);
        const auto path = resources.filePath(name + ".scl");
        QFile file(path);
        Caver::Proto::ObjectLibrary imported;
        if (!file.open(QIODevice::ReadOnly) || !imported.ParseFromString(file.readAll().toStdString())) {
            catalog.missing.append(name);
            continue;
        }
        collectTemplates(imported, resources, path, names, imports, catalog);
    }
}

Catalog readCatalog(const QByteArray& bytes, const QString& resources) {
    Catalog catalog;
    std::unordered_set<std::string> names;
    QSet<QString> imports;
    Caver::Proto::ObjectLibrary library;
    if (library.ParseFromArray(bytes.constData(), bytes.size()))
        collectTemplates(library, QDir(resources), {}, names, imports, catalog);
    if (!imports.contains(QStringLiteral("monsters3d"))) {
        const auto monstersPath = QDir(resources).filePath(QStringLiteral("monsters3d.scl"));
        QFile file(monstersPath);
        Caver::Proto::ObjectLibrary monsters;
        if (file.open(QIODevice::ReadOnly) && monsters.ParseFromString(file.readAll().toStdString())) {
            imports.insert(QStringLiteral("monsters3d"));
            collectTemplates(monsters, QDir(resources), monstersPath, names, imports, catalog);
        }
    }
    QDirIterator models(resources, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
    while (models.hasNext()) {
        const QFileInfo model(models.next());
        const auto suffix = model.suffix().toLower();
        if (suffix == "glb" || suffix == "pod")
            catalog.entries.push_back({av::TemplateSourceEntry::Model, model.completeBaseName().toStdString(),
                                       model.absoluteFilePath().toStdString()});
    }
    std::sort(catalog.entries.begin(), catalog.entries.end(), [](const auto& a, const auto& b) {
        if (a.kind != b.kind) return a.kind < b.kind;
        if (a.name != b.name) return a.name < b.name;
        return a.source_path < b.source_path;
    });
    return catalog;
}

QVariantList pickerCatalog(const QByteArray& sceneLibrary, const QString& directory) {
    using namespace Caver::Proto;
    QVariantList entries;
    const auto add = [&](const QString& kind, const QString& name, const QString& key,
                         const QString& detail, const QString& library = QString()) {
        entries.append(QVariantMap{{"kind", kind}, {"name", name}, {"key", key},
                                   {"detail", detail}, {"library", library}});
    };
    const auto addLibrary = [&](const ObjectLibrary& library, const QString& key, const QString& label) {
        if (library.template__size() == 0) return;
        add("library", label, key, QObject::tr("%n template(s)", nullptr, library.template__size()));
        for (int i = 0; i < library.template__size(); ++i) {
            const auto& object = library.template_(i).object();
            if (object.identifier().empty()) continue;
            QString type = QObject::tr("Logic");
            for (int j = 0; j < object.component_size(); ++j) {
                const auto& component = object.component(j);
                if (component.HasExtension(GroundMeshComponent::extension) ||
                    component.HasExtension(GroundPolygonComponent::extension)) {
                    type = QObject::tr("Ground mesh");
                    break;
                }
                if (component.HasExtension(ModelComponent::extension))
                    type = QObject::tr("Model");
            }
            const auto name = QString::fromStdString(object.identifier());
            add("template", name, name, type, key);
        }
    };

    ObjectLibrary embedded;
    if (embedded.ParseFromArray(sceneLibrary.constData(), sceneLibrary.size()))
        addLibrary(embedded, {}, QObject::tr("This Scene"));

    const QDir root(directory);
    QDirIterator assets(directory, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
    while (assets.hasNext()) {
        const QFileInfo file(assets.next());
        const auto extension = file.suffix().toLower();
        const auto relative = root.relativeFilePath(file.absoluteFilePath());
        if (extension == "glb" || extension == "pod") {
            add("model", file.completeBaseName(), file.absoluteFilePath(), relative);
        } else if (file.suffix() == "scl") {
            const auto key = relative.chopped(4);
            QFile input(file.absoluteFilePath());
            ObjectLibrary library;
            if (input.open(QIODevice::ReadOnly) && library.ParseFromString(input.readAll().toStdString()))
                addLibrary(library, key, relative);
        }
    }
    std::sort(entries.begin(), entries.end(), [](const auto& first, const auto& second) {
        const auto left = first.toMap();
        const auto right = second.toMap();
        return QString::localeAwareCompare(left.value("name").toString(), right.value("name").toString()) < 0;
    });
    return entries;
}

QByteArray makePrimitive(const QString& kind, const QString& name) {
    const auto id = name.toStdString();
    if (kind == "Water") {
        using namespace Caver::Proto;
        Scene scene;
        auto* object = scene.add_object();
        object->set_identifier(id);
        const auto add = [object](const char* type, int id) {
            auto* component = object->add_component();
            component->set_class_name(type);
            component->set_identifier(id);
            return component;
        };
        auto* rectangle = object->mutable_local_aabb();
        rectangle->set_x(-150.f);
        rectangle->set_y(-40.f);
        rectangle->set_width(300.f);
        rectangle->set_height(80.f);
        auto* water = add("WaterMesh", 101)->MutableExtension(WaterMeshComponent::extension);
        water->set_bounds_shape_id(103);
        water->set_texture_mapping_id(106);
        auto* front = water->mutable_front_color();
        front->set_r(.20f);
        front->set_g(.50f);
        front->set_b(.85f);
        front->set_a(.78f);
        auto* surface = water->mutable_surface_color();
        surface->set_r(.40f);
        surface->set_g(.75f);
        surface->set_b(1.f);
        surface->set_a(.82f);
        *add("Shape", 103)->MutableExtension(ShapeComponent::extension)->mutable_rectangle() = *rectangle;
        auto* mapping = add("TextureMapping", 106)->MutableExtension(TextureMappingComponent::extension);
        mapping->set_texture_name("water");
        mapping->set_scale(64.f);
        return QByteArray::fromStdString(scene.SerializeAsString());
    }

    av::SceneObject object;
    if (kind == "SpawnPoint") object = av::scene_build_spawn_object(id, 0, 0);
    else if (kind == "Portal") object = av::scene_build_portal_object(id, 0, 0);
    else if (kind == "CollisionShape") object = av::scene_build_collision_shape_object(id, 0, 0);
    else if (kind == "Terrain") object = av::scene_build_grass_ground_mesh_object(id, 0, 0, 0, 300, 120, "graveyard_grass");
    else object.name = id;
    av::SceneData scene;
    scene.objects.push_back(std::move(object));
    return QByteArray::fromStdString(av::scene_serialize(scene));
}

} // namespace

void RubyMainWindow::refresh_native_template_palette() {
    if (!m_template_palette_dock->toggleViewAction()->isChecked()) return;
    auto* viewport = active_native_viewport();
    if (!viewport || !viewport->hasScene()) {
        m_native_template_resources.reset();
        m_native_template_library.clear();
        m_template_palette->set_entries({});
        m_template_palette->set_editable(false);
        m_template_palette->set_message(tr("Open a scene to browse its templates."));
        return;
    }

    const auto& path = m_docs[m_active_doc].path;
    const auto resources = m_native_scenes.value(path).resources;
    m_template_palette->set_editable(!viewport->isSimulating() && !scene_has_user_text_edits(path));

    Caver::Proto::Scene scene;
    const auto bytes = viewport->sceneBytes();
    if (!scene.ParseFromArray(bytes.constData(), bytes.size())) return;
    const auto library = QByteArray::fromStdString(scene.object_library().SerializeAsString());
    if (resources == m_native_template_resources.lock() && library == m_native_template_library)
        return;
    m_native_template_resources = resources;
    m_native_template_library = library;

    m_template_palette->set_entries({});
    m_template_palette->set_message(tr("Loading scene templates…"));
    auto* watch = new QFutureWatcher<Catalog>(this);
    connect(watch, &QFutureWatcher<Catalog>::finished, this, [this, watch, resources, library] {
        watch->deleteLater();
        if (resources != m_native_template_resources.lock() || library != m_native_template_library)
            return;
        const auto catalog = watch->result();
        m_template_palette->set_entries(catalog.entries);
        if (!catalog.missing.isEmpty())
            m_template_palette->set_message(tr("Missing libraries: %1").arg(catalog.missing.join(", ")));
    });
    watch->setFuture(QtConcurrent::run([library, resources] {
        return readCatalog(library, resources->directory());
    }));
}

void RubyMainWindow::open_native_object_picker() {
    if (!native_scene_editable()) {
        set_status_indication(tr("Open a scene and finish any active edits before placing objects."), "#F59E0B", 4500);
        return;
    }
    auto* viewport = active_native_viewport();
    const auto resources = m_native_scenes.value(m_docs[m_active_doc].path).resources;
    if (!resources) return;

    QDialog dialog(this, Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setObjectName("NativeObjectPicker");
    dialog.setWindowTitle(tr("Add Object"));
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    dialog.setStyleSheet("#NativeObjectPicker, #NativeObjectPicker QQuickWidget { background: transparent; }");
    dialog.setMinimumSize(540, 400);
    dialog.resize(760, 550);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* view = new QQuickWidget(&dialog);
    auto format = view->format();
    format.setAlphaBufferSize(8);
    view->setFormat(format);
    view->setClearColor(Qt::transparent);
    view->setResizeMode(QQuickWidget::SizeRootObjectToView);
    layout->addWidget(view);
    view->setSource(QUrl(QStringLiteral("qrc:/ruby/authoring/PlaceObjectDialog.qml")));
    auto* picker = view->rootObject();
    if (!picker) {
        const auto errors = view->errors();
        set_status_indication(errors.isEmpty() ? tr("Could not open the object picker.") : errors.first().description(),
                              "#EF4444", 6000);
        return;
    }
    picker->setProperty("iconFamily", StudioTheme::fa_font().family());
    QObject::connect(picker, SIGNAL(confirmed()), &dialog, SLOT(accept()));
    QObject::connect(picker, SIGNAL(cancelled()), &dialog, SLOT(reject()));

    QFutureWatcher<QVariantList> watch;
    const auto sceneLibrary = native_scene::serializedObjectLibrary(viewport->sceneBytes());
    connect(&watch, &QFutureWatcher<QVariantList>::finished, picker, [picker, &watch] {
        picker->setProperty("catalog", watch.result());
        picker->setProperty("loading", false);
    });
    watch.setFuture(QtConcurrent::run([resources, sceneLibrary] {
        return pickerCatalog(sceneLibrary, resources->directory());
    }));
    view->setFocus(Qt::OtherFocusReason);
    if (dialog.exec() != QDialog::Accepted || active_native_viewport() != viewport || !native_scene_editable())
        return;
    const auto kind = picker->property("chosenKind").toString();
    const auto key = picker->property("chosenKey").toString();
    const auto name = picker->property("chosenName").toString();
    if (kind == "browse") {
        onAddModel();
    } else if (kind == "model") {
        add_native_model(key, name);
    } else if (kind == "primitive") {
        const auto id = key == "Empty" ? QStringLiteral("Object") : key;
        if (!viewport->appendObject(makePrimitive(key, id), id, viewport->placementPoint()))
            set_status_indication(tr("Could not place %1.").arg(name), "#EF4444", 5000);
    } else if (kind == "template") {
        const auto library = picker->property("chosenLibrary").toString();
        if (library.isEmpty()) {
            add_native_template(name);
            return;
        }
        const auto path = QDir(resources->directory()).filePath(library + ".scl");
        QFile file(path);
        const auto definition = file.open(QIODevice::ReadOnly) ? native_scene::serializedTemplate(file.readAll(), name)
                                                              : QByteArray();
        Caver::Proto::Scene single;
        single.add_object()->set_template_name(name.toStdString());
        if (!viewport->hasTemplate(name) && !viewport->hasTemplate(name + "_3d")) {
            single.mutable_object_library()->add_imported_library(library.toStdString());
            if (!definition.isEmpty() && viewport->appendObject(QByteArray::fromStdString(single.SerializeAsString()),
                                                              name, viewport->placementPoint()))
                return;
        } else if (!definition.isEmpty()) {
            const auto instance = native_scene::copyObjects(QByteArray::fromStdString(single.SerializeAsString()),
                                                             {0}, {{name, definition}});
            if (viewport->pasteSelection(instance)) return;
        }
        set_status_indication(tr("Could not place %1 from %2.").arg(name, library), "#EF4444", 5000);
    }
}

void RubyMainWindow::add_native_template(const QString& name, std::optional<QVector3D> placement) {
    auto* viewport = active_native_viewport();
    if (!native_scene_editable()) {
        set_status_indication(tr("Stop simulation and save scene text edits before adding a template."), "#F59E0B", 5000);
        return;
    }
    Caver::Proto::Scene single;
    single.add_object()->set_template_name(name.toStdString());
    if (!viewport->hasTemplate(name)) {
        const auto resources = m_native_scenes.value(m_docs[m_active_doc].path).resources;
        bool fromMonsters3d = false;
        if (resources) {
            const auto path = QDir(resources->directory()).filePath(QStringLiteral("monsters3d.scl"));
            QFile file(path);
            if (file.open(QIODevice::ReadOnly) &&
                !native_scene::serializedTemplate(file.readAll(), name).isEmpty()) {
                fromMonsters3d = true;
            }
        }
        if (!fromMonsters3d) {
            set_status_indication(tr("ReCaver could not resolve template %1.").arg(name), "#EF4444", 5000);
            return;
        }
        const auto library = native_scene::serializedObjectLibrary(viewport->sceneBytes());
        Caver::Proto::ObjectLibrary parsed;
        bool alreadyImported = false;
        if (parsed.ParseFromArray(library.constData(), library.size())) {
            for (int i = 0; i < parsed.imported_library_size(); ++i) {
                if (parsed.imported_library(i) == "monsters3d") {
                    alreadyImported = true;
                    break;
                }
            }
        }
        if (!alreadyImported)
            single.mutable_object_library()->add_imported_library("monsters3d");
    }
    if (!viewport->appendObject(QByteArray::fromStdString(single.SerializeAsString()), name,
                                placement.value_or(viewport->placementPoint()))) {
        set_status_indication(tr("Could not add template %1.").arg(name), "#EF4444", 5000);
    }
}

} // namespace ruby
