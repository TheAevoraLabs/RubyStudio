#include "model_sketch_panel.h"

#include "recaver_model_viewport.h"
#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/ModelSketch.h"
#include "caver/render/WorldMeshAsset.h"

#include <QCryptographicHash>
#include <QComboBox>
#include <QCheckBox>
#include <QButtonGroup>
#include <QToolButton>
#include <QMenu>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <map>
#include <vector>

namespace {
using Caver::WorldMeshAsset;
using Caver::Vector3;
using Caver::Editor::ModelSketch;
using Caver::Editor::SketchNode;
using Caver::Editor::SketchElement;
using Caver::Editor::WorldMeshDeformation;

QByteArray fileContents(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

QByteArray fingerprint(const QByteArray& bytes) {
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
}

QByteArray bytesOf(const std::vector<uint8_t>& bytes) {
    return QByteArray(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size()));
}

bool writeFile(const QString& path, const QByteArray& bytes) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

struct Sketch {
    bool glb = false;
    ModelSketch model;
    boost::shared_ptr<WorldMeshAsset> mesh;
    QByteArray diskFingerprint;
    QByteArray savedRevision;
    std::vector<QByteArray> history;
    int cursor = 0;

    QByteArray revision() const {
        if (glb) return QByteArray::fromStdString(model.Revision());
        std::vector<uint8_t> bytes;
        return mesh->SaveToBytes(bytes) ? bytesOf(bytes) : QByteArray{};
    }

    QByteArray preview() const {
        if (!glb) return revision();
        std::vector<uint8_t> bytes;
        return model.Serialize(bytes) ? bytesOf(bytes) : QByteArray{};
    }
};
} // namespace

struct ModelSketchPanel::State {
    RecaverModelViewport* viewport = nullptr;
    QString path;
    QString resources;
    std::map<QString, Sketch> documents;
    std::vector<SketchNode> nodes;
    QTreeWidget* tree = nullptr;
    QLineEdit* filter = nullptr;
    std::vector<QTreeWidgetItem*> items;
    QComboBox* mode = nullptr;
    QButtonGroup* tools = nullptr;
    QToolButton* rotate = nullptr;
    QToolButton* resize = nullptr;
    QCheckBox* local = nullptr;
    QCheckBox* snap = nullptr;
    QPushButton* apply = nullptr;

    SketchElement elementMode() const { return static_cast<SketchElement>(mode->currentIndex()); }
    int elementIndex() const {
        return elementMode() == SketchElement::Vertex ? vertex->value() :
               elementMode() == SketchElement::Face ? face->value() : -1;
    }
    void pick(int id) {
        if (id >= 0 && static_cast<std::size_t>(id) < items.size()) {
            if (items[id]->isHidden()) filter->clear();
            for (auto* parent = items[id]->parent(); parent; parent = parent->parent())
                parent->setExpanded(true);
            tree->setCurrentItem(items[id]);
            tree->scrollToItem(items[id]);
        } else {
            tree->setCurrentItem(nullptr);
        }
    }
    QSpinBox* vertex = nullptr;
    QSpinBox* face = nullptr;
    QDoubleSpinBox* amount = nullptr;
    std::array<QDoubleSpinBox*, 3> position{};
    std::array<QDoubleSpinBox*, 3> scale{};
    QWidget* meshTools = nullptr;
    QWidget* scaleRow = nullptr;
    QPushButton* duplicate = nullptr;
    QPushButton* undo = nullptr;
    QPushButton* redo = nullptr;
    QPushButton* save = nullptr;
    QPushButton* blender = nullptr;
    QLabel* status = nullptr;

    Sketch* active() {
        const auto it = documents.find(path);
        return it == documents.end() ? nullptr : &it->second;
    }

    int selection() const {
        const auto* item = tree->currentItem();
        return item ? item->data(0, Qt::UserRole).toInt() : -1;
    }
};

