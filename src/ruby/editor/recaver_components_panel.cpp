#include "recaver_components_panel.h"
#include "script_ide_widget.h"
#include "filerift_document.h"

#include "caver/editor/FileRift.h"
#include "caver/proto/Common.pb.h"
#include "caver/proto/Scene.pb.h"
#include "native_scene_tools.h"
#include "native_scene_clipboard.h"
#include "studio/recaver_viewport.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCompleter>
#include <QClipboard>
#include <QMenu>
#include <QHash>
#include <QPlainTextEdit>
#include <QSet>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace ruby {
namespace {

constexpr int ComponentRole = Qt::UserRole;
constexpr int FieldRole = Qt::UserRole + 1;
constexpr int ChoicesRole = Qt::UserRole + 2;
constexpr int AuthoredRole = Qt::UserRole + 3;
constexpr int ReferenceRole = Qt::UserRole + 4;
constexpr int ReadOnlyReasonRole = Qt::UserRole + 5;
constexpr int HookRole = Qt::UserRole + 6;
constexpr int TextValueRole = Qt::UserRole + 7;

QString originText(ComponentOrigin origin) {
    switch (origin) {
    case ComponentOrigin::Inherited: return QObject::tr("Inherited");
    case ComponentOrigin::Override: return QObject::tr("Override");
    case ComponentOrigin::Local: return QObject::tr("Local");
    }
    return {};
}

QTreeWidgetItem* componentItem(QTreeWidgetItem* item) {
    while (item && item->parent()) item = item->parent();
    return item;
}

void editFileRift(QWidget* parent, const QString& title, const std::string& markdown,
                  const char* type, bool editable,
                  const std::function<bool(const QByteArray&, QString&)>& apply) {
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.resize(700, 520);
    auto* layout = new QVBoxLayout(&dialog);
    auto* editor = new editor::ScriptIDEWidget(&dialog);
    editor->load_buffer(QString::fromStdString(markdown), {}, QString::fromLatin1(type));
    editor->setReadOnly(!editable);
    if (!editable)
        QObject::connect(editor, &editor::ScriptIDEWidget::fileFullyLoaded, &dialog, [editor] {
            editor->setReadOnly(true);
        });
    layout->addWidget(editor, 1);
    auto* diagnostic = new QLabel(&dialog);
    diagnostic->setWordWrap(true);
    diagnostic->setTextFormat(Qt::PlainText);
    layout->addWidget(diagnostic);
    auto* buttons = new QDialogButtonBox(editable ? QDialogButtonBox::Save | QDialogButtonBox::Cancel
                                                 : QDialogButtonBox::Close, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        const auto source = editor->full_text().toStdString();
        if (source == markdown) {
            dialog.accept();
            return;
        }
        std::string result, error;
        if (!Caver::FileRift::ImportSource(source, type, result, &error)) {
            diagnostic->setText(QString::fromStdString(error));
            return;
        }
        QString detail;
        if (!apply(QByteArray::fromStdString(result), detail)) {
            diagnostic->setText(detail);
            return;
        }
        dialog.accept();
    });
    dialog.exec();
}

}

