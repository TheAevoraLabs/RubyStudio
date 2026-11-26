#pragma once

#include "tools/scene_loader.h"
#include <QDialog>
#include <vector>
#include <string>

class QTableWidget;
class QPushButton;
class QLabel;

namespace ruby::panels {

class SceneImportsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SceneImportsDialog(QWidget* parent, av::SceneData& scene,
                                const std::vector<std::string>& extra_roots);
    ~SceneImportsDialog() override = default;

    bool has_modifications() const { return m_modified; }

private slots:
    void on_add_clicked();
    void on_remove_clicked();
    void on_reload_clicked();

private:
    void refresh_table();

    av::SceneData& m_scene;
    std::vector<std::string> m_extra_roots;
    bool m_modified = false;

    QTableWidget* m_table = nullptr;
    QLabel* m_status_label = nullptr;
    QPushButton* m_add_btn = nullptr;
    QPushButton* m_remove_btn = nullptr;
    QPushButton* m_reload_btn = nullptr;
};

} // namespace ruby::panels