ModelSketchPanel::ModelSketchPanel(RecaverModelViewport* viewport, QWidget* parent)
    : QWidget(parent), state_(std::make_unique<State>()) {
    auto& s = *state_;
    s.viewport = viewport;
    setMinimumWidth(290);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    auto* layout = new QVBoxLayout(this);
    auto* title = new QLabel(tr("Model Sketch"), this);
    auto font = title->font();
    font.setBold(true);
    title->setFont(font);
    layout->addWidget(title);
    auto* commands = new QHBoxLayout;
    s.save = new QPushButton(tr("Save"), this);
    auto* saveCopy = new QPushButton(tr("Save Copy"), this);
    connect(saveCopy, &QPushButton::clicked, this, [this] {
        const auto* sketch = state_->active();
        if (!sketch) return;
        const QFileInfo file(state_->path);
        const QString suffix = sketch->glb ? QStringLiteral(".glb") : QStringLiteral(".wmesh");
        auto path = QFileDialog::getSaveFileName(this, tr("Save Sketch Copy"),
            file.dir().filePath(file.completeBaseName() + QStringLiteral("_copy") + suffix),
            sketch->glb ? tr("Binary glTF (*.glb)") : tr("WorldMesh (*.wmesh)"),
            nullptr, QFileDialog::DontConfirmOverwrite);
        if (path.isEmpty()) return;
        if (!path.endsWith(suffix, Qt::CaseInsensitive)) path += suffix;
        if (QFileInfo(path) == file) {
            save();
            return;
        }
        if (QFileInfo(path).exists() && QMessageBox::question(this, tr("Replace Asset"),
            tr("Replace %1 with this sketch?").arg(QFileInfo(path).fileName()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
        const auto bytes = sketch->preview();
        if (bytes.isEmpty() || !writeFile(path, bytes))
            QMessageBox::warning(this, tr("Save Sketch Copy"), tr("Ruby couldn't save %1.").arg(path));
        else {
            state_->status->setText(tr("Saved %1.").arg(QFileInfo(path).fileName()));
            emit assetSaved(path);
        }
    });
    s.undo = new QPushButton(tr("Undo"), this);
    s.redo = new QPushButton(tr("Redo"), this);
    commands->addWidget(s.save);
    commands->addWidget(saveCopy);
    commands->addWidget(s.undo);
    commands->addWidget(s.redo);
    layout->addLayout(commands);
    auto* transforms = new QHBoxLayout;
    s.tools = new QButtonGroup(this);
    const auto tool = [&](const QString& label, int id) {
        auto* button = new QToolButton(this);
        button->setText(label);
        button->setToolTip(tr("%1 (%2)").arg(label).arg(id + 1));
        button->setCheckable(true);
        button->setChecked(id == 0);
        s.tools->addButton(button, id);
        transforms->addWidget(button);
        return button;
    };
    tool(tr("Move"), 0);
    s.rotate = tool(tr("Rotate"), 1);
    s.resize = tool(tr("Scale"), 2);
    auto* frame = new QToolButton(this);
    frame->setText(tr("Frame"));
    frame->setToolTip(tr("Frame selection (F)"));
    transforms->addWidget(frame);
    connect(frame, &QToolButton::clicked, viewport, &RecaverModelViewport::frameSketchSelection);
    layout->addLayout(transforms);
    auto* options = new QHBoxLayout;
    s.mode = new QComboBox(this);
    s.mode->addItems({tr("Object"), tr("Vertex"), tr("Face")});
    s.local = new QCheckBox(tr("Local"), this);
    s.snap = new QCheckBox(tr("Snap"), this);
    options->addWidget(s.mode, 1);
    options->addWidget(s.local);
    options->addWidget(s.snap);
    layout->addLayout(options);
    const auto setTools = [this] {
        auto& s = *state_;
        s.viewport->setSketchTools(s.tools->checkedId(), s.local->isChecked(), s.snap->isChecked());
    };
    connect(s.tools, &QButtonGroup::idClicked, this, [setTools] { setTools(); });
    connect(viewport, &RecaverModelViewport::sketchToolRequested, this, [this, setTools](int operation) {
        auto* action = state_->tools->button(operation);
        if (!isVisible() || !action || !action->isEnabled()) return;
        action->setChecked(true);
        setTools();
    });
    connect(s.local, &QCheckBox::toggled, this, [setTools] { setTools(); });
    connect(s.snap, &QCheckBox::toggled, this, [setTools] { setTools(); });
    connect(s.mode, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        auto& s = *state_;
        const bool vertex = s.elementMode() == SketchElement::Vertex;
        s.rotate->setEnabled(!vertex);
        s.resize->setEnabled(!vertex);
        if (vertex) s.tools->button(0)->setChecked(true);
        s.viewport->setSketchMode(s.elementMode());
        s.viewport->setSketchTools(s.tools->checkedId(), s.local->isChecked(), s.snap->isChecked());
        showSelection();
    });
    s.filter = new QLineEdit(this);
    s.filter->setClearButtonEnabled(true);
    s.filter->setPlaceholderText(tr("Filter model hierarchy…"));
    layout->addWidget(s.filter);
    s.tree = new QTreeWidget(this);
    s.tree->setHeaderHidden(true);
    s.tree->setUniformRowHeights(true);
    s.tree->setMinimumHeight(140);
    layout->addWidget(s.tree, 1);
    connect(s.filter, &QLineEdit::textChanged, this, [this] { filterTree(); });
    auto* transform = new QFormLayout;
    auto addVector = [this](std::array<QDoubleSpinBox*, 3>& values, double initial) {
        auto* row = new QWidget(this);
        auto* axes = new QHBoxLayout(row);
        axes->setContentsMargins(0, 0, 0, 0);
        const char* labels[] = {"X ", "Y ", "Z "};
        for (int i = 0; i < 3; ++i) {
            values[i] = new QDoubleSpinBox(row);
            values[i]->setRange(-1000000, 1000000);
            values[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            values[i]->setMinimumWidth(68);
            values[i]->setDecimals(6);
            values[i]->setValue(initial);
            values[i]->setPrefix(QString::fromLatin1(labels[i]));
            axes->addWidget(values[i]);
        }
        return row;
    };
    transform->addRow(tr("Position"), addVector(s.position, 0.0));
    s.scaleRow = addVector(s.scale, 1.0);
    transform->addRow(tr("Scale"), s.scaleRow);
    layout->addLayout(transform);
    s.apply = new QPushButton(tr("Apply Transform"), this);
    layout->addWidget(s.apply);
    s.duplicate = new QPushButton(tr("Duplicate Node Branch"), this);
    layout->addWidget(s.duplicate);
    s.meshTools = new QWidget(this);
    auto* meshLayout = new QFormLayout(s.meshTools);
    s.vertex = new QSpinBox(this);
    s.face = new QSpinBox(this);
    s.amount = new QDoubleSpinBox(this);
    s.amount->setRange(-100000.0, 100000.0);
    s.amount->setValue(0.25);
    meshLayout->addRow(tr("Vertex"), s.vertex);
    meshLayout->addRow(tr("Triangle"), s.face);
    meshLayout->addRow(tr("Amount"), s.amount);
    s.amount->setToolTip(tr("Extrude distance, or taper/bulge change relative to 1.0"));
    auto* resize = new QPushButton(tr("Scale Mesh"), this);
    meshLayout->addRow(resize);
    connect(resize, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        auto* sketch = s.active();
        if (!sketch || sketch->glb) return;
        const Vector3 scale(s.scale[0]->value(), s.scale[1]->value(), s.scale[2]->value());
        if (Caver::Editor::DeformWorldMesh(*sketch->mesh, WorldMeshDeformation::Scale, scale)) {
            for (auto* axis : s.scale) axis->setValue(1.0);
            change(s.selection());
        } else s.status->setText(tr("Each scale factor must be positive."));
    });
    auto* deform = new QHBoxLayout;
    auto* extrude = new QPushButton(tr("Extrude"), this);
    auto* inset = new QPushButton(tr("Inset"), this);
    auto* taper = new QPushButton(tr("Taper"), this);
    auto* bulge = new QPushButton(tr("Bulge"), this);
    deform->addWidget(extrude);
    deform->addWidget(inset);
    deform->addWidget(taper);
    deform->addWidget(bulge);
    meshLayout->addRow(deform);
    layout->addWidget(s.meshTools);
    s.blender = new QPushButton(tr("Open Saved Model in Blender"), this);
    layout->addWidget(s.blender);
    s.status = new QLabel(this);
    s.status->setWordWrap(true);
    layout->addWidget(s.status);

    connect(s.save, &QPushButton::clicked, this, [this] { save(); });
    connect(s.undo, &QPushButton::clicked, this, [this] { undo(); });
    connect(s.redo, &QPushButton::clicked, this, [this] { redo(); });
    connect(s.tree, &QTreeWidget::currentItemChanged, this, [this] { showSelection(); });
    connect(s.vertex, qOverload<int>(&QSpinBox::valueChanged), this, [this] { showSelection(); });
    connect(viewport, &RecaverModelViewport::worldMeshVertexPicked, this, [this](int part, int vertex) {
        auto& s = *state_;
        if (!s.active() || s.active()->glb || !isVisible()) return;
        s.pick(part);
        s.vertex->setValue(vertex);
    });
    connect(viewport, &RecaverModelViewport::worldMeshFacePicked, this, [this](int part, int face) {
        auto& s = *state_;
        if (!s.active() || s.active()->glb || !isVisible()) return;
        s.pick(part);
        s.face->setValue(face);
    });
    connect(s.face, qOverload<int>(&QSpinBox::valueChanged), this, [this] { showSelection(); });
    connect(viewport, &RecaverModelViewport::sketchObjectPicked, this, [this](int id) {
        if (isVisible()) state_->pick(id);
    });
    connect(viewport, &RecaverModelViewport::sketchOverlapRequested, this,
            [this](const QList<int>& ids, const QPoint& global) {
        if (!isVisible()) return;
        QMenu menu(this);
        for (const int id : ids) {
            if (id < 0 || static_cast<std::size_t>(id) >= state_->items.size()) continue;
            const auto label = state_->items[id]->text(0);
            menu.addAction(label, this, [this, id] { state_->mode->setCurrentIndex(0); state_->pick(id); });
        }
        if (!menu.isEmpty()) menu.exec(global);
    });
    connect(viewport, &RecaverModelViewport::sketchTransformCommitted, this,
            [this](const Caver::Matrix4& transform) {
        auto& s = *state_;
        auto* sketch = s.active();
        const int selected = s.selection();
        if (!sketch || selected < 0 || !isVisible()) return;
        if (sketch->glb) {
            std::string error;
            if (!sketch->model.TransformWorld(selected, transform, error)) {
                s.status->setText(QString::fromStdString(error));
                return;
            }
        } else if (!Caver::Editor::TransformWorldMeshSelection(*sketch->mesh, selected,
                                    s.elementMode(), s.elementIndex(), transform)) {
            return;
        }
        change(selected);
    });
    connect(s.apply, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        auto* sketch = s.active();
        const int selected = s.selection();
        if (!sketch || selected < 0) return;
        std::array<float, 3> position{}, scale{};
        for (int i = 0; i < 3; ++i) {
            position[i] = static_cast<float>(s.position[i]->value());
            scale[i] = static_cast<float>(s.scale[i]->value());
        }
        if (sketch->glb) {
            std::string error;
            if (!sketch->model.SetTransform(selected, position, scale, error)) {
                s.status->setText(QString::fromStdString(error));
                return;
            }
        } else {
            const auto pivot = Caver::Editor::WorldMeshSelectionPivot(*sketch->mesh, selected,
                                            s.elementMode(), s.elementIndex());
            auto transform = Caver::Matrix4::identityMatrix;
            transform.m[12] = position[0] - pivot.x;
            transform.m[13] = position[1] - pivot.y;
            transform.m[14] = position[2] - pivot.z;
            if (!Caver::Editor::TransformWorldMeshSelection(*sketch->mesh, selected,
                        s.elementMode(), s.elementIndex(), transform)) return;
        }
        change(selected);
    });
    connect(s.duplicate, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        auto* sketch = s.active();
        if (!sketch || !sketch->glb || s.selection() < 0) return;
        std::size_t copy = 0;
        std::string error;
        if (sketch->model.Duplicate(s.selection(), copy, error)) change(static_cast<int>(copy));
        else s.status->setText(QString::fromStdString(error));
    });
    connect(extrude, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        auto* sketch = s.active();
        const int selected = s.selection();
        if (!sketch || sketch->glb || selected < 0) return;
        Caver::WorldMeshComponent geometry;
        geometry.SetLocalAsset(sketch->mesh);
        if (s.amount->value() != 0.0 &&
            geometry.ExtrudeSubmeshFace(selected, s.face->value(), s.amount->value())) {
            sketch->mesh = geometry.Asset();
            change(selected);
        } else {
            s.status->setText(tr("Select a valid triangle and a nonzero extrusion amount."));
        }
    });
    connect(inset, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        auto* sketch = s.active();
        const int selected = s.selection();
        if (!sketch || sketch->glb || selected < 0) return;
        if (Caver::Editor::InsetWorldMeshFace(*sketch->mesh, selected, s.face->value(), s.amount->value()))
            change(selected);
    });
    auto deformMesh = [this](WorldMeshDeformation kind) {
        auto& s = *state_;
        auto* sketch = s.active();
        if (!sketch || sketch->glb) return;
        const float amount = s.amount->value();
        if (Caver::Editor::DeformWorldMesh(*sketch->mesh, kind, Vector3(1.0f + amount, 1, 1.0f + amount)))
            change(s.selection());
        else s.status->setText(tr("The taper or bulge amount must be greater than −1."));
    };
    connect(taper, &QPushButton::clicked, this, [deformMesh] { deformMesh(WorldMeshDeformation::Taper); });
    connect(bulge, &QPushButton::clicked, this, [deformMesh] { deformMesh(WorldMeshDeformation::Bulge); });
    connect(s.blender, &QPushButton::clicked, this, [this] {
        auto& s = *state_;
        if (!save()) return;
        const QString executable = QStandardPaths::findExecutable(QStringLiteral("blender"));
        if (executable.isEmpty()) {
            s.status->setText(tr("Ruby couldn't find Blender on your PATH."));
            return;
        }
        const QString import = QStringLiteral(
            "import bpy,sys; bpy.ops.import_scene.gltf(filepath=sys.argv[sys.argv.index('--')+1])");
        if (!QProcess::startDetached(executable, {QStringLiteral("--python-expr"), import,
                                                QStringLiteral("--"), s.path}))
            s.status->setText(tr("Blender could not be started."));
    });
    hide();
}

