// ============================================================================
// search_everywhere_dialog.cpp — Android Studio / IntelliJ "Find File" (Ctrl+Shift+N)
// ============================================================================

#include "search_everywhere_dialog.h"
#include "studio_theme.h"
#include <QDirIterator>
#include <QKeyEvent>
#include <QScrollBar>
#include <QTimer>

SearchEverywhereDialog::SearchEverywhereDialog(QWidget* parent)
    : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint)
{
    setFixedSize(560, 360);
    setStyleSheet(
        "QDialog { "
        "  background-color: #0D1117; "
        "  border: 1px solid #E94560; "
        "  border-radius: 8px; "
        "}"
    );

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    // Search input
    m_search_input = new QLineEdit(this);
    m_search_input->setPlaceholderText("Search file by name, or type @ to find & jump to scene objects… (Ctrl+Shift+N)");
    m_search_input->setFixedHeight(36);
    m_search_input->setStyleSheet(
        "QLineEdit { "
        "  background-color: #141A26; "
        "  color: #F0F6FC; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 6px; "
        "  padding: 6px 12px; "
        "  font-size: 13px; "
        "  selection-background-color: #E94560; "
        "}"
        "QLineEdit:focus { border: 1px solid #00D2FF; }"
    );
    connect(m_search_input, &QLineEdit::textChanged, this, &SearchEverywhereDialog::on_search_text_changed);
    layout->addWidget(m_search_input);

    // Results list
    m_results_list = new QListWidget(this);
    m_results_list->setStyleSheet(
        "QListWidget { "
        "  background-color: #0C1018; "
        "  color: #F0F6FC; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 6px; "
        "  outline: none; "
        "  padding: 4px; "
        "}"
        "QListWidget::item { "
        "  padding: 6px 10px; "
        "  border-radius: 4px; "
        "  font-size: 12px; "
        "}"
        "QListWidget::item:hover { background-color: #161D2A; }"
        "QListWidget::item:selected { background-color: #1E283A; color: #FFFFFF; border-left: 2px solid #E94560; }"
    );
    connect(m_results_list, &QListWidget::itemActivated, this, &SearchEverywhereDialog::on_item_activated);
    layout->addWidget(m_results_list, 1);
}

void SearchEverywhereDialog::set_scene_objects(const std::vector<SceneObjectEntry>& objects) {
    m_scene_objects = objects;
}

void SearchEverywhereDialog::open_for_scene_objects(int preselected_index) {
    m_search_input->blockSignals(true);
    m_search_input->setText("@");
    m_search_input->blockSignals(false);
    update_results("@");

    if (preselected_index >= 0) {
        for (int i = 0; i < m_results_list->count(); ++i) {
            auto* item = m_results_list->item(i);
            if (item && item->data(Qt::UserRole + 2).toBool() &&
                item->data(Qt::UserRole + 1).toInt() == preselected_index) {
                m_results_list->setCurrentRow(i);
                break;
            }
        }
    }

    m_search_input->setFocus();
    m_search_input->deselect();
    m_search_input->setCursorPosition(m_search_input->text().length());
    QTimer::singleShot(0, m_search_input, [this]() {
        if (m_search_input) {
            m_search_input->deselect();
            m_search_input->setCursorPosition(m_search_input->text().length());
        }
    });
    exec();
}