RecaverComponentsPanel::RecaverComponentsPanel(RecaverViewport* viewport, QAction* editSource, QAction* editLibrary,
                                                 QAction* addCollision, std::function<bool()> authoring,
                                                 QWidget* parent, std::shared_ptr<SceneResources> resources)
    : QWidget(parent), m_viewport(viewport), m_addCollision(addCollision), m_editLibrary(editLibrary),
      m_editSceneSource(editSource),
      m_authoring(std::move(authoring)), m_resources(std::move(resources)), m_hint(new QLabel(this)),
      m_filter(new QLineEdit(this)), m_tree(new QTreeWidget(this)), m_add(new QToolButton(this)),
      m_actions(new QToolButton(this)), m_paste(new QToolButton(this)), m_classes(new QComboBox(this)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(3, 3, 3, 3);
    layout->setSpacing(4);
    auto* addRow = new QHBoxLayout;
    m_classes->setAccessibleName(tr("Component type"));
    m_classes->addItems(m_viewport->componentClasses());
    m_classes->setEditable(true);
    m_classes->setInsertPolicy(QComboBox::NoInsert);
    m_classes->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_classes->setMinimumContentsLength(10);
    m_classes->lineEdit()->setPlaceholderText(tr("Choose a component type…"));
    m_classes->completer()->setCaseSensitivity(Qt::CaseInsensitive);
    m_classes->completer()->setFilterMode(Qt::MatchContains);
    m_classes->setCurrentIndex(-1);
    addRow->addWidget(m_classes, 1);
    m_add->setText(tr("+ Add"));
    m_add->setAccessibleName(tr("Add component"));
    addRow->addWidget(m_add);
    m_paste->setText(tr("Paste"));
    m_paste->setAccessibleName(tr("Paste components"));

    layout->addLayout(addRow);
    connect(m_paste, &QToolButton::clicked, this, [this] { pasteComponents(false); });
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        m_paste->setEnabled(canEdit() && hasNativeComponentClipboard());
    });

    auto* tools = new QHBoxLayout;
    m_filter->setPlaceholderText(tr("Filter components…"));
    m_filter->setClearButtonEnabled(true);
    tools->addWidget(m_filter, 1);
    m_actions->setText(tr("More…"));
    tools->addWidget(m_paste);
    tools->addWidget(m_actions);
    layout->addLayout(tools);

    m_hint->setProperty("role", "muted");
    m_hint->setTextFormat(Qt::PlainText);
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);
    m_override = new QToolButton(this);
    m_override->setToolTip(tr("Keep the template link and replace just this component on this object."));
    m_override->hide();
    auto* shortcuts = new QHBoxLayout;
    m_script = new QToolButton(this);
    m_script->setText(tr("Add Lua Script…"));
    connect(m_script, &QToolButton::clicked, this, [this] {
        const auto component = selection();
        m_viewport->openLuaHookEditor(m_viewport->selectedObjectIndex(), this, component ? component->id : std::nullopt);
    });
    m_source = new QToolButton(this);
    m_source->setText(tr("Source…"));
    m_source->setToolTip(tr("Open the selected component in FileRift"));
    m_source->hide();
    connect(m_source, &QToolButton::clicked, this, [this] {
        if (const auto component = selection(); component && !component->source.isEmpty())
            this->editSource(*component);
    });
    shortcuts->addWidget(m_script);
    shortcuts->addWidget(m_source);
    shortcuts->addStretch();
    layout->addLayout(shortcuts);
    layout->addWidget(m_override, 0, Qt::AlignLeft);
    connect(m_override, &QToolButton::clicked, this, [this] {
        if (const auto component = selection())
            writeComponent(*component, component->origin == ComponentOrigin::Inherited
                ? component->source : QByteArray{});
    });
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this] {
        const auto component = selection();
        m_source->setVisible(component && !component->source.isEmpty());
        const bool available = component && !component->source.isEmpty() &&
            component->origin != ComponentOrigin::Local;
        m_override->setVisible(available);
        if (!available) return;
        m_override->setText(component->origin == ComponentOrigin::Inherited
            ? tr("Create Local Override") : tr("Revert to Template"));
        m_override->setEnabled(canEdit() && component->uniqueId && !component->templateDependent);
    });


    m_tree->setObjectName("SceneComponentTree");
    m_tree->setAccessibleName(tr("Scene object components and properties"));
    for (auto* button : {m_add, m_actions, m_paste, m_script, m_source, m_override})
        button->setProperty("role", "compact");
    m_tree->setHeaderLabels({tr("Property"), tr("Value")});
    m_tree->setWordWrap(true);
    m_tree->setIndentation(13);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_tree->header()->setMinimumSectionSize(72);
    m_tree->header()->setStretchLastSection(true);
    m_tree->setColumnWidth(0, 182);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->installEventFilter(this);
    m_tree->viewport()->installEventFilter(this);
    layout->addWidget(m_tree, 1);

    connect(m_filter, &QLineEdit::textChanged, this, &RecaverComponentsPanel::filter);
    connect(m_add, &QToolButton::clicked, this, &RecaverComponentsPanel::addComponent);
    connect(m_actions, &QToolButton::clicked, this, [this] {
        showActions(m_actions->mapToGlobal(QPoint(0, m_actions->height())));
    });
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& point) {
        if (auto* item = m_tree->itemAt(point)) m_tree->setCurrentItem(item);
        showActions(m_tree->viewport()->mapToGlobal(point));
    });
    connect(m_tree, &QTreeWidget::itemExpanded, this, &RecaverComponentsPanel::expandFields);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int) {
        if (item->data(0, HookRole).isValid() && canEdit()) {
            if (const auto component = selection()) {
                std::vector<int> path;
                for (const auto& tag : item->data(0, HookRole).toList()) path.push_back(tag.toInt());
                m_viewport->openLuaHookEditor(m_viewport->selectedObjectIndex(), this, component->id, path);
            }
        } else if (item->parent()) editField(item, false);
    });
}

