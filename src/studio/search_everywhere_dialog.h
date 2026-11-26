#pragma once
// ============================================================================
// search_everywhere_dialog.h — Android Studio / IntelliJ "Find File" (Ctrl+Shift+N)
// ============================================================================

#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>
#include <QStringList>
#include <QFileInfo>

class SearchEverywhereDialog : public QDialog {
    Q_OBJECT

public:
    struct SceneObjectEntry {
        int index = -1;
        QString name;
        QString template_name;
        QString role;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    explicit SearchEverywhereDialog(QWidget* parent = nullptr);

    void refresh_files(const QString& root_dir, const QString& vanilla_dir = QString());
    void set_scene_objects(const std::vector<SceneObjectEntry>& objects);
    void open_for_scene_objects(int preselected_index = -1);

signals:
    void fileSelected(const QString& full_path);
    void objectSelected(int object_index);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void on_search_text_changed(const QString& query);
    void on_item_activated(QListWidgetItem* item);

private:
    struct FileEntry {
        QString full_path;
        QString relative_path;
        QString file_name;
        bool is_vanilla = false;
    };

    QLineEdit*   m_search_input = nullptr;
    QListWidget* m_results_list = nullptr;
    QList<FileEntry> m_all_files;
    std::vector<SceneObjectEntry> m_scene_objects;

    void update_results(const QString& filter);
    QIcon icon_for_file(const QString& file_name) const;
    QIcon icon_for_object(const SceneObjectEntry& entry) const;
};