void SearchEverywhereDialog::refresh_files(const QString& root_dir, const QString& vanilla_dir) {
    m_all_files.clear();
    QSet<QString> seen_names;

    // 1. Project files (first priority)
    if (!root_dir.isEmpty() && QDir(root_dir).exists()) {
        QDir root(root_dir);
        QDirIterator it(root_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            QString fp = it.filePath();
            if (fp.contains("/.git/") || fp.contains("/.studio/") || fp.contains("/temp_")) {
                continue;
            }
            FileEntry entry;
            entry.full_path = fp;
            entry.relative_path = root.relativeFilePath(fp);
            entry.file_name = it.fileName();
            entry.is_vanilla = false;
            m_all_files.append(entry);
            seen_names.insert(it.fileName());
        }
    }

    // 2. Shared vanilla game resources (read-only fallback)
    if (!vanilla_dir.isEmpty() && QDir(vanilla_dir).exists()) {
        QDir root(vanilla_dir);
        QDirIterator it(vanilla_dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            QString fn = it.fileName();
            if (fn.startsWith('.')) continue;

            // If project already has an overridden version of this file, prioritize project
            if (seen_names.contains(fn)) continue;

            FileEntry entry;
            entry.full_path = it.filePath();
            entry.relative_path = QStringLiteral("resources/") + root.relativeFilePath(it.filePath());
            entry.file_name = fn;
            entry.is_vanilla = true;
            m_all_files.append(entry);
        }
    }

    m_search_input->clear();
    update_results(QString());
    m_search_input->setFocus();
}

QIcon SearchEverywhereDialog::icon_for_file(const QString& file_name) const {
    QString ext = QFileInfo(file_name).suffix().toLower();
    if (ext == "scene")
        return StudioTheme::fa_icon("\xef\x86\xb2", QColor(0x3D, 0xB8, 0x4F), 14); // 3D cube
    if (ext == "scmap")
        return StudioTheme::fa_icon("\xef\x89\xb9", QColor(0x00, 0xD2, 0xFF), 14); // map
    if (ext == "lua")
        return StudioTheme::fa_icon("\xef\x87\x9c", QColor(0x00, 0xD2, 0xFF), 14); // code
    if (ext == "toml" || ext == "properties")
        return StudioTheme::fa_icon("\xef\x85\x9c", QColor(0xE9, 0x45, 0x60), 14); // file
    if (ext == "scl" || ext == "filerift")
        return StudioTheme::fa_icon("\xef\x87\x9c", QColor(0xF1, 0xC4, 0x0F), 14); // scl
    if (ext == "pvr" || ext == "png" || ext == "jpg")
        return StudioTheme::fa_icon("\xef\x80\xbe", QColor(0x34, 0xD3, 0x99), 14); // image
    if (ext == "wav" || ext == "mp3")
        return StudioTheme::fa_icon("\xef\x80\x81", QColor(0xA7, 0x8B, 0xFA), 14); // audio
    return StudioTheme::fa_icon("\xef\x85\x9b", QColor(0x8B, 0x94, 0x9E), 14);
}

QIcon SearchEverywhereDialog::icon_for_object(const SceneObjectEntry& entry) const {
    if (entry.role == "Portal")
        return StudioTheme::fa_icon("\xef\x81\x8e", QColor(0x44, 0x8C, 0xFF), 14); // blue circle/portal
    if (entry.role == "Spawn")
        return StudioTheme::fa_icon("\xef\x80\x87", QColor(0x44, 0xFF, 0x88), 14); // green flag
    if (entry.role == "Collision")
        return StudioTheme::fa_icon("\xef\x84\xb2", QColor(0x44, 0xFF, 0x88), 14); // green shield / collision
    if (entry.role == "Light")
        return StudioTheme::fa_icon("\xef\x83\xab", QColor(0xFF, 0xDD, 0x44), 14); // yellow lightbulb
    if (entry.role == "Ground")
        return StudioTheme::fa_icon("\xef\x83\xb8", QColor(0x3D, 0xB8, 0x4F), 14); // green landscape
    return StudioTheme::fa_icon("\xef\x86\xb2", QColor(0x00, 0xD2, 0xFF), 14);     // blue 3D cube
}

