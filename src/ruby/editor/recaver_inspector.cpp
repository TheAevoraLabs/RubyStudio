#include "recaver_inspector.h"
#include "recaver_components_panel.h"
#include "world_mesh_panel.h"
#include "studio/recaver_viewport.h"
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QSplitter>
#include <QToolButton>
#include <QTabWidget>
#include <QListWidget>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVector3D>
#include <QtMath>

namespace ruby {

RecaverInspector::RecaverInspector(RecaverViewport* viewport, const QList<QAction*>& addActions,
                                     QAction* editSource, QAction* addCollision, QWidget* parent)
    : QWidget(parent), m_viewport(viewport), m_objects(new QListWidget(this)),
      m_filter(new QLineEdit(this)), m_add(new QToolButton(this)),
      m_objectCount(new QLabel(this)), m_objectName(new QLabel(this)),
      m_transformPanel(new QWidget(this)), m_form(new QFormLayout),
      m_selectionHint(new QLabel(tr("Select a scene object to see its properties."), this)),
      m_details(new QScrollArea(this)), m_propertyTabs(new QTabWidget(this)),
      m_components(new RecaverComponentsPanel(editSource, addCollision, m_propertyTabs)),
      m_worldMesh(new WorldMeshPanel(viewport, m_propertyTabs)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* split = new QSplitter(Qt::Vertical, this);
    split->setChildrenCollapsible(false);
    layout->addWidget(split);

    auto* outliner = new QWidget(split);
    auto* outlinerLayout = new QVBoxLayout(outliner);
    outlinerLayout->setContentsMargins(0, 0, 0, 0);
    outlinerLayout->setSpacing(0);

    auto* header = new QWidget(outliner);
    header->setObjectName("SceneOutlinerHeader");
    auto* toolbar = new QHBoxLayout(header);
    toolbar->setContentsMargins(10, 5, 8, 5);
    auto* title = new QLabel(tr("Scene Objects"), header);
    title->setProperty("role", "section");
    toolbar->addWidget(title);
    m_objectCount->setProperty("role", "muted");
    toolbar->addWidget(m_objectCount);
    toolbar->addStretch();
    m_add->setText(tr("+ Add"));
    m_add->setObjectName("SceneAddMenu");
    m_add->setAccessibleName(tr("Add to Scene"));
    m_add->setToolTip(tr("Create an object or add a model to the scene"));
    m_add->setPopupMode(QToolButton::InstantPopup);
    auto* addMenu = new QMenu(m_add);
    addMenu->addActions(addActions);
    m_add->setMenu(addMenu);
    toolbar->addWidget(m_add);
    outlinerLayout->addWidget(header);

    auto* filterRow = new QHBoxLayout;
    filterRow->setContentsMargins(8, 6, 8, 6);
    m_filter->setObjectName("SceneObjectFilter");
    m_filter->setAccessibleName(tr("Filter scene objects"));
    m_filter->setPlaceholderText(tr("Filter objects…"));
    m_filter->setClearButtonEnabled(true);
    filterRow->addWidget(m_filter);
    outlinerLayout->addLayout(filterRow);

    m_objects->setObjectName("SceneObjectList");
    m_objects->setAccessibleName(tr("Scene objects"));
    m_objects->setAlternatingRowColors(true);
    m_objects->setUniformItemSizes(true);
    m_objects->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_objects->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_objects, &QListWidget::customContextMenuRequested, this, [this](const QPoint& point) {
        if (const auto* item = m_objects->itemAt(point))
            emit m_viewport->objectMenuRequested(m_objects->row(item), m_objects->viewport()->mapToGlobal(point));
    });
    outlinerLayout->addWidget(m_objects, 1);
    split->addWidget(outliner);