ModelSketchPanel::~ModelSketchPanel() = default;

bool ModelSketchPanel::supports(const QString& path) {
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == QStringLiteral("glb") || suffix == QStringLiteral("wmesh");
}

void ModelSketchPanel::activate(const QString& path, const QString& resources) {
    state_->path = path;
    state_->resources = resources;
    if (!editing()) {
        hide();
        return;
    }
    const auto bytes = state_->active()->preview();
    state_->viewport->previewSketch(path, resources, bytes);
    rebuildTree();
    show();
}

bool ModelSketchPanel::begin() {
    auto& s = *state_;
    if (!supports(s.path)) return false;
    if (!editing()) {
        Sketch sketch;
        const auto bytes = fileContents(s.path);
        sketch.glb = s.path.endsWith(QStringLiteral(".glb"), Qt::CaseInsensitive);
        std::string error;
        bool valid;
        if (sketch.glb) {
            valid = sketch.model.Open(bytes.constData(), bytes.size(), error);
        } else {
            sketch.mesh.reset(new WorldMeshAsset);
            valid = sketch.mesh->LoadFromBytes(reinterpret_cast<const uint8_t*>(bytes.constData()), bytes.size())
                && !sketch.mesh->IsEmpty();
        }
        if (!valid) {
            QMessageBox::warning(this, tr("Open Sketch"), error.empty()
                ? tr("Ruby couldn't read geometry from this asset.") : QString::fromStdString(error));
            return false;
        }
        sketch.savedRevision = sketch.revision();
        sketch.diskFingerprint = fingerprint(bytes);
        sketch.history.push_back(sketch.savedRevision);
        s.documents.emplace(s.path, std::move(sketch));
    }
    activate(s.path, s.resources);
    return true;
}

