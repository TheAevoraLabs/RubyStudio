#include "ruby/panels/template_palette_panel.h"

#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QFileInfo>
#include <QStyle>
#include <cmath>

#include "ruby/core/project_context.h"
#include "tools/scene_loader.h"

#include <QMimeData>
#include <QUrl>
#include <QMenu>
#include <QLabel>

namespace {
class PaletteTreeWidget : public QTreeWidget {
public:
    using QTreeWidget::QTreeWidget;
protected:
    QMimeData* mimeData(const QList<QTreeWidgetItem*>& items) const override {
        if (items.isEmpty()) return nullptr;
        QTreeWidgetItem* it = items.first();
        QMimeData* mime = new QMimeData();
        QString kind = it->data(0, Qt::UserRole).toString();
        QString name = it->text(0);
        QString sourcePath = it->data(0, Qt::UserRole + 1).toString();
        if (kind != QStringLiteral("model")) {
            mime->setData(QStringLiteral("application/x-ruby-template"), name.toUtf8());
            mime->setText(name);
        } else {
            mime->setData(QStringLiteral("application/x-ruby-model"), sourcePath.toUtf8());
            mime->setText(sourcePath);
            mime->setUrls({ QUrl::fromLocalFile(sourcePath) });
        }
        return mime;
    }
};
}

namespace ruby::panels {

TemplatePalettePanel::TemplatePalettePanel(QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(7, 7, 7, 7);
    layout->setSpacing(6);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Filter templates…"));
    m_search->setAccessibleName(tr("Filter templates"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &TemplatePalettePanel::filter_list);
    layout->addWidget(m_search);

    m_tree = new PaletteTreeWidget(this);
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({tr("Name"), tr("Source")});
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_tree->setColumnWidth(1, 91);
    m_tree->setRootIsDecorated(false);
    m_tree->setUniformRowHeights(true);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setDragEnabled(true);
    m_tree->setDragDropMode(QAbstractItemView::DragOnly);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& pt) {
        QTreeWidgetItem* it = m_tree->itemAt(pt);
        if (!it) return;
        m_tree->setCurrentItem(it);
        QMenu menu(this);
        auto* add = menu.addAction(tr("Add to Scene"), this, &TemplatePalettePanel::on_add_clicked);
        add->setEnabled(m_editable);
        menu.exec(m_tree->viewport()->mapToGlobal(pt));
    });
    connect(m_tree, &QTreeWidget::itemActivated, this,
            [this](QTreeWidgetItem*, int) { on_add_clicked(); });
    layout->addWidget(m_tree, 1);

    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    m_message->setProperty("role", "muted");
    m_message->setTextFormat(Qt::PlainText);
    m_message->hide();
    layout->addWidget(m_message);
    m_add = new QPushButton(tr("Add to Scene"), this);
    m_add->setEnabled(false);
    connect(m_add, &QPushButton::clicked, this, &TemplatePalettePanel::on_add_clicked);
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this] { set_editable(m_editable); });
    layout->addWidget(m_add);
}

void TemplatePalettePanel::add_entry(const av::TemplateSourceEntry& e) {
    auto* item = new QTreeWidgetItem(m_tree);
    item->setText(0, QString::fromStdString(e.name));
    item->setData(0, Qt::UserRole + 1, QString::fromStdString(e.source_path));
    QString source;
    if (e.kind == av::TemplateSourceEntry::SceneEmbedded) {
        source = tr("Scene");
        if (std::fabs(e.scaling - 1.0f) > 1e-4f)
            source += QStringLiteral("  ×%1").arg(e.scaling, 0, 'g', 3);
        item->setIcon(0, style()->standardIcon(QStyle::SP_DirHomeIcon));
        item->setData(0, Qt::UserRole, "scene_template");
    } else if (e.kind == av::TemplateSourceEntry::Template) {
        if (e.source_path.empty())
            source = tr("Library");
        else
            source = QFileInfo(QString::fromStdString(e.source_path)).fileName();
        if (std::fabs(e.scaling - 1.0f) > 1e-4f)
            source += QStringLiteral("  ×%1").arg(e.scaling, 0, 'g', 3);
        item->setIcon(0, style()->standardIcon(QStyle::SP_FileDialogListView));
        item->setData(0, Qt::UserRole, "template");
    } else {
        source = QFileInfo(QString::fromStdString(e.source_path)).fileName();
        item->setIcon(0, style()->standardIcon(QStyle::SP_FileDialogDetailedView));
        item->setData(0, Qt::UserRole, "model");
    }
    item->setText(1, source);
    item->setToolTip(0, item->text(0));
    item->setToolTip(1, e.source_path.empty() ? source : QString::fromStdString(e.source_path));
}

void TemplatePalettePanel::set_entries(const std::vector<av::TemplateSourceEntry>& entries) {
    m_tree->clear();
    for (const auto& entry : entries) add_entry(entry);
    filter_list(m_search->text());
    set_message(entries.empty() ? tr("No templates in the current scene.") : QString());
}

void TemplatePalettePanel::set_message(const QString& message) {
    m_message->setText(message);
    m_message->setVisible(!message.isEmpty());
}

void TemplatePalettePanel::set_editable(bool enabled) {
    m_editable = enabled;
    const auto* item = m_tree->currentItem();
    m_add->setEnabled(m_editable && item && !item->isHidden());
}

void TemplatePalettePanel::refresh(const av::SceneData& scene, const QStringList& roots) {
    std::vector<std::string> root_list;
    root_list.reserve(static_cast<size_t>(roots.size()));
    for (const QString& r : roots)
        root_list.push_back(r.toStdString());

    set_entries(av::scan_template_sources(root_list, scene));
}

void TemplatePalettePanel::filter_list(const QString& text) {
    const auto query = text.trimmed();
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto* item = m_tree->topLevelItem(i);
        item->setHidden(!item->text(0).contains(query, Qt::CaseInsensitive) &&
                        !item->text(1).contains(query, Qt::CaseInsensitive));
    }
    set_editable(m_editable);
}

bool TemplatePalettePanel::emit_current() {
    const auto* item = m_tree->currentItem();
    if (!m_editable || !item || item->isHidden()) return false;
    const QString name = item->text(0);
    const auto source = item->data(0, Qt::UserRole + 1).toString();
    if (item->data(0, Qt::UserRole).toString() == QStringLiteral("model"))
        emit addModelRequested(source, name);
    else
        emit addTemplateRequested(name, source);
    return true;
}

void TemplatePalettePanel::on_add_clicked() {
    if (!emit_current()) {
        ruby::core::ProjectContext::instance().set_status(
            "Select a template or model in the palette first.");
    }
}

} // namespace ruby::panels