#pragma once
// ============================================================================
// project_structure_dialog.h — Project Structure & Mod Settings Dialog (Ctrl+Shift+S)
// ============================================================================

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include "project_manager.h"

class ProjectStructureDialog : public QDialog {
    Q_OBJECT

public:
    explicit ProjectStructureDialog(QWidget* parent = nullptr);

    void load_project(const ModProject& project);

signals:
    void projectUpdated(const ModProject& project);
    void projectDeleted(const QString& mod_id);

private slots:
    void on_browse_icon();
    void on_reset_icon();
    void on_save_clicked();
    void on_delete_clicked();

private:
    void setup_ui();

    ModProject  m_project;
    QString     m_icon_path;
    bool        m_icon_changed = false;

    QLineEdit*  m_id_edit       = nullptr;
    QLineEdit*  m_name_edit     = nullptr;
    QLineEdit*  m_version_edit  = nullptr;
    QLineEdit*  m_author_edit   = nullptr;
    QTextEdit*  m_desc_edit     = nullptr;
    QLabel*     m_icon_preview  = nullptr;
    QLabel*     m_status_label  = nullptr;
};