bool ModelSketchPanel::editing() const { return state_->active() != nullptr; }

bool ModelSketchPanel::dirty(const QString& path) const {
    const auto it = state_->documents.find(path);
    return it != state_->documents.end() &&
           it->second.history[it->second.cursor] != it->second.savedRevision;
}

void ModelSketchPanel::undo() { stepHistory(-1); }
void ModelSketchPanel::redo() { stepHistory(1); }

void ModelSketchPanel::rebuildTree(int selection) {
    auto& s = *state_;
    auto* sketch = s.active();
    if (!sketch) return;
    const QSignalBlocker treeSignal(s.tree);
    const bool hadSelection = s.tree->currentItem() != nullptr;
    std::vector<bool> expanded;
    for (auto* item : s.items) expanded.push_back(item->isExpanded());
    s.tree->clear();
    s.items.clear();
    auto& items = s.items;
    auto addItem = [&items](int index, const QString& label) {
        auto* item = new QTreeWidgetItem(QStringList{label});
        item->setData(0, Qt::UserRole, index);
        items.push_back(item);
        return item;
    };
    if (sketch->glb) {
        std::string error;
        if (sketch->model.Nodes(s.nodes, error)) {
            for (const auto& node : s.nodes) {
                const auto label = QString::fromStdString(node.name);
                auto* item = addItem(static_cast<int>(node.index),
                    label.isEmpty() ? tr("Node %1").arg(node.index) : label);
                item->setToolTip(0, tr("Node %1").arg(node.index));
            }
            for (const auto& node : s.nodes) {
                if (node.parent < items.size()) items[node.parent]->addChild(items[node.index]);
                else s.tree->addTopLevelItem(items[node.index]);
            }
        } else s.status->setText(QString::fromStdString(error));
    } else {
        const auto& parts = sketch->mesh->Submeshes();
        for (std::size_t i = 0; i < parts.size(); ++i) {
            const auto name = QString::fromStdString(parts[i].name);
            s.tree->addTopLevelItem(addItem(static_cast<int>(i),
                name.isEmpty() ? tr("Part %1").arg(i + 1) : name));
        }
    }
    s.tree->setExpandsOnDoubleClick(true);
    if (expanded.empty() && items.size() < 120) s.tree->expandAll();
    else {
        for (std::size_t i = 0; i < std::min(expanded.size(), items.size()); ++i)
            items[i]->setExpanded(expanded[i]);
    }
    filterTree();
    s.pick(selection >= 0 && static_cast<std::size_t>(selection) < items.size()
        ? selection : (hadSelection && !items.empty() ? 0 : -1));
    if (sketch->glb) s.mode->setCurrentIndex(0);
    s.mode->setVisible(!sketch->glb);
    s.meshTools->setVisible(!sketch->glb);
    s.duplicate->setVisible(sketch->glb);
    s.blender->setVisible(sketch->glb);
    s.undo->setEnabled(sketch->cursor > 0);
    s.redo->setEnabled(sketch->cursor + 1 < static_cast<int>(sketch->history.size()));
    const bool dirty = this->dirty(s.path);
    s.save->setEnabled(dirty);
    s.status->setText(dirty ? tr("Unsaved edits") : (sketch->glb
        ? tr("Click geometry to select its node. Alt-click lists overlapping nodes.")
        : tr("%1 collision triangles. Choose Object, Vertex or Face to pick in the viewport.").arg(
            sketch->mesh->TotalCollisionTriangleCount())));
    showSelection();
}

