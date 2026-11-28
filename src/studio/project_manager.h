#pragma once
// ============================================================================
// project_manager.h — Mod Project Management
// ============================================================================

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QJsonObject>
#include <QMap>

class QWidget;

struct ModProject {
    QString id;           // e.g. "com.mymod.cool"
    QString name;
    QString version = "1.0";
    QString description;
    QString author;
    QString icon_path;    // local path to icon image
    QString vanilla_source; // Transient APK or asset folder used to create the project.
    QString local_path;   // Project root directory.
    bool folder_project = false;
};

class ProjectManager : public QObject {
    Q_OBJECT

public:
    static ProjectManager& instance();

    bool has_local_vanilla_resources() const;
    QString vanilla_resources_dir() const;
    QString recaver_executable() const;
    bool choose_recaver_executable(QWidget* parent = nullptr);
    bool set_game_resources(const QString& path);
    bool is_project_directory(const QString& path) const;
    bool is_folder_project(const QString& path) const;
    static bool contains_path(const QString& root, const QString& path);
    static QString workspace_for_file(const QString& file, const QString& active_workspace = {});
    static QString resource_directory(const QString& root);
    void remember_workspace(const QString& path, bool as_folder);
    QStringList recent_folders() const;
    bool add_folder_project(const QString& path, QString* error = nullptr);
    QString studio_cache_dir() const;
    bool is_vanilla_resource(const QString& path) const;
    QString project_resource_path_for_vanilla(const QString& vanilla_path) const;

    bool create_project(ModProject& proj, QString* out_error = nullptr);
    bool open_project(const QString& local_path);
    void close_project();

    QList<ModProject> list_recent_projects();
    ModProject current_project() const;
    bool has_project() const;

    bool is_file_modified(const QString& local_file) const;
    void revert_to_vanilla(const QString& local_file);

    // Export
    bool export_mod_zip(const QString& dest_zip_path);

    // Update metadata from Project Structure dialog
    bool update_project_metadata(const ModProject& updated);

    bool delete_mod(const QString& mod_id_or_path, QString* out_error = nullptr);

    QString sanitize_id(const QString& raw) const;
    QString projects_base_dir() const;

signals:
    void projectOpened(ModProject proj);
    void projectClosed();
    void statusMessage(const QString& msg, const QString& level = "info");

private:
    explicit ProjectManager(QObject* parent = nullptr);

    QString normalized_game_resources(const QString& path) const;
    void save_recent(const ModProject& proj);
    ModProject load_project_json(const QString& path);
    ModProject load_properties_toml(const QString& path, const QString& local_path);
    bool write_properties_toml(const ModProject& proj);

    // Vanilla resource comparison
    QByteArray compute_file_hash(const QString& file_path) const;
    void load_vanilla_manifest(const QString& manifest_path);

    ModProject m_current;
    bool m_has_project = false;
    QMap<QString, QString> m_vanilla_hashes; // rel_path -> sha256
};
