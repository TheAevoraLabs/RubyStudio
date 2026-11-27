#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

namespace ruby::editor {

class StudioWelcomeDialog : public QDialog {
    Q_OBJECT

public:
    explicit StudioWelcomeDialog(QWidget* parent = nullptr);
    QString selected_project_path() const { return m_selected_project_path; }
    bool open_as_folder() const { return m_open_as_folder; }

private:
    void create_project();
    void open_project();
    void open_file();
    void use_project(const QString& path);
    void refresh_projects();
    void refresh_runtime();

    QString m_selected_project_path;
    bool m_open_as_folder = false;
    QListWidget* m_projects = nullptr;
    QLineEdit* m_filter = nullptr;
    QLabel* m_assets = nullptr;
    QLabel* m_runtime = nullptr;
};

} // namespace ruby::editor