void ModelSketchPanel::filterTree() {
    const auto query = state_->filter->text().trimmed();
    const auto visit = [&](auto&& visit, QTreeWidgetItem* item, bool parentMatches) -> bool {
        const bool matches = parentMatches || query.isEmpty() || item->text(0).contains(query, Qt::CaseInsensitive);
        bool childMatches = false;
        for (int i = 0; i < item->childCount(); ++i)
            childMatches |= visit(visit, item->child(i), matches);
        item->setHidden(!matches && !childMatches);
        if (!query.isEmpty() && childMatches && !matches) item->setExpanded(true);
        return matches || childMatches;
    };
    for (int i = 0; i < state_->tree->topLevelItemCount(); ++i)
        visit(visit, state_->tree->topLevelItem(i), false);
}

void ModelSketchPanel::showSelection() {
    auto& s = *state_;
    auto* sketch = s.active();
    const int selected = s.selection();
    if (!sketch) return;
    s.apply->setEnabled(selected >= 0);
    s.duplicate->setEnabled(selected >= 0);
    if (selected < 0) {
        s.viewport->setSketchSelection(-1, s.elementMode(), -1);
        return;
    }
    if (sketch->glb && static_cast<std::size_t>(selected) < s.nodes.size()) {
        const auto& node = s.nodes[selected];
        const auto& p = node.worldPosition;
        const auto& q = node.worldOrientation;
        s.viewport->setSketchSelection(selected, SketchElement::Object, -1, {p.x, p.y, p.z},
                                        QQuaternion(q.w, q.x, q.y, q.z));
        for (int i = 0; i < 3; ++i) {
            s.position[i]->setValue(node.translation[i]);
            s.scale[i]->setValue(node.scale[i]);
        }
    } else if (!sketch->glb && static_cast<std::size_t>(selected) < sketch->mesh->Submeshes().size()) {
        const auto& part = sketch->mesh->Submeshes()[selected];
        const QSignalBlocker vertexSignal(s.vertex), faceSignal(s.face);
        s.vertex->setMaximum(std::max(0, static_cast<int>(part.vertices.size()) - 1));
        s.face->setMaximum(std::max(0, static_cast<int>(part.indices.size() / 3) - 1));
        const auto pivot = Caver::Editor::WorldMeshSelectionPivot(*sketch->mesh, selected,
                                           s.elementMode(), s.elementIndex());
        s.viewport->setSketchSelection(selected, s.elementMode(), s.elementIndex(),
                                        {pivot.x, pivot.y, pivot.z});
        s.position[0]->setValue(pivot.x);
        s.position[1]->setValue(pivot.y);
        s.position[2]->setValue(pivot.z);
    }
}

