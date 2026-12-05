#include "recaver_inspector.h"
#include "recaver_components_panel.h"
#include "world_mesh_panel.h"
#include "studio/recaver_viewport.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QPushButton>
#include <QFormLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>
#include <QTreeWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVector3D>
#include <QtMath>

namespace ruby {

namespace {
constexpr int ObjectIndexRole = Qt::UserRole;
constexpr int SearchTermsRole = Qt::UserRole + 1;
}

RecaverInspector::RecaverInspector(RecaverViewport* viewport, const QList<QAction*>& addActions,
                                     QAction* editSource, QAction* editLibrary, QAction* addCollision,
                                     std::function<bool()> authoring, QWidget* parent,
                                     std::shared_ptr<SceneResources> resources)
    : QWidget(parent), m_viewport(viewport), m_outliner(new QWidget(this)), m_objects(new QTreeWidget(m_outliner)),
      m_filter(new QLineEdit(this)), m_add(new QToolButton(this)),
      m_objectCount(new QLabel(this)), m_objectName(new QLabel(this)), m_objectSummary(new QLabel(this)),
      m_templateName(new QLabel(this)), m_templateSource(new QToolButton(this)), m_name(new QLineEdit(this)),
      m_hidden(new QCheckBox(tr("Hidden in game"), this)), m_identityError(new QLabel(this)),
      m_meshes(new QLabel(this)), m_textures(new QLabel(this)), m_backgrounds(new QLabel(this)),
      m_componentSection(new QGroupBox(this)),
      m_transformPanel(new QWidget(this)), m_form(new QFormLayout),
      m_selectionHint(new QLabel(tr("Select a scene object to see its properties."), this)),
      m_details(new QScrollArea(this)),
      m_components(new RecaverComponentsPanel(viewport, editSource, editLibrary, addCollision,
                                              authoring, m_componentSection, std::move(resources))),
      m_worldMesh(new WorldMeshPanel(viewport, this)), m_authoring(std::move(authoring)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* outliner = m_outliner.data();
    auto* outlinerLayout = new QVBoxLayout(outliner);
    outlinerLayout->setContentsMargins(0, 0, 0, 0);
    outlinerLayout->setSpacing(0);

    auto* header = new QWidget(outliner);
    header->setObjectName("SceneOutlinerHeader");
    auto* toolbar = new QHBoxLayout(header);
    toolbar->setContentsMargins(10, 5, 8, 5);
    m_objectCount->setProperty("role", "muted");
    m_objectCount->setAccessibleName(tr("Scene object count"));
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
    m_filter->setPlaceholderText(tr("Filter objects or components…"));
    m_filter->setClearButtonEnabled(true);
    filterRow->addWidget(m_filter);
    outlinerLayout->addLayout(filterRow);

    m_objects->setObjectName("SceneObjectList");
    m_objects->setAccessibleName(tr("Scene objects"));
    m_objects->setHeaderHidden(true);
    m_objects->setUniformRowHeights(true);
    m_objects->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_objects->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_objects, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& point) {
        const auto* item = m_objects->itemAt(point);
        if (item && item->data(0, ObjectIndexRole).isValid())
            emit m_viewport->objectMenuRequested(item->data(0, ObjectIndexRole).toInt(), m_objects->viewport()->mapToGlobal(point));
    });
    connect(m_objects, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item) {
        if (item->data(0, ObjectIndexRole).isValid() && !m_viewport->isSimulating())
            m_viewport->frameScene();
    });
    outlinerLayout->addWidget(m_objects, 1);
    auto* properties = new QWidget(this);
    auto* propertiesLayout = new QVBoxLayout(properties);
    propertiesLayout->setContentsMargins(8, 8, 8, 5);
    m_selectionHint->setProperty("role", "muted");
    m_selectionHint->setWordWrap(true);
    m_selectionHint->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    propertiesLayout->addWidget(m_selectionHint);
    propertiesLayout->addWidget(m_details, 1);
    layout->addWidget(properties);

    auto* propertyFields = new QVBoxLayout(m_transformPanel);
    propertyFields->setContentsMargins(2, 3, 6, 6);
    propertyFields->setSpacing(6);
    m_objectName->setObjectName("InspectorSelection");
    m_objectName->setTextFormat(Qt::PlainText);
    m_objectName->setWordWrap(true);
    propertyFields->addWidget(m_objectName);
    m_objectSummary->setProperty("role", "muted");
    m_objectSummary->setTextFormat(Qt::PlainText);
    m_objectSummary->setWordWrap(true);
    propertyFields->addWidget(m_objectSummary);

    const auto addSection = [this, propertyFields](const QString& title, QWidget* body, bool expanded) {
        auto* header = new QToolButton(m_transformPanel);
        header->setText(title);
        header->setCheckable(true);
        header->setChecked(expanded);
        header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        header->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
        header->setProperty("role", "sectionDisclosure");
        header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        header->setFocusPolicy(Qt::TabFocus);
        propertyFields->addWidget(header);
        propertyFields->addWidget(body);
        body->setVisible(expanded);
        connect(header, &QToolButton::toggled, body, [body, header](bool open) {
            header->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
            body->setVisible(open);
        });
        return header;
    };

    auto* identity = new QGroupBox(this);
    identity->setObjectName("InspectorIdentity");
    auto* identityForm = new QFormLayout(identity);
    identityForm->setContentsMargins(8, 4, 8, 5);
    identityForm->setVerticalSpacing(4);
    m_name->setAccessibleName(tr("Object name"));
    m_name->setPlaceholderText(tr("Unnamed"));
    identityForm->addRow(tr("Name"), m_name);
    auto* templateRow = new QHBoxLayout;
    m_templateName->setTextFormat(Qt::PlainText);
    m_templateName->setWordWrap(true);
    m_templateName->setTextInteractionFlags(Qt::TextSelectableByMouse);
    templateRow->addWidget(m_templateName, 1);
    m_templateSource->setText(tr("Open"));
    m_templateSource->setAccessibleName(tr("Open template source"));
    templateRow->addWidget(m_templateSource);
    identityForm->addRow(tr("Template"), templateRow);
    m_hidden->setToolTip(tr("Hidden objects remain translucent and selectable while editing."));
    identityForm->addRow(QString(), m_hidden);
    m_identityError->setProperty("role", "error");
    m_identityError->setTextFormat(Qt::PlainText);
    m_identityError->setWordWrap(true);
    identityForm->addRow(m_identityError);
    addSection(tr("Identity"), identity, true);
    connect(m_name, &QLineEdit::editingFinished, this, [this] {
        if (!m_name->isModified() || !m_authoring()) return;
        const auto name = m_name->text().trimmed();
        const int row = m_viewport->selectedObjectIndex();
        if (name == m_viewport->objectName(row)) {
            m_name->setModified(false);
            return;
        }
        if (!m_viewport->setObjectIdentity(row, &name, nullptr)) {
            m_identityError->setText(tr("Enter a unique, non-empty object name."));
            m_identityError->show();
        }
    });
    connect(m_hidden, &QCheckBox::toggled, this, [this](bool hidden) {
        if (!m_authoring() || !m_viewport->setObjectIdentity(m_viewport->selectedObjectIndex(), nullptr, &hidden))
            refreshComponents();
    });
    connect(m_templateSource, &QToolButton::clicked, this, [this, editLibrary] {
        if (m_viewport->sceneTemplateSource(m_viewport->selectedObjectIndex()).isEmpty()) {
            if (editLibrary) editLibrary->trigger();
        } else {
            m_components->editTemplate();
        }
    });

    auto* transform = new QGroupBox(this);
    transform->setLayout(m_form);
    addSection(tr("Transform"), transform, false);
    auto* references = new QGroupBox(this);
    auto* assetForm = new QFormLayout(references);
    assetForm->setContentsMargins(8, 4, 8, 5);
    assetForm->setVerticalSpacing(4);
    const auto addReferenceRow = [assetForm](const QString& label, QLabel* value) {
        value->setTextFormat(Qt::PlainText);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        assetForm->addRow(label, value);
    };
    addReferenceRow(tr("Mesh"), m_meshes);
    addReferenceRow(tr("Texture"), m_textures);
    addReferenceRow(tr("Background"), m_backgrounds);
    auto* componentLayout = new QVBoxLayout(m_componentSection);
    componentLayout->setContentsMargins(0, 1, 0, 3);
    componentLayout->addWidget(m_components);
    m_componentHeader = addSection(tr("Component Inspector"), m_componentSection, true);
    addSection(tr("Asset References"), references, false);
    for (auto* section : {identity, transform, references, m_componentSection})
        section->setProperty("inspectorSection", true);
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
        if (i == 6) m_form->addRow(labels[i], field);
        connect(field, &QDoubleSpinBox::valueChanged, this, [this, i](double edited) {
            const int row = m_viewport->selectedObjectIndex();
            QVector3D p, rotation;
            float scale;
            if (!m_viewport->objectTransform(row, &p, &rotation, &scale)) return;
            const float value = static_cast<float>(edited);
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
    const QString axes[] = {tr("X"), tr("Y"), tr("Z")};
    for (size_t group = 0; group < 2; ++group) {
        auto* vector = new QWidget(m_transformPanel);
        auto* fields = new QHBoxLayout(vector);
        fields->setContentsMargins(0, 0, 0, 0);
        fields->setSpacing(4);
        for (size_t axis = 0; axis < 3; ++axis) {
            auto* field = m_fields[group * 3 + axis];
            field->setAccessibleName(labels[group * 3 + axis]);
            field->setPrefix(axes[axis] + QStringLiteral(" "));
            field->setButtonSymbols(QAbstractSpinBox::NoButtons);
            field->setDecimals(3);
            field->setMinimumWidth(0);
            field->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            fields->addWidget(field, 1);
        }
        m_form->insertRow(static_cast<int>(group), group == 0 ? tr("Position") : tr("Rotation"), vector);
    }
    auto* headings = new QHBoxLayout;
    for (const int angle : {0, 90, 180, 270}) {
        auto* button = new QPushButton(tr("%1°").arg(angle), transform);
        headings->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, angle] {
            if (m_fields[4]->isEnabled()) m_fields[4]->setValue(angle);
        });
    }
    m_form->insertRow(2, tr("Yaw"), headings);
    for (size_t i = 0; i < m_modelRotation.size(); ++i) {
        auto* field = new QDoubleSpinBox(this);
        m_modelRotation[i] = field;
        field->setDecimals(4);
        field->setRange(-36000, 36000);
        field->setKeyboardTracking(false);
        field->setSuffix(QStringLiteral("°"));
        m_form->addRow(i == 0 ? tr("Model rotation X") : tr("Model rotation Y"), field);
        connect(field, &QDoubleSpinBox::valueChanged, this, [this, i](double edited) {
            const int row = m_viewport->selectedObjectIndex();
            float x, y;
            if (!m_viewport->modelRotation(row, x, y)) return;
            (i == 0 ? x : y) = qDegreesToRadians(static_cast<float>(edited));
            m_viewport->setModelRotation(row, x, y);
            showTransform(row);
        });
    }
    m_details->setFrameShape(QFrame::NoFrame);
    m_details->setWidgetResizable(true);
    m_details->setWidget(m_transformPanel);
    connect(m_objects, &QTreeWidget::itemSelectionChanged, this, &RecaverInspector::exportSelection);
    connect(viewport, &RecaverViewport::objectSelectionSetChanged, this, &RecaverInspector::syncSelection);
    connect(viewport, &RecaverViewport::objectTransformChanged, this, [this](int row) {
        if (m_viewport->selectedObjectIndex() == row) showTransform(row);
    });
    connect(viewport, &RecaverViewport::stateChanged, this, &RecaverInspector::reload);
    reload();
}