void SearchEverywhereDialog::update_results(const QString& filter) {
    m_results_list->clear();
    QString query = filter.trimmed().toLower();

    // ── Mode 1: Scene Objects (@...) ──
    if (query.startsWith('@')) {
        QString obj_filter = query.mid(1).trimmed();
        int matched = 0;
        for (const auto& obj : m_scene_objects) {
            bool matches = obj_filter.isEmpty();
            if (!matches) {
                QString name_low = obj.name.toLower();
                QString tmpl_low = obj.template_name.toLower();
                QString role_low = obj.role.toLower();
                QString idx_str  = QString::number(obj.index);
                QString obj_str  = QString("obj%1").arg(obj.index);

                QStringList tokens = obj_filter.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (tokens.size() > 1) {
                    bool all_tok = true;
                    for (const auto& t : tokens) {
                        if (!name_low.contains(t) && !tmpl_low.contains(t) && !role_low.contains(t) && idx_str != t && obj_str != t) {
                            all_tok = false;
                            break;
                        }
                    }
                    matches = all_tok;
                } else {
                    if (name_low.contains(obj_filter) ||
                        tmpl_low.contains(obj_filter) ||
                        role_low.contains(obj_filter) ||
                        idx_str == obj_filter ||
                        obj_str == obj_filter) {
                        matches = true;
                    }
                }
            }

            if (!matches) continue;

            auto* item = new QListWidgetItem;
            item->setIcon(icon_for_object(obj));

            QString display_name = obj.name.isEmpty() ? QString("Object #%1").arg(obj.index) : obj.name;
            QString role_info = obj.template_name.isEmpty()
                                    ? obj.role
                                    : QString("%1 (%2)").arg(obj.role, obj.template_name);

            item->setText(QString("@%1   [%2]   (X: %3, Y: %4, Z: %5)")
                              .arg(display_name)
                              .arg(role_info)
                              .arg(QString::number(obj.x, 'f', 1))
                              .arg(QString::number(obj.y, 'f', 1))
                              .arg(QString::number(obj.z, 'f', 1)));

            item->setData(Qt::UserRole, QString());
            item->setData(Qt::UserRole + 1, obj.index);
            item->setData(Qt::UserRole + 2, true); // is_scene_object
            m_results_list->addItem(item);

            if (++matched >= 150) break;
        }

        if (m_results_list->count() > 0) {
            m_results_list->setCurrentRow(0);
        }
        return;
    }

    // ── Mode 2: Project & Vanilla Files ──
    int matched = 0;
    for (const auto& f : m_all_files) {
        if (!query.isEmpty() && !f.relative_path.toLower().contains(query) && !f.file_name.toLower().contains(query)) {
            continue;
        }

        auto* item = new QListWidgetItem;
        item->setIcon(icon_for_file(f.file_name));
        if (f.is_vanilla) {
            item->setText(QString("%1   [Vanilla]  (%2)").arg(f.file_name, f.relative_path));
            item->setForeground(QColor(0x8B, 0x94, 0x9E));
        } else {
            item->setText(QString("%1   (%2)").arg(f.file_name, f.relative_path));
        }
        item->setData(Qt::UserRole, f.full_path);
        item->setData(Qt::UserRole + 2, false); // is not scene object
        m_results_list->addItem(item);

        if (++matched >= 150) break; // keep list responsive
    }

    if (m_results_list->count() > 0) {
        m_results_list->setCurrentRow(0);
    }
}

void SearchEverywhereDialog::on_search_text_changed(const QString& query) {
    update_results(query);
}

void SearchEverywhereDialog::on_item_activated(QListWidgetItem* item) {
    if (!item) return;
    if (item->data(Qt::UserRole + 2).toBool()) {
        int obj_idx = item->data(Qt::UserRole + 1).toInt();
        if (obj_idx >= 0) {
            emit objectSelected(obj_idx);
            accept();
            return;
        }
    }
    QString full_path = item->data(Qt::UserRole).toString();
    if (!full_path.isEmpty()) {
        emit fileSelected(full_path);
        accept();
    }
}

void SearchEverywhereDialog::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        reject();
        return;
    }
    if (event->key() == Qt::Key_Down) {
        int cur = m_results_list->currentRow();
        if (cur < m_results_list->count() - 1) {
            m_results_list->setCurrentRow(cur + 1);
        }
        return;
    }
    if (event->key() == Qt::Key_Up) {
        int cur = m_results_list->currentRow();
        if (cur > 0) {
            m_results_list->setCurrentRow(cur - 1);
        }
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        on_item_activated(m_results_list->currentItem());
        return;
    }

    QDialog::keyPressEvent(event);
}