void ModelSketchPanel::change(int preferredSelection) {
    auto& s = *state_;
    auto& sketch = *s.active();
    auto revision = sketch.revision();
    if (revision.isEmpty() || revision == sketch.history[sketch.cursor]) return;
    sketch.history.resize(sketch.cursor + 1);
    sketch.history.push_back(std::move(revision));
    if (sketch.history.size() > 32) sketch.history.erase(sketch.history.begin());
    sketch.cursor = static_cast<int>(sketch.history.size()) - 1;
    s.viewport->previewSketch(s.path, s.resources, sketch.preview());
    rebuildTree(preferredSelection);
    emit changed();
}

void ModelSketchPanel::stepHistory(int direction) {
    auto& s = *state_;
    auto* sketch = s.active();
    if (!sketch) return;
    const int next = sketch->cursor + direction;
    if (next < 0 || next >= static_cast<int>(sketch->history.size())) return;
    const auto& revision = sketch->history[next];
    if (sketch->glb) sketch->model.Restore(revision.toStdString());
    else if (!sketch->mesh->LoadFromBytes(reinterpret_cast<const uint8_t*>(revision.constData()),
                                           revision.size())) return;
    sketch->cursor = next;
    s.viewport->previewSketch(s.path, s.resources, sketch->preview());
    rebuildTree(s.selection());
    emit changed();
}

