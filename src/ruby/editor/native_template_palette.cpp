#include "ruby_main_window.h"

#include "scene_resources.h"
#include "studio/recaver_viewport.h"
#include "caver/proto/Scene.pb.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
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
    Caver::Proto::ObjectLibrary library;
    if (library.ParseFromArray(bytes.constData(), bytes.size())) {
        std::unordered_set<std::string> names;
        QSet<QString> imports;
        collectTemplates(library, QDir(resources), {}, names, imports, catalog);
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

void RubyMainWindow::add_native_template(const QString& name) {
    auto* viewport = active_native_viewport();
    if (!viewport || !viewport->hasScene() || viewport->isSimulating() ||
        scene_has_user_text_edits(m_docs[m_active_doc].path)) {
        set_status_indication(tr("Stop simulation and save scene text edits before adding a template."), "#F59E0B", 5000);
        return;
    }
    if (!viewport->hasTemplate(name)) {
        set_status_indication(tr("ReCaver could not resolve template %1.").arg(name), "#EF4444", 5000);
        return;
    }
    Caver::Proto::Scene single;
    single.add_object()->set_template_name(name.toStdString());
    if (!viewport->appendObject(QByteArray::fromStdString(single.SerializeAsString()), name,
                                viewport->placementPoint())) {
        set_status_indication(tr("Could not add template %1.").arg(name), "#EF4444", 5000);
    }
}

} // namespace ruby