void RecaverComponentsPanel::inspect(const std::optional<InspectedSceneObject>& object) {
    const bool sameObject = m_object && object && m_object->sceneIndex == object->sceneIndex;
    const auto previous = sameObject ? selection() : std::nullopt;
    m_override->hide();
    m_source->hide();
    QSet<int> expanded;
    for (int i = 0; sameObject && i < m_tree->topLevelItemCount(); ++i) {
        auto* item = m_tree->topLevelItem(i);
        if (!item->isExpanded() || !m_object) continue;
        const auto component = item->data(0, ComponentRole);
        if (component.isValid()) expanded.insert(m_object->components[component.toInt()].id.value_or(0));
    }
    m_object = object;
    m_tree->clear();
    m_tree->setVisible(bool(object));
    m_add->setEnabled(canEdit());
    m_classes->setEnabled(canEdit());
    m_paste->setEnabled(canEdit() && hasNativeComponentClipboard());
    m_actions->setEnabled(bool(object));
    m_filter->setEnabled(bool(object));
    m_script->setEnabled(canEdit());
    if (!object) {
        report(tr("Select a scene object to inspect its components."));
        return;
    }
    m_hint->hide();
    if (object->locked)
        report(tr("Components on this object are read-only because its group is locked."));
    else if (object->components.isEmpty())
        report(tr("Add a component to give this object behavior or a visual."));
    else if (object->templateResolved && !object->templateSourceAvailable)
        report(tr("The template source is unavailable. Generated components are shown for inspection."));

    QTreeWidgetItem* roleItem = nullptr;
    for (int i = 0; i < object->components.size(); ++i) {
        const auto& component = object->components[i];
        QString title = component.className.isEmpty() ? tr("Unnamed component")
            : QString::fromStdString(Caver::FileRift::ComponentDisplayName(component.className.toStdString()));
        if (component.id) title += tr(" #%1").arg(*component.id);
        if (component.origin != ComponentOrigin::Local) title += tr(" · %1").arg(originText(component.origin));
        auto* item = new QTreeWidgetItem(m_tree, {title});
        item->setFirstColumnSpanned(true);
        item->setData(0, ComponentRole, i);
        item->setToolTip(0, component.label.isEmpty() ? title : component.label);
        if (component.source.isEmpty())
            item->setToolTip(0, tr("%1\nGenerated component without a serialized definition").arg(title));
        else
            item->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
        if (component.templateDependent)
            item->setToolTip(0, tr("%1\nEdit the template or unlink this object to change its inherited component group.").arg(title));
        if (i == object->roleComponent) roleItem = item;
        if (expanded.contains(component.id.value_or(0)) || i == object->roleComponent ||
            object->components.size() == 1)
            item->setExpanded(true);
        if (previous && previous->id == component.id && previous->className == component.className)
            m_tree->setCurrentItem(item);
    }
    auto* properties = new QTreeWidgetItem(m_tree, {tr("Object Metadata")});
    Caver::Proto::Rectangle bounds;
    if (!object->bounds.isEmpty() && bounds.ParseFromArray(object->bounds.constData(), object->bounds.size())) {
        new QTreeWidgetItem(properties, {tr("Local bounds"), tr("%1, %2 · %3 × %4")
            .arg(bounds.x()).arg(bounds.y()).arg(bounds.width()).arg(bounds.height())});
    }
    Caver::Proto::Program program;
    if (!object->onLoad.isEmpty() && program.ParseFromArray(object->onLoad.constData(), object->onLoad.size())) {
        const auto source = QString::fromStdString(program.string());
        auto* row = new QTreeWidgetItem(properties, {tr("OnLoad program"),
            source.isEmpty() ? tr("%1 compiled bytes").arg(program.bytes().size()) : source.simplified().left(100)});
        row->setToolTip(1, source);
    }
    if (!properties->childCount()) delete properties;
    if (!m_tree->currentItem() && m_tree->topLevelItemCount())
        m_tree->setCurrentItem(roleItem ? roleItem : m_tree->topLevelItem(0));
    if (roleItem && !previous) m_tree->scrollToItem(roleItem, QAbstractItemView::PositionAtTop);
    filter();
}

