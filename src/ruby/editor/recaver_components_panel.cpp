#include "recaver_components_panel.h"

#include "platform/protobuf_reader.h"
#include "tools/scene_schemas.h"

#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace ruby {
namespace {

constexpr int SourceRole = Qt::UserRole;
constexpr int SchemaRole = Qt::UserRole + 1;
constexpr int CollisionRole = Qt::UserRole + 2;
constexpr int FieldsPerPage = 128;

void attachFields(QTreeWidgetItem* item, const QByteArray& bytes, const QString& schema) {
    item->setData(0, SourceRole, bytes);
    item->setData(0, SchemaRole, schema);
    item->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
}

QString valueText(const proto::Field& field) {
    switch (field.wire_type) {
    case proto::WIRE_VARINT:
        return QString::number(static_cast<qint64>(field.varint_val));
    case proto::WIRE_I32:
        return QString::number(field.float_val, 'g', 8);
    case proto::WIRE_I64:
        return QString::number(field.double_val, 'g', 15);
    case proto::WIRE_LEN: {
        const auto bytes = QByteArray::fromStdString(field.bytes_val);
        if (bytes.size() <= 4096) {
            const auto text = QString::fromUtf8(bytes);
            if (text.toUtf8() == bytes && !text.contains(QChar(u'\0')) &&
                (text.isEmpty() || text.front().isPrint())) {
                return text.simplified();
            }
        }
        return QObject::tr("%1 bytes · %2%3")
            .arg(bytes.size()).arg(QString::fromLatin1(bytes.left(12).toHex(' ')),
                                   bytes.size() > 12 ? QStringLiteral(" …") : QString());
    }
    }
    return {};
}

QString originText(ComponentOrigin origin) {
    switch (origin) {
    case ComponentOrigin::Inherited: return QObject::tr("Inherited");
    case ComponentOrigin::Override: return QObject::tr("Override");
    case ComponentOrigin::Local: return QObject::tr("Local");
    }
    return {};
}

}

RecaverComponentsPanel::RecaverComponentsPanel(QAction* editSource, QAction* addCollision, QWidget* parent)
    : QWidget(parent), m_template(new QLabel(this)), m_hint(new QLabel(this)),
      m_tree(new QTreeWidget(this)), m_editSource(new QToolButton(this)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 6, 2, 2);
    m_template->setTextFormat(Qt::PlainText);
    m_template->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_template->setWordWrap(true);
    m_template->setObjectName("SceneComponentTemplate");
    layout->addWidget(m_template);

    m_hint->setProperty("role", "muted");
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);

    m_tree->setObjectName("SceneComponentTree");
    m_tree->setAccessibleName(tr("Scene object components and extension fields"));
    m_tree->setHeaderLabels({tr("Property"), tr("Value")});
    m_tree->setFocusPolicy(Qt::StrongFocus);
    m_tree->setUniformRowHeights(true);
    m_tree->setAlternatingRowColors(true);
    m_tree->setIndentation(13);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_tree->setColumnWidth(0, 155);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, [this, addCollision](const QPoint& point) {
        auto* item = m_tree->itemAt(point);
        if (!item) return;
        while (item->parent()) item = item->parent();
        const auto status = item->data(0, CollisionRole);
        if (!status.isValid()) return;
        QMenu menu(this);
        if (status.toInt() == 1) {
            menu.addAction(addCollision);
        } else {
            const auto label = status.toInt() == 2 ? tr("Collision enabled") : tr("Add Collision");
            menu.addAction(label)->setEnabled(false);
        }
        menu.exec(m_tree->viewport()->mapToGlobal(point));
    });
    layout->addWidget(m_tree, 1);
    m_editSource->setDefaultAction(editSource);
    m_editSource->setToolButtonStyle(Qt::ToolButtonTextOnly);
    layout->addWidget(m_editSource, 0, Qt::AlignLeft);
    connect(m_tree, &QTreeWidget::itemExpanded, this, &RecaverComponentsPanel::expandFields);
}