bool ModelSketchPanel::save() { return saveDocument(state_->path); }

bool ModelSketchPanel::saveDocument(const QString& path) {
    auto& s = *state_;
    const auto it = s.documents.find(path);
    if (it == s.documents.end()) return true;
    auto& sketch = it->second;
    const auto revision = sketch.revision();
    if (revision == sketch.savedRevision) return true;
    if (fingerprint(fileContents(path)) != sketch.diskFingerprint) {
        QMessageBox::warning(this, tr("Save Sketch"),
            tr("%1 changed on disk. Your sketch is still open.").arg(QFileInfo(path).fileName()));
        return false;
    }
    const auto preview = sketch.preview();
    if (preview.isEmpty() || !writeFile(path, preview)) {
        QMessageBox::warning(this, tr("Save Sketch"), tr("Ruby couldn't save %1.").arg(path));
        return false;
    }
    sketch.savedRevision = revision;
    sketch.diskFingerprint = fingerprint(preview);
    if (path == s.path) rebuildTree(s.selection());
    emit changed();
    emit assetSaved(path);
    return true;
}

bool ModelSketchPanel::finish(const QString& path) {
    auto& s = *state_;
    const auto it = s.documents.find(path);
    if (it == s.documents.end()) return true;
    if (dirty(path)) {
        const auto choice = QMessageBox::question(this, tr("Unsaved Model Sketch"),
            tr("Save edits to %1?").arg(QFileInfo(path).fileName()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (choice == QMessageBox::Cancel || (choice == QMessageBox::Save && !saveDocument(path)))
            return false;
    }
    s.documents.erase(it);
    if (path == s.path) hide();
    emit changed();
    return true;
}

QString ModelSketchPanel::createWorldMesh(QWidget* parent, const QString& directory) {
    const QStringList shapes{tr("Box"), tr("Plane"), tr("Sphere"), tr("Cylinder"), tr("Ramp")};
    bool ok = false;
    const QString choice = QInputDialog::getItem(parent, tr("New WorldMesh"), tr("Shape"), shapes, 0, false, &ok);
    if (!ok) return {};
    auto path = QFileDialog::getSaveFileName(parent, tr("New WorldMesh"),
        QDir(directory).filePath(QStringLiteral("mesh.wmesh")), tr("WorldMesh (*.wmesh)"));
    if (path.isEmpty()) return {};
    if (!path.endsWith(QStringLiteral(".wmesh"), Qt::CaseInsensitive)) path += QStringLiteral(".wmesh");
    boost::shared_ptr<WorldMeshAsset> mesh;
    switch (shapes.indexOf(choice)) {
    case 1: mesh = WorldMeshAsset::CreateBox(Vector3(4, 0.2f, 4), 2, 0, 2); break;
    case 2: mesh = WorldMeshAsset::CreateSphere(); break;
    case 3: mesh = WorldMeshAsset::CreateCylinder(); break;
    case 4: mesh = WorldMeshAsset::CreatePrism(Vector3(2, 1, 2)); break;
    default: mesh = WorldMeshAsset::CreateBox(Vector3(2, 1, 2), 1, 1, 1); break;
    }
    std::vector<uint8_t> bytes;
    if (!mesh || !mesh->SaveToBytes(bytes) || !writeFile(path, bytesOf(bytes))) {
        QMessageBox::warning(parent, tr("New WorldMesh"), tr("Ruby couldn't create %1.").arg(path));
        return {};
    }
    return path;
}