bool RecaverComponentsPanel::canEdit() const {
    return m_object && !m_object->locked && m_authoring && m_authoring();
}

std::optional<InspectedComponent> RecaverComponentsPanel::selection() const {
    auto* row = componentItem(m_tree->currentItem());
    if (!row || !m_object) return std::nullopt;
    const auto index = row->data(0, ComponentRole);
    return index.isValid() ? std::optional<InspectedComponent>(m_object->components[index.toInt()]) : std::nullopt;
}

void RecaverComponentsPanel::filter() {
    if (!m_object) return;
    const auto text = m_filter->text().trimmed();
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto* item = m_tree->topLevelItem(i);
        const auto index = item->data(0, ComponentRole);
        auto terms = item->text(0);
        if (index.isValid())
            terms += " " + item->text(1) + " " + m_object->components[index.toInt()].label;
        item->setHidden(!terms.contains(text, Qt::CaseInsensitive));
    }
}

void RecaverComponentsPanel::addComponent() {
    if (!canEdit()) return;
    const int object = m_viewport->selectedObjectIndex();
    const auto typed = m_classes->currentText().trimmed();
    const int match = m_classes->findText(typed, Qt::MatchFixedString);
    if (match < 0) {
        report(tr("Choose a registered component type."));
        return;
    }
    const auto name = m_classes->itemText(match);
    const auto bytes = QByteArray::fromStdString(Caver::FileRift::NewComponent(name.toStdString()));
    QString error;
    if (!m_viewport->appendComponents({object}, {bytes}, error)) report(error);
}

void RecaverComponentsPanel::expandFields(QTreeWidgetItem* item) {
    if (!m_object || item->parent() || item->childCount()) return;
    const auto index = item->data(0, ComponentRole);
    if (!index.isValid()) return;
    const auto& component = m_object->components[index.toInt()];
    QHash<QString, QTreeWidgetItem*> groups;
    const auto groupFor = [&](const QString& name) {
        const auto existing = groups.constFind(name);
        if (existing != groups.cend()) return existing.value();
        auto* group = new QTreeWidgetItem(item, {name});
        group->setFirstColumnSpanned(true);
        group->setForeground(0, palette().brush(QPalette::PlaceholderText));
        group->setExpanded(name != tr("Component metadata"));
        groups.insert(name, group);
        return group;
    };
    const auto bytes = component.source.toStdString();
    for (const auto& hook : Caver::FileRift::LuaHooks(bytes, "component")) {
        auto* row = new QTreeWidgetItem(groupFor(tr("Lua Hooks")), {QString::fromStdString(hook.label),
            hook.bytecodeOnly ? tr("Compiled only") : hook.source.empty() ? tr("Add script…") : tr("Edit script…")});
        QVariantList path;
        for (const int tag : hook.path) path.append(tag);
        row->setData(0, HookRole, path);
        row->setToolTip(1, tr("Double-click to open the Lua hook editor."));
    }
    for (const auto& field : Caver::FileRift::ComponentFields(bytes)) {
        const auto name = QString::fromStdString(field.name);
        const auto value = QString::fromStdString(field.value);
        const auto section = QString::fromStdString(field.section);
        auto* row = new QTreeWidgetItem(groupFor(section), {QString::fromStdString(field.label), value});
        row->setToolTip(0, name);
        row->setToolTip(1, field.authored ? value : tr("Schema default · %1").arg(value));
        QVariantList path;
        for (const int tag : field.path) path.append(tag);
        QStringList choices;
        for (const auto& choice : field.choices) choices.append(QString::fromStdString(choice));
        row->setData(0, FieldRole, path);
        row->setData(0, ChoicesRole, choices);
        row->setData(0, AuthoredRole, field.authored);
        row->setData(0, ReferenceRole, field.componentReference);
        row->setData(0, TextValueRole, field.plainText);
        if (!field.path.empty() && field.path.front() == Caver::Proto::ShapeComponent::kExtensionFieldNumber &&
            !m_object->shapeReadOnlyReason.isEmpty()) {
            row->setData(0, ReadOnlyReasonRole, m_object->shapeReadOnlyReason);
            row->setToolTip(1, m_object->shapeReadOnlyReason);
        }
        if (!field.authored) row->setForeground(1, palette().brush(QPalette::PlaceholderText));
    }
    if (auto* metadata = groups.value(tr("Component metadata"))) {
        item->takeChild(item->indexOfChild(metadata));
        item->addChild(metadata);
        metadata->setExpanded(false);
    }
    item->setChildIndicatorPolicy(QTreeWidgetItem::DontShowIndicatorWhenChildless);
}