    auto* properties = new QWidget(split);
    auto* propertiesLayout = new QVBoxLayout(properties);
    propertiesLayout->setContentsMargins(8, 8, 8, 5);
    auto* propertiesTitle = new QLabel(tr("Properties"), properties);
    propertiesTitle->setProperty("role", "section");
    propertiesLayout->addWidget(propertiesTitle);
    m_selectionHint->setProperty("role", "muted");
    m_selectionHint->setWordWrap(true);
    propertiesLayout->addWidget(m_selectionHint);
    m_propertyTabs->setObjectName("ScenePropertyTabs");
    m_propertyTabs->setDocumentMode(true);
    m_propertyTabs->addTab(m_details, tr("Transform"));
    m_propertyTabs->addTab(m_components, tr("Components"));
    m_propertyTabs->addTab(m_worldMesh, tr("WorldMesh"));
    connect(m_propertyTabs, &QTabWidget::currentChanged, this, [this] {
        m_selectionHint->setVisible(m_propertyTabs->currentIndex() == 0 &&
                                    m_viewport->selectedObjectIndex() < 0);
        refreshComponents();
        if (m_propertyTabs->currentWidget() == m_worldMesh)
            m_worldMesh->refreshFromSelection();
    });
    propertiesLayout->addWidget(m_propertyTabs, 1);
    split->addWidget(properties);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);
    split->setSizes({300, 235});

    auto* propertyFields = new QVBoxLayout(m_transformPanel);
    propertyFields->setContentsMargins(2, 0, 2, 6);
    m_objectName->setObjectName("InspectorSelection");
    m_objectName->setTextFormat(Qt::PlainText);
    m_objectName->setWordWrap(true);
    propertyFields->addWidget(m_objectName);
    propertyFields->addLayout(m_form);
    propertyFields->addStretch();
    connect(m_filter, &QLineEdit::textChanged, this, &RecaverInspector::filterObjects);
    m_form->setContentsMargins(0, 0, 0, 0);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    const QString labels[] = {
        tr("Position X"), tr("Position Y"), tr("Depth Z"),
        tr("Rotation X"), tr("Rotation Y"), tr("Rotation Z"), tr("Scale")
    };
    for (size_t i = 0; i < m_fields.size(); ++i) {
        auto* field = new QDoubleSpinBox(this);
        m_fields[i] = field;
        field->setDecimals(6);
        field->setRange(-1e12, 1e12);
        field->setKeyboardTracking(false);
        if (i >= 3 && i < 6) {
            field->setSuffix(QStringLiteral("°"));
            field->setRange(-36000, 36000);
        }
        m_form->addRow(labels[i], field);
        connect(field, &QDoubleSpinBox::editingFinished, this, [this, i]() {
            const int row = m_objects->currentRow();
            QVector3D p, rotation;
            float scale;
            if (!m_viewport->objectTransform(row, &p, &rotation, &scale)) return;
            const float value = static_cast<float>(m_fields[i]->value());
            if (i >= 3 && i < 6) {
                rotation[static_cast<int>(i - 3)] = value;
                m_viewport->setObjectRotation(row, rotation);
            } else {
                if (i < 3) p[static_cast<int>(i)] = value;
                else scale = value;
                m_viewport->setObjectTransform(row, p, scale);
            }
            showTransform(row);
        });
    }
    for (size_t i = 0; i < m_modelRotation.size(); ++i) {
        auto* field = new QDoubleSpinBox(this);
        m_modelRotation[i] = field;
        field->setDecimals(4);
        field->setRange(-36000, 36000);
        field->setKeyboardTracking(false);
        field->setSuffix(QStringLiteral("°"));
        m_form->addRow(i == 0 ? tr("Model rotation X") : tr("Model rotation Y"), field);
        connect(field, &QDoubleSpinBox::editingFinished, this, [this, field, i]() {
            const int row = m_objects->currentRow();
            float x, y;
            if (!m_viewport->modelRotation(row, x, y)) return;
            (i == 0 ? x : y) = qDegreesToRadians(static_cast<float>(field->value()));
            m_viewport->setModelRotation(row, x, y);
            showTransform(row);
        });
    }
    m_details->setFrameShape(QFrame::NoFrame);
    m_details->setWidgetResizable(true);
    m_details->setWidget(m_transformPanel);
    connect(m_objects, &QListWidget::itemSelectionChanged, this, &RecaverInspector::exportSelection);
    connect(viewport, &RecaverViewport::objectSelectionSetChanged, this, &RecaverInspector::syncSelection);
    connect(viewport, &RecaverViewport::objectTransformChanged, this, [this](int row) {
        if (m_objects->currentRow() == row) showTransform(row);
    });
    connect(viewport, &RecaverViewport::stateChanged, this, &RecaverInspector::reload);
    reload();
}

