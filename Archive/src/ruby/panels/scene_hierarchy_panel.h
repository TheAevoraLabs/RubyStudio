#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QToolButton>
#include <unordered_set>
#include "tools/scene_loader.h"

class QTreeView;
class QStandardItemModel;
class QStandardItem;

namespace ruby::panels {

class SceneHierarchyPanel final : public QWidget {
    Q_OBJECT
public:
    explicit SceneHierarchyPanel(QWidget* parent = nullptr);

    void set_scene(const av::SceneData& scene);
    void select_object(int index);
    void select_objects(const std::vector<int>& indices);
    void select_component(int object_index, int component_index);
    void expand_object(int index);
    void update_object_visibility(int index, bool visible);
    void focus_search();

signals:
    void objectSelected(int index);
    void objectsSelected(const std::vector<int>& indices);
    void objectViewScriptsRequested(int index);
    void componentSelected(int object_index, int component_index);
    void componentAddRequested(int object_index, const QString& type_name);
    void componentDeleteRequested(int object_index, int component_index);
    void componentCopyRequested(int object_index, int component_index);
    void componentPasteRequested(int object_index);
    void objectVisibilityChanged(int index, bool visible);
    void unlinkTemplateRequested(int index);
    void objectCreated(const QString& kind);
    void templateAddRequested();
    void objectDuplicated(int index);
    void objectDeleted(int index);
    void objectFocusRequested(int index);
    void cameraBoundsFitRequested();
    void groundMeshColorRequested(int object_index);
    void groundMeshRenameTextureRequested(int object_index, bool is_top);
    void collisionScriptRequested(int object_index, int component_index, bool is_on_collide);
    void sceneManageImportsRequested();

    // Keyboard shortcuts (Del / Ctrl+C / Ctrl+V / Ctrl+D / Alt+Up-Down) —
    // ImGui asset_viewer parity. Emitted from QShortcuts so they work while
    // this panel (or its tree) has focus; the viewport handles the same keys
    // in its own keyPressEvent when IT has focus, so nothing double-fires.
    void copyRequested();
    void cutRequested();
    void pasteRequested();
    void duplicateRequested();
    void deleteRequested();
    void moveRequested(int direction);   // -1 = up (earlier), +1 = down

private slots:
    void on_item_changed(QStandardItem* item);
    void show_context_menu(const QPoint& pos);
    void filter_tree(const QString& text);

private:
    QLineEdit* m_search = nullptr;
    QTreeView* m_tree = nullptr;
    QStandardItemModel* m_model = nullptr;
    bool m_updating_selection = false;
    int m_selected_index = -1;
    std::unordered_set<int> m_expanded_objects;
    av::SceneData m_last_scene;
    bool m_has_last_scene = false;
};

} // namespace ruby::panels
