#pragma once
// ============================================================================
// project_manager.h — Mod Project Management
// ============================================================================

#include <QObject>
#include <QString>
#include <QList>
#include <QJsonObject>
#include <QMap>

struct ModProject {
    QString id;           // e.g. "com.mymod.cool"
    QString name;
    QString version = "1.0";
    QString description;
    QString author;
    QString icon_path;    // local path to icon image
    QString local_path;   // ~/SwordigoStudio/projects/<id>/
};

class ProjectManager : public QObject {
    Q_OBJECT

public:
    static ProjectManager& instance();

    // Gating check
    bool can_create_new_project(QString* out_reason = nullptr) const;
    bool has_local_vanilla_resources() const;
    QString vanilla_resources_dir() const;
    QString studio_cache_dir() const;
    bool is_vanilla_resource(const QString& path) const;
    QString project_resource_path_for_vanilla(const QString& vanilla_path) const;
    bool prompt_init_vanilla_resources(QWidget* parent = nullptr);
    bool extract_vanilla_resources_to_global(const QString& custom_apk_path = QString());

    bool create_project(ModProject& proj, QString* out_error = nullptr);
    bool open_project(const QString& local_path);
    void close_project();

    QList<ModProject> list_recent_projects();
    ModProject current_project() const;
    bool has_project() const;

    // Push & Sync
    bool push_resource(const QString& local_file);
    bool push_all_resources();
    bool is_file_modified(const QString& local_file) const;
    void revert_to_vanilla(const QString& local_file);

    // Export
    bool export_mod_zip(const QString& dest_zip_path);

    // Update metadata from Project Structure dialog
    bool update_project_metadata(const ModProject& updated);

    // Delete mod from local disk and/or device (/Android/data/net.kiwi.launcher/files/mods/<id>/)
    bool delete_mod(const QString& mod_id_or_path, bool delete_from_local, bool delete_from_device, bool preserve_saves, QString* out_error = nullptr);
    QStringList list_device_mod_ids();

    QString sanitize_id(const QString& raw) const;
    QString projects_base_dir() const;
    QString device_mod_path(const QString& id) const;
    bool ensure_device_dir(const QString& path);
    bool push_with_scoped_storage_fallback(const QString& local, const QString& remote);

signals:
    void projectOpened(ModProject proj);
    void projectClosed();
    void syncStarted();
    void syncFinished(bool ok);
    void statusMessage(const QString& msg, const QString& level = "info");

private:
    explicit ProjectManager(QObject* parent = nullptr);

    void save_recent(const ModProject& proj);
    ModProject load_project_json(const QString& path);
    ModProject load_properties_toml(const QString& path, const QString& local_path);
    bool write_properties_toml(const ModProject& proj);

    // Vanilla extraction and manifest
    bool extract_vanilla_resources(const QString& target_resources_dir, const QString& studio_dir);
    QByteArray compute_file_hash(const QString& file_path) const;
    void build_vanilla_manifest(const QString& resources_dir, const QString& manifest_path);
    void load_vanilla_manifest(const QString& manifest_path);

    ModProject m_current;
    bool m_has_project = false;
    QMap<QString, QString> m_vanilla_hashes; // rel_path -> sha256
};
