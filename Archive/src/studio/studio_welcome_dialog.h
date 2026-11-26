#pragma once
// ============================================================================
// studio_welcome_dialog.h — Android Studio-Style Welcome & Project Hub Window
// ============================================================================

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStackedWidget>
#include "project_manager.h"

namespace ruby::editor {

class StudioWelcomeDialog : public QDialog {
    Q_OBJECT

public:
    explicit StudioWelcomeDialog(QWidget* parent = nullptr);
    ~StudioWelcomeDialog() override = default;

    QString selected_project_path() const { return m_selected_project_path; }

public slots:
    void refresh();
    void refresh_device_status();
    void refresh_recent_projects();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void on_new_project_clicked();
    void on_open_project_clicked();
    void on_search_text_changed(const QString& query);

private:
    void setup_ui();
    QWidget* create_sidebar();
    QWidget* create_projects_page();
    QWidget* create_docs_page();
    QWidget* create_settings_page();

    // Window drag state for custom title bar
    QPoint m_drag_pos;
    bool   m_dragging = false;

    // UI elements
    QStackedWidget* m_pages_stack      = nullptr;
    QLineEdit*      m_search_edit      = nullptr;
    QVBoxLayout*    m_recent_list_layout = nullptr;
    QLabel*         m_device_status_lbl  = nullptr;
    QLabel*         m_device_pill        = nullptr;

    QPushButton*    m_btn_nav_projects = nullptr;
    QPushButton*    m_btn_nav_docs     = nullptr;
    QPushButton*    m_btn_nav_settings = nullptr;

    QString         m_selected_project_path;
    QList<ModProject> m_all_projects;
};

} // namespace ruby::editor