void RecaverComponentsPanel::inspect(const std::optional<InspectedSceneObject>& object) {
    m_tree->clear();
    m_tree->setVisible(bool(object));
    m_template->setVisible(bool(object));
    m_editSource->setVisible(bool(object));
    if (!object) {
        m_hint->setText(tr("Select a scene object to inspect its components."));
        m_hint->show();
        return;
    }

    m_template->setText(object->templateName.isEmpty() ? tr("No template linked")
        : object->templateResolved ? tr("Template: %1").arg(object->templateName)
                                   : tr("Missing template: %1").arg(object->templateName));
    m_hint->setVisible(object->components.isEmpty());
    m_hint->setText(tr("This object has no components."));

    auto* properties = new QTreeWidgetItem(m_tree, {tr("Object properties")});
    new QTreeWidgetItem(properties, {tr("Hidden"), object->hidden ? tr("Yes") : tr("No")});
    new QTreeWidgetItem(properties, {tr("In locked group"), object->locked ? tr("Yes") : tr("No")});
    if (!object->bounds.isNull())
        attachFields(new QTreeWidgetItem(properties, {tr("Local bounds")}), object->bounds, "Rectangle");
    if (!object->onLoad.isNull())
        attachFields(new QTreeWidgetItem(properties, {tr("OnLoad program")}), object->onLoad, "Program");

    for (const auto& component : object->components) {
        QString title = component.className.isEmpty() ? tr("Unnamed component") : component.className;
        if (component.id) title += tr(" #%1").arg(*component.id);
        auto* item = new QTreeWidgetItem(m_tree, {title, originText(component.origin)});
        item->setToolTip(0, component.label.isEmpty() ? title : tr("%1 · %2").arg(title, component.label));
        if (component.className == "Model" || component.className == "ModelComponent")
            item->setData(0, CollisionRole, object->modelCollision ? 2 : int(object->canAddModelCollision));
        if (!component.source.isEmpty())
            attachFields(item, component.source, "Component");
        else
            item->setToolTip(1, tr("The template source is unavailable for this runtime component."));
    }
    if (object->components.size() == 1) m_tree->topLevelItem(1)->setExpanded(true);
}

void RecaverComponentsPanel::expandFields(QTreeWidgetItem* item) {
    const auto source = item->data(0, SourceRole);
    if (!source.isValid()) return;
    const auto bytes = source.toByteArray();
    item->setData(0, SourceRole, {});
    item->setChildIndicatorPolicy(QTreeWidgetItem::DontShowIndicatorWhenChildless);
    const auto schema = av::g_schemas.find(item->data(0, SchemaRole).toString().toStdString());

    proto::Reader reader(reinterpret_cast<const uint8_t*>(bytes.constData()), bytes.size());
    try {
        proto::Field field;
        for (int count = 0; count < FieldsPerPage && reader.read_field(field); ++count) {
            const av::SchemaField* description = nullptr;
            if (schema != av::g_schemas.end()) {
                const auto known = schema->second.fields.find((field.field_number << 3) | field.wire_type);
                if (known != schema->second.fields.end()) description = &known->second;
            }
            QString name = description ? QString::fromStdString(description->name)
                                       : tr("Field %1").arg(field.field_number);
            if (schema != av::g_schemas.end() && schema->first == "Component" && field.field_number >= 100)
                name = description ? tr("%1 · #%2").arg(name).arg(field.field_number)
                                   : tr("Unknown extension #%1").arg(field.field_number);
            auto* row = new QTreeWidgetItem(item, {name});
            if (description && description->is_message && field.wire_type == proto::WIRE_LEN) {
                attachFields(row, QByteArray::fromStdString(field.bytes_val),
                             QString::fromStdString(description->class_name));
            } else {
                const auto value = valueText(field);
                row->setText(1, value);
                row->setToolTip(1, value.left(500));
            }
            row->setToolTip(0, name);
        }
        if (reader.has_data()) {
            auto* more = new QTreeWidgetItem(item, {tr("More fields…")});
            attachFields(more, bytes.mid(reader.pos()), item->data(0, SchemaRole).toString());
        }
    } catch (const std::exception&) {
        new QTreeWidgetItem(item, {tr("Unreadable field data")});
    }
}

}