RecaverInspector::~RecaverInspector() {
    delete m_outliner.data();
    delete m_worldMesh.data();
}

QWidget* RecaverInspector::worldMesh() const { return m_worldMesh.data(); }

void RecaverInspector::reload() {
    const QSignalBlocker block(m_objects);
    const int count = m_viewport->objectCount();
    QHash<QString, bool> expansion;
    for (int i = 0; i < m_objects->topLevelItemCount(); ++i) {
        const auto* item = m_objects->topLevelItem(i);
        if (!item->data(0, ObjectIndexRole).isValid()) expansion.insert(item->text(0), item->isExpanded());
    }
    m_objectRows.clear();
    m_objects->clear();
    QHash<QString, QTreeWidgetItem*> groups;
    for (int row = 0; row < count; ++row) {
        QString label = m_viewport->objectName(row);
        if (label.isEmpty()) label = tr("Unnamed object %1").arg(row + 1);
        const auto names = m_viewport->objectGroupNames(row);
        QTreeWidgetItem* item;
        if (names.isEmpty()) {
            item = new QTreeWidgetItem(m_objects, {label});
        } else {
            const auto& name = names.first();
            auto* group = groups.value(name);
            if (!group) {
                group = new QTreeWidgetItem(m_objects, {name});
                group->setFlags(group->flags() & ~Qt::ItemIsSelectable);
                group->setExpanded(expansion.value(name, true));
                groups.insert(name, group);
            }
            item = new QTreeWidgetItem(group, {label});
            item->setToolTip(0, tr("%1\nGroups: %2").arg(label, names.join(", ")));
        }
        item->setData(0, ObjectIndexRole, row);
        item->setData(0, SearchTermsRole, m_viewport->objectComponentSearchText(row) + ' ' + names.join(' '));
        m_objectRows.append(item);
    }
    m_add->setEnabled(m_viewport->hasScene() && !m_viewport->isSimulating());
    filterObjects();
    syncSelection(m_viewport->selectedObjectIndices(), m_viewport->selectedObjectIndex());
}