void RecaverComponentsPanel::editField(QTreeWidgetItem* item, bool reset) {
    const auto component = selection();
    if (!component || !canEdit() || !item || !item->data(0, FieldRole).isValid()) return;
    if (const auto reason = item->data(0, ReadOnlyReasonRole); reason.isValid()) {
        report(reason.toString());
        return;
    }
    if (component->origin == ComponentOrigin::Inherited && !component->uniqueId) {
        report(tr("This inherited component has an ambiguous ID."));
        return;
    }
    if (component->templateDependent) {
        report(tr("Edit the template or unlink this object to change its inherited component group."));
        return;
    }
    std::vector<int> path;
    for (const auto& tag : item->data(0, FieldRole).toList()) path.push_back(tag.toInt());
    auto choices = item->data(0, ChoicesRole).toStringList();
    const auto title = item->toolTip(0);
    auto value = item->text(1);
    const bool reference = item->data(0, ReferenceRole).toBool();
    const int object = m_viewport->selectedObjectIndex();
    if (!reset) {
        bool accepted = false;
        if (reference) {
            choices = {tr("0 · Unassigned")};
            for (const auto& other : m_object->components) {
                if (other.uniqueId)
                    choices.append(tr("%1 · %2").arg(*other.id).arg(other.className));
            }
            const auto old = std::find_if(choices.cbegin(), choices.cend(), [&](const auto& option) {
                return option.section(' ', 0, 0) == value;
            });
            const auto chosen = QInputDialog::getItem(this, tr("Component Reference"), title, choices,
                old == choices.cend() ? 0 : static_cast<int>(old - choices.cbegin()), false, &accepted);
            value = chosen.section(' ', 0, 0);
        } else if (!choices.isEmpty()) {
            value = QInputDialog::getItem(this, tr("Edit Property"), title, choices,
                qMax(0, choices.indexOf(value)), false, &accepted);
        } else {
            value = QInputDialog::getText(this, tr("Edit Property"), title, QLineEdit::Normal,
                                          value, &accepted);
        }
        if (!accepted || object != m_viewport->selectedObjectIndex()) return;
    }
    const auto input = value.toStdString();
    std::string bytes, error;
    if (!Caver::FileRift::SetComponentField(component->source.toStdString(), path,
                                          reset ? nullptr : &input, bytes, &error,
                                          item->data(0, TextValueRole).toBool())) {
        report(QString::fromStdString(error));
        return;
    }
    writeComponent(*component, QByteArray::fromStdString(bytes));
}

void RecaverComponentsPanel::editSource(const InspectedComponent& component) {
    const int object = m_viewport->selectedObjectIndex();
    std::string markdown, error;
    if (!Caver::FileRift::ExportSource(component.source.toStdString(), "component", markdown, &error)) {
        report(QString::fromStdString(error));
        return;
    }
    const bool editable = canEdit() && !component.templateDependent &&
        (component.origin != ComponentOrigin::Inherited || component.uniqueId);
    editFileRift(this, tr("Component Source · %1").arg(component.className), markdown, "component",
                 editable, [this, object, &component](const QByteArray& replacement, QString& detail) {
        if (!canEdit() || object != m_viewport->selectedObjectIndex()) {
            detail = tr("The active object changed. Reopen this editor to continue.");
            return false;
        }
        return m_viewport->editComponent(object, component, replacement, detail);
    });
}