void RecaverInspector::reload() {
    const QSignalBlocker block(m_objects);
    const int count = m_viewport->objectCount();
    if (m_objects->count() != count) m_objects->clear();
    for (int row = 0; row < count; ++row) {
        QString label = m_viewport->objectName(row);
        if (label.isEmpty()) label = tr("Unnamed object %1").arg(row + 1);
        if (auto* item = m_objects->item(row))
            item->setText(label);
        else
            m_objects->addItem(label);
    }
    m_add->setEnabled(m_viewport->hasScene() && !m_viewport->isSimulating());
    filterObjects();
    syncSelection(m_viewport->selectedObjectIndices(), m_viewport->selectedObjectIndex());
}

void RecaverInspector::filterObjects() {
    const QSignalBlocker block(m_objects);
    const QString query = m_filter->text().trimmed();
    int shown = 0;
    for (int row = 0; row < m_objects->count(); ++row) {
        auto* item = m_objects->item(row);
        const bool match = item->text().contains(query, Qt::CaseInsensitive);
        item->setHidden(!match);
        shown += match;
    }
    m_objectCount->setText(query.isEmpty() ? QString::number(shown)
                                           : tr("%1 / %2").arg(shown).arg(m_objects->count()));
}

void RecaverInspector::exportSelection() {
    QList<int> selected;
    for (auto* item : m_objects->selectedItems())
        selected.append(m_objects->row(item));
    const int current = m_objects->currentRow();
    m_viewport->selectObjects(selected, selected.contains(current) ? current : selected.value(0, -1));
}

void RecaverInspector::syncSelection(const QList<int>& indices, int primary) {
    const QSignalBlocker block(m_objects);
    m_objects->clearSelection();
    m_objects->setCurrentRow(primary, QItemSelectionModel::NoUpdate);
    for (int row : indices) {
        if (auto* item = m_objects->item(row))
            item->setSelected(true);
    }
    showTransform(primary);
    m_componentsDirty = true;
    refreshComponents();
    if (m_worldMesh) m_worldMesh->refreshFromSelection();
}

void RecaverInspector::showComponents() {
    m_propertyTabs->setCurrentWidget(m_components);
    refreshComponents();
}

void RecaverInspector::refreshComponents() {
    if (!m_componentsDirty || m_propertyTabs->currentWidget() != m_components) return;
    m_components->inspect(m_viewport->inspectObject(m_viewport->selectedObjectIndex()));
    m_componentsDirty = false;
}

void RecaverInspector::showTransform(int row) {
    QVector3D position, rotation;
    float scale = 1;
    const bool valid = row >= 0 && m_viewport->objectTransform(row, &position, &rotation, &scale);
    m_selectionHint->setVisible(!valid && m_propertyTabs->currentIndex() == 0);
    m_transformPanel->setVisible(valid);
    m_objectName->setText(valid ? m_viewport->objectName(row) : QString());
    const double values[] = {position.x(), position.y(), position.z(),
                             rotation.x(), rotation.y(), rotation.z(), scale};
    for (size_t i = 0; i < m_fields.size(); ++i) {
        m_fields[i]->setEnabled(valid && !m_viewport->isSimulating());
        m_fields[i]->setValue(values[i]);
    }
    float angles[] = {0, 0};
    const bool model = valid && m_viewport->modelRotation(row, angles[0], angles[1]);
    for (size_t i = 0; i < m_modelRotation.size(); ++i) {
        m_modelRotation[i]->setVisible(model);
        m_form->labelForField(m_modelRotation[i])->setVisible(model);
        m_modelRotation[i]->setEnabled(model && !m_viewport->isSimulating());
        m_modelRotation[i]->setValue(qRadiansToDegrees(angles[i]));
    }
}

}