void RecaverInspector::filterObjects() {
    const QSignalBlocker block(m_objects);
    const QString query = m_filter->text().trimmed();
    int shown = 0;
    for (auto* item : m_objectRows) {
        const bool match = item->text(0).contains(query, Qt::CaseInsensitive) ||
            item->data(0, SearchTermsRole).toString().contains(query, Qt::CaseInsensitive);
        item->setHidden(!match);
        shown += match;
    }
    for (int i = 0; i < m_objects->topLevelItemCount(); ++i) {
        auto* group = m_objects->topLevelItem(i);
        if (group->data(0, ObjectIndexRole).isValid()) continue;
        bool visible = false;
        for (int child = 0; child < group->childCount(); ++child)
            visible |= !group->child(child)->isHidden();
        group->setHidden(!visible);
        if (visible && !query.isEmpty()) group->setExpanded(true);
    }
    m_objectCount->setText(query.isEmpty() ? QString::number(shown)
                                           : tr("%1 / %2").arg(shown).arg(m_objectRows.size()));
}

void RecaverInspector::exportSelection() {
    QList<int> selected;
    for (auto* item : m_objects->selectedItems()) {
        const auto row = item->data(0, ObjectIndexRole);
        if (row.isValid()) selected.append(row.toInt());
    }
    const auto* item = m_objects->currentItem();
    const auto row = item ? item->data(0, ObjectIndexRole) : QVariant();
    const int current = row.isValid() ? row.toInt() : -1;
    m_viewport->selectObjects(selected, selected.contains(current) ? current : selected.value(0, -1));
}