void RecaverComponentsPanel::writeComponent(const InspectedComponent& component, const QByteArray& replacement) {
    if (!canEdit()) return;
    QString error;
    if (!m_viewport->editComponent(m_viewport->selectedObjectIndex(), component, replacement, error))
        report(error);
}

void RecaverComponentsPanel::copySelection() {
    const auto component = selection();
    if (!component || component->source.isEmpty()) return;
    QList<QByteArray> packets;
    QSet<int> seen;
    QList<InspectedComponent> pending{*component};
    while (!pending.isEmpty()) {
        const auto current = pending.takeFirst();
        if (current.id && *current.id > 0) {
            if (seen.contains(*current.id)) continue;
            if (!current.uniqueId) {
                report(tr("Component #%1 has an ambiguous ID.").arg(*current.id));
                return;
            }
            seen.insert(*current.id);
        }
        packets.append(current.source);
        for (const int id : Caver::FileRift::ComponentReferences(current.source.toStdString())) {
            if (seen.contains(id)) continue;
            const auto dependency = std::find_if(m_object->components.cbegin(), m_object->components.cend(),
                [id](const auto& candidate) { return candidate.id == id && !candidate.source.isEmpty(); });
            if (dependency == m_object->components.cend()) {
                report(tr("Component dependency #%1 has no authored source.").arg(id));
                return;
            }
            pending.append(*dependency);
        }
    }
    copyNativeComponents(native_scene::packComponents(packets), m_resources);
    report(tr("Copied %n component(s) with dependencies.", nullptr, static_cast<int>(packets.size())));
}

void RecaverComponentsPanel::pasteComponents(bool batch) {
    if (!canEdit() || !hasNativeComponentClipboard()) return;
    const auto targets = batch ? m_viewport->selectedObjectIndices()
                               : QList<int>{m_viewport->selectedObjectIndex()};
    QString error;
    if (!pasteNativeComponents(*m_viewport, targets, m_resources, error))
        report(error.isEmpty() ? tr("Could not paste these components.") : error);
}

void RecaverComponentsPanel::changeTemplate(bool unlink) {
    if (!canEdit()) return;
    QString error;
    if (!m_viewport->changeTemplateLink(m_viewport->selectedObjectIndex(), unlink, error))
        report(error);
}

void RecaverComponentsPanel::createTemplate() {
    if (!canEdit()) return;
    const int row = m_viewport->selectedObjectIndex();
    bool accepted = false;
    const auto name = QInputDialog::getText(this, tr("Create Scene Template"), tr("Template name"),
        QLineEdit::Normal, m_viewport->objectName(row), &accepted).trimmed();
    if (!accepted || !canEdit() || row != m_viewport->selectedObjectIndex()) return;
    QString error;
    if (!m_viewport->createSceneTemplate(row, name, error)) report(error);
}

void RecaverComponentsPanel::editTemplate() {
    const int row = m_viewport->selectedObjectIndex();
    const auto source = m_viewport->sceneTemplateSource(row);
    std::string markdown, error;
    if (source.isEmpty() || !Caver::FileRift::ExportSource(source.toStdString(), "template", markdown, &error)) {
        report(error.empty() ? tr("This template has no source in the scene.") : QString::fromStdString(error));
        return;
    }
    editFileRift(this, tr("Scene Template Source · %1").arg(m_object->templateName),
                 markdown, "template", canEdit(),
                 [this, row, source](const QByteArray& replacement, QString& detail) {
        if (!canEdit() || row != m_viewport->selectedObjectIndex()) {
            detail = tr("The active object changed. Reopen this editor to continue.");
            return false;
        }
        return m_viewport->editSceneTemplate(row, source, replacement, detail);
    });
}

