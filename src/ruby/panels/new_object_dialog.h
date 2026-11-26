// ============================================================================
// new_object_dialog.h — Quick 'New Object' popup with template & snippets
// ============================================================================

#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>

namespace av {
    struct SceneData;
}

class QLineEdit;
class QPushButton;

namespace ruby::panels {

enum class ObjectSnippet {
    None,
    CollisionShape,
    GroundMesh,
    Model,
    SpawnPoint,
    PortalGate,
    Marker
};

struct NewObjectResult {
    bool accepted = false;
    ObjectSnippet snippet = ObjectSnippet::None;
    QString template_name;
    QString model_name;
    QString identifier;
    float spawn_pos[3] = {0.0f, 0.0f, 0.0f};
};

class NewObjectDialog : public QDialog {
    Q_OBJECT
public:
    NewObjectDialog(QWidget* parent,
                    const av::SceneData& scene,
                    const float spawn_pos[3],
                    const QStringList& available_templates,
                    const QStringList& available_models = QStringList(),
                    const QString& project_root = QString());

    NewObjectResult result() const;

private slots:
    void on_snippet_clicked(ObjectSnippet snippet);
    void on_browse_model();
    void on_create_clicked();

private:
    void update_snippet_ui(ObjectSnippet snippet);
    QString fresh_identifier_for(ObjectSnippet snippet) const;

    const av::SceneData& m_scene;
    float m_spawn_pos[3] = {0.0f, 0.0f, 0.0f};
    ObjectSnippet m_active_snippet = ObjectSnippet::None;
    NewObjectResult m_result;
    QString m_project_root;

    QLineEdit* m_template_edit = nullptr;
    QLineEdit* m_model_edit = nullptr;
    QPushButton* m_btn_browse_model = nullptr;
    QLineEdit* m_identifier_edit = nullptr;

    QPushButton* m_btn_collision = nullptr;
    QPushButton* m_btn_ground = nullptr;
    QPushButton* m_btn_model = nullptr;
    QPushButton* m_btn_spawn = nullptr;
    QPushButton* m_btn_portal = nullptr;
    QPushButton* m_btn_marker = nullptr;
    QPushButton* m_create_btn = nullptr;
};

} // namespace ruby::panels
