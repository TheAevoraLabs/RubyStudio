#pragma once
// ============================================================================
// completion_model.h — Structured Code Completion Model & Delegate
//   Inspired by KTextEditor::CodeCompletionModel, adapted natively for Qt 6
//   QListView + ScriptIDEWidget.
// ============================================================================

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <vector>
#include "../database/filerift_ls.h"

namespace ruby::editor {

class CompletionModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        LabelRole = Qt::DisplayRole,
        InsertTextRole = Qt::UserRole + 1,
        SuffixRole,
        KindRole,
        SignatureRole,
        AvailabilityRole,
        DocRole,
        ReplaceStartRole,
        ReplaceEndRole,
        PriorityRole
    };

    explicit CompletionModel(QObject* parent = nullptr);

    void set_items(std::vector<ruby::filerift::CompletionItem> items);
    void clear();
    const ruby::filerift::CompletionItem* item_at(int row) const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    static QString kind_badge(ruby::filerift::CompletionKind kind);
    static QColor kind_color(ruby::filerift::CompletionKind kind);

private:
    std::vector<ruby::filerift::CompletionItem> m_items;
};

class CompletionDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit CompletionDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
};

} // namespace ruby::editor
