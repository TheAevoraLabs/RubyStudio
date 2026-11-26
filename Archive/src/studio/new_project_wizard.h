#pragma once
// ============================================================================
// new_project_wizard.h — Multi-step new project wizard dialog
// ============================================================================

#include <QDialog>
#include <QStackedWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include "project_manager.h"

class NewProjectWizard : public QDialog {
    Q_OBJECT

public:
    explicit NewProjectWizard(QWidget* parent = nullptr);

    ModProject get_project() const;

private slots:
    void on_next();
    void on_back();
    void on_create();
    void on_browse_icon();
    void on_id_changed(const QString& text);
    void update_buttons();

private:
    bool validate_page1();
    bool validate_page2();
    QString sanitize_id(const QString& raw) const;
    void show_error(const QString& msg);

    // UI
    QStackedWidget* m_stack      = nullptr;
    QPushButton*    m_btn_back   = nullptr;
    QPushButton*    m_btn_next   = nullptr;
    QPushButton*    m_btn_create = nullptr;

    // Page 1
    QLineEdit* m_id_edit      = nullptr;
    QLineEdit* m_name_edit    = nullptr;
    QLineEdit* m_version_edit = nullptr;
    QTextEdit* m_desc_edit    = nullptr;
    QLineEdit* m_author_edit  = nullptr;
    QLabel*    m_id_status    = nullptr;
    QLabel*    m_error_label  = nullptr;

    // Page 2
    QLabel*    m_icon_preview = nullptr;
    QString    m_icon_path;

    ModProject m_project;
};
