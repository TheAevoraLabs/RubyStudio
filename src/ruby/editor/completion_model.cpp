#include "completion_model.h"
#include <QPainter>
#include <QApplication>

namespace ruby::editor {

CompletionModel::CompletionModel(QObject* parent) : QAbstractListModel(parent) {}

void CompletionModel::set_items(std::vector<ruby::filerift::CompletionItem> items) {
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
}

void CompletionModel::clear() {
    if (m_items.empty()) return;
    beginResetModel();
    m_items.clear();
    endResetModel();
}

const ruby::filerift::CompletionItem* CompletionModel::item_at(int row) const {
    if (row < 0 || row >= static_cast<int>(m_items.size())) return nullptr;
    return &m_items[static_cast<size_t>(row)];
}

int CompletionModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return static_cast<int>(m_items.size());
}

QVariant CompletionModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(m_items.size()))
        return {};
    const auto& it = m_items[static_cast<size_t>(index.row())];
    switch (role) {
    case LabelRole: return QString::fromStdString(it.label);
    case InsertTextRole: return QString::fromStdString(it.insert_text);
    case SuffixRole: return QString::fromStdString(it.snippet_suffix);
    case KindRole: return static_cast<int>(it.kind);
    case SignatureRole: return QString::fromStdString(it.detail);
    case AvailabilityRole: return QString::fromStdString(it.availability);
    case DocRole: return QString::fromStdString(it.documentation);
    case ReplaceStartRole: return it.replace_start_col;
    case ReplaceEndRole: return it.replace_end_col;
    case PriorityRole: return it.priority;
    default: return {};
    }
}

QString CompletionModel::kind_badge(ruby::filerift::CompletionKind kind) {
    using K = ruby::filerift::CompletionKind;
    switch (kind) {
    case K::Component: return QStringLiteral("CMP");
    case K::Field: return QStringLiteral("FLD");
    case K::EnumValue: return QStringLiteral("ENM");
    case K::LuaHook: return QStringLiteral("EVT");
    case K::LuaFunction: return QStringLiteral("FN");
    case K::LuaMethod: return QStringLiteral("MTD");
    case K::LuaModule: return QStringLiteral("MOD");
    case K::Variable: return QStringLiteral("VAR");
    case K::Keyword: return QStringLiteral("KW");
    case K::Template: return QStringLiteral("TPL");
    case K::CppPlugin: return QStringLiteral("C++");
    }
    return QStringLiteral("SYM");
}

QColor CompletionModel::kind_color(ruby::filerift::CompletionKind kind) {
    using K = ruby::filerift::CompletionKind;
    switch (kind) {
    case K::Component: return QColor("#e5c07b");
    case K::Field: return QColor("#61afef");
    case K::EnumValue: return QColor("#c678dd");
    case K::LuaHook: return QColor("#e06c75");
    case K::LuaFunction: return QColor("#61afef");
    case K::LuaMethod: return QColor("#56b6c2");
    case K::LuaModule: return QColor("#98c379");
    case K::Variable: return QColor("#d19a66");
    case K::Keyword: return QColor("#c678dd");
    case K::Template: return QColor("#98c379");
    case K::CppPlugin: return QColor("#56b6c2");
    }
    return QColor("#abb2bf");
}

CompletionDelegate::CompletionDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void CompletionDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                               const QModelIndex& index) const {
    painter->save();

    const bool selected = option.state & QStyle::State_Selected;
    const QColor bg = selected ? QColor("#2c3440") : QColor("#1c2026");
    painter->fillRect(option.rect, bg);

    const auto kind = static_cast<ruby::filerift::CompletionKind>(
        index.data(CompletionModel::KindRole).toInt());
    const QString badge = CompletionModel::kind_badge(kind);
    const QColor badgeColor = CompletionModel::kind_color(kind);

    QRect r = option.rect.adjusted(6, 2, -6, -2);

    // Kind pill
    QRect pillRect(r.left(), r.top() + (r.height() - 16) / 2, 32, 16);
    painter->setPen(Qt::NoPen);
    QColor pillBg = badgeColor;
    pillBg.setAlpha(45);
    painter->setBrush(pillBg);
    painter->drawRoundedRect(pillRect, 3, 3);

    QFont badgeFont = option.font;
    badgeFont.setPointSize(std::max(7, option.font.pointSize() - 2));
    badgeFont.setBold(true);
    painter->setFont(badgeFont);
    painter->setPen(badgeColor);
    painter->drawText(pillRect, Qt::AlignCenter, badge);

    // Label
    const QString label = index.data(CompletionModel::LabelRole).toString();
    QFont labelFont = option.font;
    labelFont.setBold(selected);
    painter->setFont(labelFont);
    painter->setPen(selected ? QColor("#ffffff") : QColor("#dcdfe4"));

    const int labelLeft = pillRect.right() + 8;
    const QString avail = index.data(CompletionModel::AvailabilityRole).toString();
    const QString sig = index.data(CompletionModel::SignatureRole).toString();

    QFontMetrics fm(labelFont);
    const int labelW = std::min(fm.horizontalAdvance(label) + 10, r.width() / 2);
    QRect labelRect(labelLeft, r.top(), labelW, r.height());
    painter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft,
                      fm.elidedText(label, Qt::ElideRight, labelW));

    // Availability tag on far right
    int rightEdge = r.right();
    if (!avail.isEmpty()) {
        QFont avFont = badgeFont;
        painter->setFont(avFont);
        QFontMetrics afm(avFont);
        const int avW = afm.horizontalAdvance(avail) + 8;
        QRect avRect(rightEdge - avW, r.top() + (r.height() - 15) / 2, avW, 15);
        painter->setPen(QColor("#7f848e"));
        painter->drawText(avRect, Qt::AlignCenter, avail);
        rightEdge = avRect.left() - 6;
    }

    // Signature / detail in middle-right
    if (!sig.isEmpty() && rightEdge > labelRect.right() + 12) {
        QFont sigFont = option.font;
        sigFont.setPointSize(std::max(8, option.font.pointSize() - 1));
        painter->setFont(sigFont);
        painter->setPen(QColor("#7f848e"));
        QFontMetrics sfm(sigFont);
        QRect sigRect(labelRect.right() + 6, r.top(), rightEdge - labelRect.right() - 6, r.height());
        painter->drawText(sigRect, Qt::AlignVCenter | Qt::AlignRight,
                          sfm.elidedText(sig, Qt::ElideRight, sigRect.width()));
    }

    painter->restore();
}

QSize CompletionDelegate::sizeHint(const QStyleOptionViewItem& option,
                                   const QModelIndex& /*index*/) const {
    QFontMetrics fm(option.font);
    return QSize(420, std::max(22, fm.height() + 6));
}

} // namespace ruby::editor