void RecaverComponentsPanel::showActions(const QPoint& point) {
    if (!m_object) return;
    QMenu menu(this);
    const auto component = selection();
    const bool editable = canEdit();
    const bool canPaste = editable && hasNativeComponentClipboard();
    auto* field = m_tree->currentItem();
    if (component && field && field->data(0, FieldRole).isValid()) {
        menu.addAction(tr("Edit Property"), this, [this, field] { editField(field, false); })->setEnabled(editable);
        menu.addAction(tr("Use Schema Default"), this, [this, field] { editField(field, true); })
            ->setEnabled(editable && field->data(0, AuthoredRole).toBool());
        menu.addSeparator();
    }
    if (component && !component->source.isEmpty()) {
        menu.addAction(tr("Component Source…"), this, [this, component] { editSource(*component); });
        menu.addAction(tr("Copy Component with Dependencies"), this, &RecaverComponentsPanel::copySelection);
        if (component->origin == ComponentOrigin::Inherited) {
            menu.addAction(tr("Create Local Override"), this, [this, component] {
                writeComponent(*component, component->source);
            })->setEnabled(editable && component->uniqueId && !component->templateDependent);
        } else {
            const auto label = component->origin == ComponentOrigin::Override
                ? tr("Revert to Template") : tr("Remove Component");
            menu.addAction(label, this, [this, component] { writeComponent(*component, {}); })->setEnabled(editable);
        }
        if ((component->className == "Model" || component->className == "ModelComponent") &&
            m_addCollision && m_object->canAddModelCollision && editable)
            menu.addAction(m_addCollision);
        menu.addSeparator();
    }
    menu.addAction(tr("Paste Components"), this, [this] { pasteComponents(false); })->setEnabled(canPaste);
    if (m_viewport->selectedObjectIndices().size() > 1)
        menu.addAction(tr("Paste to Selected Objects"), this, [this] { pasteComponents(true); })->setEnabled(canPaste);
    menu.addSeparator();
    if (m_object->templateName.isEmpty())
        menu.addAction(tr("Create Scene Template…"), this, &RecaverComponentsPanel::createTemplate)
            ->setEnabled(editable);
    if (m_object->templateSourceAvailable) {
        if (m_object->sceneTemplate)
            menu.addAction(tr("Scene Template Source…"), this, &RecaverComponentsPanel::editTemplate);
        else if (m_editLibrary && !m_object->templateSourcePath.isEmpty())
            menu.addAction(m_editLibrary);
        menu.addAction(tr("Make Unique Scene Template"), this, [this] { changeTemplate(false); })
            ->setEnabled(editable);
        auto* unlink = menu.addAction(tr("Unlink and Keep Components"), this, [this] { changeTemplate(true); });
        unlink->setEnabled(editable && !m_object->templateCollision);
        if (m_object->templateCollision)
            unlink->setToolTip(tr("Use a unique scene template to preserve static model collision."));
    }
    if (m_editSceneSource) menu.addAction(m_editSceneSource);
    menu.exec(point);
}

bool RecaverComponentsPanel::eventFilter(QObject* object, QEvent* event) {
    if (object == m_tree->viewport() && event->type() == QEvent::Resize)
        m_tree->setColumnWidth(0, m_tree->viewport()->width() * 3 / 5);
    if ((object == m_tree || object == m_tree->viewport()) &&
        (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
        auto* key = static_cast<QKeyEvent*>(event);
        const bool copy = key->matches(QKeySequence::Copy) && selection().has_value();
        const bool paste = key->matches(QKeySequence::Paste) && hasNativeComponentClipboard();
        const bool remove = key->matches(QKeySequence::Delete) && selection().has_value();
        auto* field = m_tree->currentItem();
        const bool edit = (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter ||
                           key->key() == Qt::Key_F2) && field && field->data(0, FieldRole).isValid();
        if (copy || paste || remove || edit) {
            event->accept();
            if (event->type() == QEvent::KeyPress) {
                if (copy) copySelection();
                else if (paste) pasteComponents(false);
                else if (edit) editField(field, false);
                else if (const auto component = selection(); component->origin != ComponentOrigin::Inherited)
                    writeComponent(*component, {});
            }
            return true;
        }
    }
    return QWidget::eventFilter(object, event);
}

void RecaverComponentsPanel::report(const QString& text) {
    m_hint->setText(text);
    m_hint->setVisible(!text.isEmpty());
}

}
