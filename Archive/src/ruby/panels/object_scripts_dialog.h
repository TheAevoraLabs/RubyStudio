#pragma once
// ============================================================================
// object_scripts_dialog.h — View & Edit All Embedded Scripts on an Object
// ============================================================================

#include <QDialog>
#include <QString>
#include <vector>
#include <string>
#include "tools/scene_loader.h"

class QListWidget;
class QLabel;
class QPushButton;
class QMenu;
class QStackedWidget;

namespace ruby::editor {
class ScriptIDEWidget;
}

namespace ruby::panels {

struct ScriptItemInfo {
    int component_index = -1;
    std::string component_name;
    uint32_t component_type_id = 0;
    std::string field_name;
    uint32_t field_number = 0;
    std::string source;
    bool is_inherited = false;
    bool modified = false;
};

class ObjectScriptsDialog : public QDialog {
    Q_OBJECT
public:
    explicit ObjectScriptsDialog(QWidget* parent, av::SceneObject& object, const std::string& object_display_name);
    ~ObjectScriptsDialog() override = default;

    bool has_modifications() const { return m_modified; }
    void focus_script(const std::string& field_name);

protected:
    void done(int r) override;

private slots:
    void on_script_selected(int row);
    void on_save_clicked();
    void on_attach_script_clicked();
    void on_remove_script_clicked();
    void on_insert_snippet_clicked();
    void attach_script_hook(int component_idx, const std::string& comp_name, uint32_t field_num, const std::string& hook_name, const std::string& starter_code);

private:
    void collect_scripts();
    void refresh_script_list();
    void save_current_ide_text();
    void update_empty_state();

    av::SceneObject& m_object;
    std::string m_object_name;
    std::vector<ScriptItemInfo> m_scripts;
    bool m_modified = false;
    int m_current_row = -1;

    QLabel* m_count_badge = nullptr;
    QListWidget* m_list = nullptr;
    QLabel* m_banner_label = nullptr;
    ruby::editor::ScriptIDEWidget* m_ide = nullptr;
    QPushButton* m_save_btn = nullptr;
    QPushButton* m_remove_btn = nullptr;
    QPushButton* m_attach_btn = nullptr;
    QPushButton* m_snippet_btn = nullptr;

    QStackedWidget* m_right_stack = nullptr;
    QWidget* m_empty_widget = nullptr;
    QWidget* m_editor_widget = nullptr;
};

} // namespace ruby::panels