void RecaverInspector::syncSelection(const QList<int>& indices, int primary) {
    const QSignalBlocker block(m_objects);
    m_objects->clearSelection();
    m_objects->setCurrentItem(m_objectRows.value(primary), 0, QItemSelectionModel::NoUpdate);
    for (int row : indices) {
        if (auto* item = m_objectRows.value(row))
            item->setSelected(true);
    }
    showTransform(primary);
    refreshComponents();
    if (m_worldMesh) m_worldMesh->refreshFromSelection();
}

void RecaverInspector::showComponents() {
    m_componentHeader->setChecked(true);
    if (m_transformPanel->isVisible()) m_details->ensureWidgetVisible(m_componentSection, 0, 0);
}

void RecaverInspector::refreshComponents() {
    const int row = m_viewport->selectedObjectIndex();
    const auto object = m_viewport->inspectObject(row);
    m_components->inspect(object);
    const bool newSelection = row != m_inspectedObject;
    m_inspectedObject = row;
    if (!object) return;
    const auto summary = object->roleLabel.isEmpty() ? tr("Scene Object") : object->roleLabel;
    m_objectSummary->setText(tr("%1 #%2 · %3").arg(summary).arg(row + 1).arg(
        object->templateName.isEmpty() ? tr("No template") : object->templateName));
    m_name->setText(object->name);
    const bool editable = m_authoring() && !object->locked && !m_viewport->isSimulating();
    m_name->setReadOnly(!editable);
    m_hidden->setEnabled(editable);
    m_identityError->hide();
    {
        const QSignalBlocker block(m_hidden);
        m_hidden->setChecked(object->hidden);
    }
    m_templateName->setText(object->templateName.isEmpty() ? tr("(no template)") : object->templateName);
    m_templateSource->setVisible(object->templateSourceAvailable);
    const auto list = [this](const QStringList& values) {
        return values.isEmpty() ? tr("(none)") : values.join(QStringLiteral(", "));
    };
    m_meshes->setText(list(object->meshes));
    m_textures->setText(list(object->textures));
    m_backgrounds->setText(list(object->backgrounds));
    m_componentHeader->setText(tr("Component Inspector (%1)").arg(object->components.size()));
    m_componentHeader->setToolTip(object->roleLabel);
    if (newSelection) {
        QTimer::singleShot(0, this, [this, row] {
            if (m_inspectedObject == row)
                m_details->verticalScrollBar()->setValue(0);
        });
    }
    for (auto* field : m_fields) field->setEnabled(editable);
    for (auto* field : m_modelRotation) field->setEnabled(editable);
}

void RecaverInspector::showTransform(int row) {
    QVector3D position, rotation;
    float scale = 1;
    const bool valid = row >= 0 && m_viewport->objectTransform(row, &position, &rotation, &scale);
    m_selectionHint->setVisible(!valid);
    m_details->setVisible(valid);
    m_objectName->setText(valid ? m_viewport->objectName(row) : QString());
    const double values[] = {position.x(), position.y(), position.z(),
                             rotation.x(), rotation.y(), rotation.z(), scale};
    for (size_t i = 0; i < m_fields.size(); ++i) {
        const QSignalBlocker blocker(m_fields[i]);
        m_fields[i]->setValue(values[i]);
        if (valid && i < 6)
            m_fields[i]->setToolTip(tr("%1\n%2%3")
                .arg(m_fields[i]->accessibleName(),
                     QString::number(values[i], 'g', 9),
                     m_fields[i]->suffix()));
    }
    float angles[] = {0, 0};
    const bool model = valid && m_viewport->modelRotation(row, angles[0], angles[1]);
    for (size_t i = 0; i < m_modelRotation.size(); ++i) {
        const QSignalBlocker blocker(m_modelRotation[i]);
        m_modelRotation[i]->setVisible(model);
        m_form->labelForField(m_modelRotation[i])->setVisible(model);
        m_modelRotation[i]->setValue(qRadiansToDegrees(angles[i]));
    }
}

}
