// ============================================================================
// project_manager.cpp — Mod Project Management
// ============================================================================

#include "project_manager.h"
#include "adb/adb_manager.h"
#include "platform/zip_archive.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QPixmap>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDateTime>
#include <QTextStream>
#include <QSettings>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QProcess>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QCoreApplication>

ProjectManager& ProjectManager::instance() {
    static ProjectManager inst;
    return inst;
}

ProjectManager::ProjectManager(QObject* parent) : QObject(parent) {}

QString ProjectManager::projects_base_dir() const {
    QString base = QDir::homePath() + "/SwordigoStudio/projects";
    QDir().mkpath(base);
    return base;
}

QString ProjectManager::vanilla_resources_dir() const {
    // 1. Current working directory /resources if populated
    QString cwd_res = QDir::cleanPath(QDir::currentPath() + "/resources") + "/";
    if (QDir(cwd_res).exists() && QDir(cwd_res).entryList(QDir::Files).size() > 50) {
        return cwd_res;
    }
    // 2. Relative to application executable (e.g. build/bin/swordigo_studio -> resources)
    QString app_res = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../../resources") + "/";
    if (QDir(app_res).exists() && QDir(app_res).entryList(QDir::Files).size() > 50) {
        return app_res;
    }
    // 3. User home SwordigoStudio/resources
    QString p = QDir::homePath() + "/SwordigoStudio/resources/";
    if (!QDir(p).exists()) {
        QDir().mkpath(p);
    }
    return p;
}

QString ProjectManager::studio_cache_dir() const {
    QString base;
    if (m_has_project && !m_current.local_path.isEmpty()) {
        base = m_current.local_path + ".studio/cache/";
    } else {
        base = QDir::homePath() + "/.local/share/SwordigoStudio/cache/";
    }
    QDir().mkpath(base);
    return base;
}

bool ProjectManager::is_vanilla_resource(const QString& path) const {
    if (path.isEmpty()) return false;
    QString norm = QDir::cleanPath(path);
    QString vdir = QDir::cleanPath(vanilla_resources_dir());
    QString cache = QDir::cleanPath(QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources");
    QString cwd_res = QDir::cleanPath(QDir::currentPath() + "/resources");
    QString home_res = QDir::cleanPath(QDir::homePath() + "/SwordigoStudio/resources");
    return norm.startsWith(vdir) || norm.startsWith(cache) || norm.startsWith(cwd_res) || norm.startsWith(home_res);
}

QString ProjectManager::project_resource_path_for_vanilla(const QString& vanilla_path) const {
    if (!m_has_project) return QString();
    QString norm = QDir::cleanPath(vanilla_path);
    QString vdir = QDir::cleanPath(vanilla_resources_dir());
    QString rel;
    if (norm.startsWith(vdir)) {
        rel = QDir(vdir).relativeFilePath(norm);
    } else {
        QString cache = QDir::cleanPath(QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources");
        QString cwd_res = QDir::cleanPath(QDir::currentPath() + "/resources");
        QString home_res = QDir::cleanPath(QDir::homePath() + "/SwordigoStudio/resources");
        if (norm.startsWith(cache)) {
            rel = QDir(cache).relativeFilePath(norm);
        } else if (norm.startsWith(cwd_res)) {
            rel = QDir(cwd_res).relativeFilePath(norm);
        } else if (norm.startsWith(home_res)) {
            rel = QDir(home_res).relativeFilePath(norm);
        } else {
            rel = QFileInfo(norm).fileName();
        }
    }
    return m_current.local_path + "resources/" + rel;
}

QString ProjectManager::sanitize_id(const QString& raw) const {
    QString s = raw.trimmed();
    static QRegularExpression re("[^a-zA-Z0-9._-]");
    s.replace(re, "_");
    return s;
}

QString ProjectManager::device_mod_path(const QString& id) const {
    return QString("/sdcard/Android/data/net.kiwi.launcher/files/mods/%1/").arg(sanitize_id(id));
}

bool ProjectManager::has_local_vanilla_resources() const {
    const QString vdir = vanilla_resources_dir();
    if (QDir(vdir).exists() && QDir(vdir).entryList(QDir::Files).size() > 50) {
        return true;
    }
    const QString cache = QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources";
    if (QDir(cache).exists() && QDir(cache).entryList(QDir::Files).size() > 50) {
        return true;
    }
    return false;
}

bool ProjectManager::prompt_init_vanilla_resources(QWidget* parent) {
    if (has_local_vanilla_resources()) {
        QString manifest_path = vanilla_resources_dir() + ".manifest.json";
        if (!QFile::exists(manifest_path)) {
            build_vanilla_manifest(vanilla_resources_dir(), manifest_path);
        } else {
            load_vanilla_manifest(manifest_path);
        }
        return true;
    }

    // Try automatic ADB pull first if device connected
    auto& adb = AdbManager::instance();
    if (adb.is_device_connected()) {
        QString out;
        adb.shell("pm path com.touchfoo.swordigo", &out);
        if (out.contains("package:")) {
            emit statusMessage("Pulling vanilla Swordigo game assets from connected Android device...", "info");
            if (extract_vanilla_resources_to_global()) {
                return true;
            }
        }
    }

    // Prompt user to select APK or pull via ADB
    QMessageBox box(parent);
    box.setWindowTitle("Vanilla Game Resources Required");
    box.setText("<h3>Swordigo Studio Setup</h3>"
                "<p>Swordigo Studio requires original game assets (scenes, models, textures) "
                "to edit levels and preview 3D worlds.</p>"
                "<p>Please select the Swordigo APK, or pull from an Android device with Swordigo installed via ADB.</p>");
    box.setIcon(QMessageBox::Information);
    QPushButton* btn_apk = box.addButton("Select Swordigo APK...", QMessageBox::ActionRole);
    QPushButton* btn_adb = box.addButton("Pull Split APK from ADB", QMessageBox::ActionRole);
    box.addButton("Cancel / Skip", QMessageBox::RejectRole);

    box.exec();
    if (box.clickedButton() == btn_apk) {
        QString apk_path = QFileDialog::getOpenFileName(parent, "Select Swordigo APK", QDir::homePath(), "Android Package (*.apk)");
        if (!apk_path.isEmpty()) {
            return extract_vanilla_resources_to_global(apk_path);
        }
    } else if (box.clickedButton() == btn_adb) {
        return extract_vanilla_resources_to_global();
    }
    return false;
}

bool ProjectManager::extract_vanilla_resources_to_global(const QString& custom_apk_path) {
    QString target_dir = vanilla_resources_dir();
    QDir().mkpath(target_dir);

    // 1. From provided APK path
    if (!custom_apk_path.isEmpty() && QFile::exists(custom_apk_path)) {
        emit statusMessage(QString("Extracting vanilla resources from %1...").arg(custom_apk_path), "info");
        QProcess proc;
        proc.start("unzip", {"-q", "-j", "-o", custom_apk_path, "assets/resources/*", "-d", target_dir});
        if (proc.waitForFinished(60000) && proc.exitCode() == 0) {
            int count = QDir(target_dir).entryList(QDir::Files).size();
            if (count > 50) {
                build_vanilla_manifest(target_dir, target_dir + ".manifest.json");
                emit statusMessage(QString("Successfully extracted %1 vanilla resources to %2.").arg(count).arg(target_dir), "success");
                return true;
            }
        }
    }

    // 2. From connected ADB device split APK
    auto& adb = AdbManager::instance();
    if (adb.is_device_connected()) {
        QString out;
        adb.shell("pm path com.touchfoo.swordigo", &out);
        QString target_apk;
        for (const QString& line : out.split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts)) {
            QString l = line.trimmed();
            if (l.startsWith("package:")) {
                QString p = l.mid(8).trimmed();
                if (p.endsWith("base.apk")) { target_apk = p; break; }
                if (target_apk.isEmpty() && p.endsWith(".apk")) target_apk = p;
            }
        }
        if (!target_apk.isEmpty()) {
            QString temp_apk = QDir::tempPath() + "/swordigo_base.apk";
            emit statusMessage(QString("Pulling split APK from device (%1)...").arg(target_apk), "info");
            if (adb.pull_file(target_apk, temp_apk)) {
                QProcess proc;
                proc.start("unzip", {"-q", "-j", "-o", temp_apk, "assets/resources/*", "-d", target_dir});
                proc.waitForFinished(60000);
                QFile::remove(temp_apk);
                int count = QDir(target_dir).entryList(QDir::Files).size();
                if (count > 50) {
                    build_vanilla_manifest(target_dir, target_dir + ".manifest.json");
                    emit statusMessage(QString("Extracted %1 vanilla resources via ADB to %2.").arg(count).arg(target_dir), "success");
                    return true;
                }
            }
        }
    }

    // 3. Fallback to existing local global cache if present
    const QString global_cache = QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources";
    if (QDir(global_cache).exists()) {
        QStringList files = QDir(global_cache).entryList(QDir::Files);
        if (files.size() > 50) {
            for (const QString& fn : files) {
                QFile::copy(QDir(global_cache).filePath(fn), QDir(target_dir).filePath(fn));
            }
            int count = QDir(target_dir).entryList(QDir::Files).size();
            if (count > 50) {
                build_vanilla_manifest(target_dir, target_dir + ".manifest.json");
                return true;
            }
        }
    }

    return false;
}

bool ProjectManager::can_create_new_project(QString* out_reason) const {
    auto& adb = AdbManager::instance();
    if (adb.is_device_connected()) {
        QString out;
        adb.shell("pm list packages", &out);

        if (!out.contains("net.kiwi.launcher")) {
            if (out_reason) *out_reason = "Kiwi Launcher (net.kiwi.launcher) is not installed on the device.\nPlease install the Kiwi Launcher APK on your device.";
            return false;
        }

        if (!out.contains("com.touchfoo.swordigo")) {
            if (out_reason) *out_reason = "Vanilla Swordigo (com.touchfoo.swordigo) is not installed on the device.\nPlease install Swordigo from Google Play.";
            return false;
        }

        return true;
    }

    if (has_local_vanilla_resources()) {
        return true;
    }

    if (out_reason) *out_reason = "No ADB device connected. Connect your phone via USB and enable USB Debugging to copy resources directly from Swordigo Split APK.";
    return false;
}

bool ProjectManager::write_properties_toml(const ModProject& proj) {
    QString toml_path = proj.local_path + "properties.toml";
    QFile f(toml_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream s(&f);
    s << "[mod]\n";
    s << "# ID of the Mod\n";
    s << "id = \"" << proj.id << "\"\n";
    s << "# Name of the Mod\n";
    s << "name = \"" << proj.name << "\"\n";
    s << "# Version\n";
    s << "version = \"" << (proj.version.isEmpty() ? "1.0" : proj.version) << "\"\n";
    s << "# Description of the Mod (Supports custom MD)\n";
    s << "description = \"\"\"\n" << proj.description << "\n\"\"\"\n";
    s << "# Author of Mod\n";
    s << "author = \"" << proj.author << "\"\n";
    f.close();

    return true;
}

bool ProjectManager::ensure_device_dir(const QString& path) {
    QString out;
    bool ok = AdbManager::instance().shell(QString("mkdir -p \"%1\"").arg(path), &out);
    if (!ok || out.contains("Permission denied")) {
        if (path.contains("net.kiwi.launcher/files/")) {
            QString rel = path.section("net.kiwi.launcher/files/", 1);
            AdbManager::instance().shell(QString("run-as net.kiwi.launcher mkdir -p \"files/%1\"").arg(rel), &out);
        }
    }
    return true;
}

bool ProjectManager::push_with_scoped_storage_fallback(const QString& local, const QString& remote) {
    auto& adb = AdbManager::instance();
    // 1. Try direct push
    if (adb.push_file(local, remote)) {
        return true;
    }

    emit statusMessage(QString("Direct push to %1 failed (scoped storage restriction). Trying fallback...").arg(remote), "warning");

    // 2. Scoped storage fallback: push to /sdcard/Download/ and move via shell
    QString filename = QFileInfo(local).fileName();
    QString temp_remote = QString("/sdcard/Download/studio_tmp_%1").arg(filename);

    if (!adb.push_file(local, temp_remote)) {
        emit statusMessage(QString("Fallback push to %1 also failed.").arg(temp_remote), "error");
        return false;
    }

    // Ensure remote directory exists
    QString remote_dir = QFileInfo(remote).path();
    ensure_device_dir(remote_dir);

    QString move_cmd = QString("cp \"%1\" \"%2\" && rm \"%3\"").arg(temp_remote, remote, temp_remote);
    QString out;
    bool ok = adb.shell(move_cmd, &out);
    if (!ok || out.contains("Permission denied")) {
        if (remote.contains("net.kiwi.launcher/files/")) {
            QString rel = remote.section("net.kiwi.launcher/files/", 1);
            QString fallback_cmd = QString("run-as net.kiwi.launcher sh -c 'cp \"%1\" \"files/%2\" && rm -f \"%1\"'").arg(temp_remote, rel);
            ok = adb.shell(fallback_cmd, &out);
        }
    }
    if (ok) {
        emit statusMessage(QString("Pushed %1 → %2 via Download fallback.").arg(local, remote), "success");
    } else {
        emit statusMessage(QString("Failed to move file on device: %1").arg(out), "error");
    }
    return ok;
}

QByteArray ProjectManager::compute_file_hash(const QString& file_path) const {
    QFile f(file_path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (hash.addData(&f)) return hash.result().toHex();
    return QByteArray();
}

void ProjectManager::build_vanilla_manifest(const QString& resources_dir, const QString& manifest_path) {
    QJsonObject manifest;
    QDir dir(resources_dir);
    QDirIterator it(resources_dir, QDir::Files, QDirIterator::Subdirectories);

    m_vanilla_hashes.clear();
    while (it.hasNext()) {
        it.next();
        QString rel = dir.relativeFilePath(it.filePath());
        QString h = compute_file_hash(it.filePath());
        manifest[rel] = h;
        m_vanilla_hashes[rel] = h;
    }

    QFile mf(manifest_path);
    if (mf.open(QIODevice::WriteOnly)) {
        mf.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
        mf.close();
    }
}

void ProjectManager::load_vanilla_manifest(const QString& manifest_path) {
    m_vanilla_hashes.clear();
    QString target = manifest_path;
    if (!QFile::exists(target)) {
        target = vanilla_resources_dir() + ".manifest.json";
    }
    if (!QFile::exists(target)) {
        build_vanilla_manifest(vanilla_resources_dir(), target);
    }
    QFile mf(target);
    if (!mf.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(mf.readAll());
    mf.close();
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        m_vanilla_hashes[it.key()] = it.value().toString();
    }
}

bool ProjectManager::is_file_modified(const QString& local_file) const {
    if (!m_has_project) return false;
    QDir res_dir(m_current.local_path + "resources");
    QString rel = res_dir.relativeFilePath(local_file);
    if (!m_vanilla_hashes.contains(rel)) {
        return true; // Newly added file
    }
    QString cur_hash = compute_file_hash(local_file);
    return cur_hash != m_vanilla_hashes.value(rel);
}

void ProjectManager::revert_to_vanilla(const QString& local_file) {
    if (!m_has_project) return;
    QDir res_dir(m_current.local_path + "resources");
    QString rel = res_dir.relativeFilePath(local_file);
    QString pristine = m_current.local_path + ".studio/vanilla_resources/" + rel;
    if (QFile::exists(pristine)) {
        QFile::remove(local_file);
        QFile::copy(pristine, local_file);
        emit statusMessage(QString("Reverted %1 to vanilla.").arg(rel), "success");
    }
}

bool ProjectManager::extract_vanilla_resources(const QString& target_resources_dir, const QString& studio_dir) {
    auto& adb = AdbManager::instance();
    QString out;
    adb.shell("pm path com.touchfoo.swordigo", &out);

    QString temp_dir = studio_dir + "/temp_apk";
    QDir().mkpath(temp_dir);

    QStringList lines = out.split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts);
    QString target_apk;
    // Prefer base.apk from split APK install
    for (const QString& line : lines) {
        QString l = line.trimmed();
        if (l.startsWith("package:")) {
            QString apk_path = l.mid(8).trimmed();
            if (apk_path.endsWith("base.apk")) {
                target_apk = apk_path;
                break;
            }
        }
    }
    if (target_apk.isEmpty()) {
        for (const QString& line : lines) {
            QString l = line.trimmed();
            if (l.startsWith("package:")) {
                QString apk_path = l.mid(8).trimmed();
                if (apk_path.endsWith(".apk")) {
                    target_apk = apk_path;
                    break;
                }
            }
        }
    }

    bool pulled_ok = false;
    QString local_apk = temp_dir + "/swordigo.apk";
    if (!target_apk.isEmpty()) {
        emit statusMessage(QString("Pulling vanilla APK from device (%1)...").arg(target_apk), "info");
        pulled_ok = adb.pull_file(target_apk, local_apk);
    }

    QString pristine_dir = studio_dir + "/vanilla_resources";
    QDir().mkpath(pristine_dir);
    QString global_cache = QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources";
    QDir().mkpath(global_cache);

    bool extraction_succeeded = false;

    if (pulled_ok && QFile::exists(local_apk) && QFileInfo(local_apk).size() > 1000000) {
        emit statusMessage("Extracting vanilla resources from device APK...", "info");
        QDir().mkpath(target_resources_dir);

        // 1. Extract directly into project resources/ (flattening with -j)
        QProcess proc;
        proc.start("unzip", {"-q", "-j", "-o", local_apk, "assets/resources/*", "-d", target_resources_dir});
        bool unzip1 = proc.waitForFinished(60000) && (proc.exitCode() == 0);

        // 2. Extract into pristine directory (.studio/vanilla_resources/)
        QProcess proc_pris;
        proc_pris.start("unzip", {"-q", "-j", "-o", local_apk, "assets/resources/*", "-d", pristine_dir});
        proc_pris.waitForFinished(60000);

        // 3. Save into global cache for instant offline project creation
        QProcess proc_cache;
        proc_cache.start("unzip", {"-q", "-j", "-o", local_apk, "assets/resources/*", "-d", global_cache});
        proc_cache.waitForFinished(60000);

        int count = QDir(target_resources_dir).entryList(QDir::Files).size();
        if (count > 50) {
            extraction_succeeded = true;
            emit statusMessage(QString("Extracted %1 vanilla game resources from device APK.").arg(count), "success");
        }
        QFile::remove(local_apk);
    }

    if (!extraction_succeeded) {
        // Fallback to local vanilla resource folders
        const QStringList local_res_dirs = {
            global_cache,
            QDir::homePath() + "/SwordigoStudio/projects/a/resources",
            QDir::homePath() + "/SwordigoStudio/resources",
            QDir::homePath() + "/SwordigoDesktop/resources"
        };
        for (const QString& src : local_res_dirs) {
            if (QDir(src).exists()) {
                QStringList files = QDir(src).entryList(QDir::Files);
                if (files.size() > 50) {
                    emit statusMessage(QString("Copying %1 vanilla resources from local cache (%2)...").arg(files.size()).arg(src), "info");
                    QDir().mkpath(target_resources_dir);
                    for (const QString& fn : files) {
                        QFile::copy(QDir(src).filePath(fn), QDir(target_resources_dir).filePath(fn));
                        QFile::copy(QDir(src).filePath(fn), QDir(pristine_dir).filePath(fn));
                    }
                    extraction_succeeded = true;
                    break;
                }
            }
        }
    }

    if (!extraction_succeeded) {
        // Fallback to local APKs
        const QStringList local_fallbacks = {
            "/home/rair/Downloads/Project/SwordigoMini.apk",
            QDir::homePath() + "/Downloads/Swordigo.apk",
            QDir::homePath() + "/Swordigo.apk"
        };
        for (const QString& fb : local_fallbacks) {
            if (QFile::exists(fb)) {
                emit statusMessage(QString("Extracting from local fallback APK: %1").arg(fb), "info");
                QDir().mkpath(target_resources_dir);
                QProcess proc;
                proc.start("unzip", {"-q", "-j", "-o", fb, "assets/resources/*", "-d", target_resources_dir});
                if (proc.waitForFinished(60000)) {
                    QProcess proc_pris;
                    proc_pris.start("unzip", {"-q", "-j", "-o", fb, "assets/resources/*", "-d", pristine_dir});
                    proc_pris.waitForFinished(60000);
                    int count = QDir(target_resources_dir).entryList(QDir::Files).size();
                    if (count > 50) {
                        extraction_succeeded = true;
                        break;
                    }
                }
            }
        }
    }

    if (!extraction_succeeded) {
        emit statusMessage("Warning: Could not extract vanilla APK resources. Working with empty resources folder.", "warning");
    }

    // Build hash manifest
    build_vanilla_manifest(target_resources_dir, studio_dir + "/manifest.json");

    // Clean up temp
    QDir(temp_dir).removeRecursively();
    return extraction_succeeded;
}

bool ProjectManager::create_project(ModProject& proj, QString* out_error) {
    QString reason;
    if (!can_create_new_project(&reason)) {
        if (out_error) *out_error = reason;
        return false;
    }

    QString base = projects_base_dir();
    proj.local_path = base + "/" + proj.id + "/";

    // 1. Create local directories (keep resources/, no out/ folder)
    QDir d;
    if (!d.mkpath(proj.local_path + "resources/")) {
        if (out_error) *out_error = "Could not create project directory: " + proj.local_path;
        return false;
    }
    if (!d.mkpath(proj.local_path + ".studio/")) {
        if (out_error) *out_error = "Could not create .studio metadata directory.";
        return false;
    }

    // Remove legacy out/ folder if it exists
    if (QDir(proj.local_path + "out/").exists()) {
        QDir(proj.local_path + "out/").removeRecursively();
    }

    // 2. Mod projects only contain modified and newly created resources!
    // Vanilla resources live in swordigo_studio/resources/ and are accessed read-only.
    // If the user modifies a vanilla resource, it is copied-on-write into projects/<mod>/resources/.
    if (!has_local_vanilla_resources()) {
        if (!prompt_init_vanilla_resources()) {
            if (out_error) *out_error = "Vanilla Swordigo resources not found. Please provide Swordigo APK or connect ADB.";
            return false;
        }
    }

    // 3. Write properties.toml
    if (!write_properties_toml(proj)) {
        if (out_error) *out_error = "Failed to write properties.toml.";
        return false;
    }

    // 4. Handle icon
    if (!proj.icon_path.isEmpty() && QFile::exists(proj.icon_path)) {
        QPixmap pm(proj.icon_path);
        if (!pm.isNull()) {
            QPixmap scaled = pm.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            scaled.save(proj.local_path + "icon.png", "PNG");
        }
    }

    // 5. Create device directory and push properties.toml + icon.png (only if device connected)
    if (AdbManager::instance().is_device_connected()) {
        QString dev_path = device_mod_path(proj.id);
        ensure_device_dir(dev_path);
        ensure_device_dir(dev_path + "resources/");

        push_with_scoped_storage_fallback(
            proj.local_path + "properties.toml",
            dev_path + "properties.toml"
        );

        if (QFile::exists(proj.local_path + "icon.png")) {
            push_with_scoped_storage_fallback(
                proj.local_path + "icon.png",
                dev_path + "icon.png"
            );
        }
    }

    // 6. Save project.json
    QJsonObject json;
    json["id"]          = proj.id;
    json["name"]        = proj.name;
    json["version"]     = proj.version;
    json["description"] = proj.description;
    json["author"]      = proj.author;
    json["icon_path"]   = proj.icon_path;
    json["local_path"]  = proj.local_path;
    json["created_at"]  = QDateTime::currentDateTime().toString(Qt::ISODate);

    QFile jf(proj.local_path + ".studio/project.json");
    if (jf.open(QIODevice::WriteOnly)) {
        jf.write(QJsonDocument(json).toJson(QJsonDocument::Indented));
        jf.close();
    }
    // Also save copy in root for backwards compat
    QFile::copy(proj.local_path + ".studio/project.json", proj.local_path + "project.json");

    save_recent(proj);

    m_current     = proj;
    m_has_project = true;
    emit projectOpened(proj);
    emit statusMessage(QString("Project '%1' created successfully.").arg(proj.name), "success");
    return true;
}

bool ProjectManager::open_project(const QString& local_path) {
    QString norm = local_path;
    if (!norm.endsWith('/')) norm += '/';

    QString json_path = norm + ".studio/project.json";
    if (!QFile::exists(json_path)) json_path = norm + "project.json";

    ModProject proj;
    if (QFile::exists(json_path)) {
        proj = load_project_json(json_path);
    } else if (QFile::exists(norm + "properties.toml")) {
        proj = load_properties_toml(norm + "properties.toml", norm);
    }
    if (proj.id.isEmpty()) return false;

    proj.local_path = norm;
    m_current       = proj;
    m_has_project   = true;

    // Ensure .studio/project.json is written and up to date
    QDir(norm).mkpath(".studio");
    QJsonObject json;
    json["id"]          = proj.id;
    json["name"]        = proj.name;
    json["version"]     = proj.version;
    json["description"] = proj.description;
    json["author"]      = proj.author;
    json["icon_path"]   = proj.icon_path;
    json["local_path"]  = proj.local_path;
    QFile jf(norm + ".studio/project.json");
    if (jf.open(QIODevice::WriteOnly)) {
        jf.write(QJsonDocument(json).toJson(QJsonDocument::Indented));
        jf.close();
    }

    // Clean up legacy out/ folder if present
    if (QDir(norm + "out/").exists()) {
        QDir(norm + "out/").removeRecursively();
    }

    // Load manifest
    load_vanilla_manifest(norm + ".studio/manifest.json");

    save_recent(proj);
    emit projectOpened(proj);
    emit statusMessage(QString("Project '%1' opened.").arg(proj.name), "info");
    return true;
}

void ProjectManager::close_project() {
    m_has_project = false;
    m_current     = ModProject{};
    m_vanilla_hashes.clear();
    emit projectClosed();
}

ModProject ProjectManager::load_properties_toml(const QString& path, const QString& local_path) {
    ModProject proj;
    proj.local_path = local_path;
    if (!proj.local_path.endsWith('/')) proj.local_path += '/';
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return proj;

    QString content = QString::fromUtf8(f.readAll());
    f.close();

    auto extract_val = [&](const QString& key) -> QString {
        QRegularExpression re(QString(R"raw(%1\s*=\s*"([^"]*)")raw").arg(key));
        auto m = re.match(content);
        if (m.hasMatch()) return m.captured(1).trimmed();
        return QString();
    };

    proj.id = extract_val("id");
    proj.name = extract_val("name");
    proj.version = extract_val("version");
    if (proj.version.isEmpty()) proj.version = "1.0";
    proj.author = extract_val("author");

    QRegularExpression desc_multi(R"raw(description\s*=\s*"""([\s\S]*?)""")raw");
    auto mm = desc_multi.match(content);
    if (mm.hasMatch()) {
        proj.description = mm.captured(1).trimmed();
    } else {
        proj.description = extract_val("description");
    }

    if (proj.id.isEmpty()) {
        proj.id = QFileInfo(proj.local_path).fileName();
    }
    if (proj.name.isEmpty()) proj.name = proj.id;

    if (QFile::exists(proj.local_path + "icon.png")) {
        proj.icon_path = proj.local_path + "icon.png";
    }

    return proj;
}

ModProject ProjectManager::load_project_json(const QString& path) {
    ModProject proj;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return proj;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) return proj;
    QJsonObject obj = doc.object();
    proj.id          = obj["id"].toString();
    proj.name        = obj["name"].toString();
    proj.version     = obj["version"].toString("1.0");
    proj.description = obj["description"].toString();
    proj.author      = obj["author"].toString();
    proj.icon_path   = obj["icon_path"].toString();
    proj.local_path  = obj["local_path"].toString();
    return proj;
}

QList<ModProject> ProjectManager::list_recent_projects() {
    QList<ModProject> result;
    QString base = projects_base_dir();
    QDir dir(base);
    for (const QString& sub : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QString p = base + "/" + sub;
        QString json_path = p + "/.studio/project.json";
        if (!QFile::exists(json_path)) json_path = p + "/project.json";
        if (QFile::exists(json_path)) {
            ModProject pr = load_project_json(json_path);
            if (!pr.id.isEmpty()) {
                result.append(pr);
                continue;
            }
        }
        // Fallback: check properties.toml
        QString toml_path = p + "/properties.toml";
        if (QFile::exists(toml_path)) {
            ModProject pr = load_properties_toml(toml_path, p + "/");
            if (!pr.id.isEmpty()) {
                result.append(pr);
            }
        }
    }
    return result;
}

void ProjectManager::save_recent(const ModProject& proj) {
    QString p = proj.local_path + ".studio/project.json";
    QFile jf(p);
    QJsonObject obj;
    if (jf.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(jf.readAll());
        jf.close();
        if (doc.isObject()) obj = doc.object();
    }
    obj["id"]           = proj.id;
    obj["name"]         = proj.name;
    obj["version"]      = proj.version;
    obj["description"]  = proj.description;
    obj["author"]       = proj.author;
    obj["icon_path"]    = proj.icon_path;
    obj["local_path"]   = proj.local_path;
    obj["last_opened"]  = QDateTime::currentDateTime().toString(Qt::ISODate);
    if (jf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        jf.write(QJsonDocument(obj).toJson());
        jf.close();
    }
}

ModProject ProjectManager::current_project() const {
    return m_current;
}

bool ProjectManager::has_project() const {
    return m_has_project;
}

bool ProjectManager::push_resource(const QString& local_file) {
    if (!m_has_project) {
        // Auto-detect project if the file is inside a project directory
        QDir dir = QFileInfo(local_file).dir();
        for (int i = 0; i < 5; ++i) {
            if (QFile::exists(dir.filePath(".studio/project.json")) ||
                QFile::exists(dir.filePath("project.json")) ||
                QFile::exists(dir.filePath("properties.toml"))) {
                open_project(dir.absolutePath());
                break;
            }
            if (!dir.cdUp()) break;
        }
    }
    if (!m_has_project) return false;
    if (!AdbManager::instance().is_device_connected()) return false;

    const QString clean_local = QDir::cleanPath(local_file);
    const QString file_name = QFileInfo(clean_local).fileName();

    QString remote_file;
    if (file_name == "properties.toml" || file_name == "icon.png") {
        remote_file = device_mod_path(m_current.id) + file_name;
    } else {
        QDir res_dir(m_current.local_path + "resources");
        QString rel = res_dir.relativeFilePath(local_file);
        if (rel.startsWith("..") || rel.isEmpty()) {
            rel = file_name;
        }
        remote_file = device_mod_path(m_current.id) + "resources/" + rel;
    }

    ensure_device_dir(QFileInfo(remote_file).path());
    return push_with_scoped_storage_fallback(local_file, remote_file);
}

bool ProjectManager::push_all_resources() {
    if (!m_has_project) return false;
    if (!AdbManager::instance().is_device_connected()) {
        emit statusMessage("Cannot sync: No ADB device connected.", "error");
        return false;
    }

    emit syncStarted();
    emit statusMessage("Starting Push All sync...", "info");
    bool all_ok = true;

    const QString dev_path = device_mod_path(m_current.id);

    // ── Step 1: Wipe the device mod's resources/ directory so stale files
    // from previous syncs cannot confuse the launcher.  The launcher falls
    // back to vanilla APK resources for any file NOT present in the mod dir,
    // so we only need to push files that are genuinely DIFFERENT from vanilla.
    // Removing first guarantees a clean slate every sync.
    {
        const QString rm_cmd = QString("rm -rf \"%1resources\"").arg(dev_path);
        QString rm_out;
        bool rm_ok = AdbManager::instance().shell(rm_cmd, &rm_out);
        if (!rm_ok || rm_out.contains("Permission denied")) {
            QString fallback_rm = QString("run-as net.kiwi.launcher rm -rf \"files/mods/%1/resources\"").arg(sanitize_id(m_current.id));
            AdbManager::instance().shell(fallback_rm, &rm_out);
        }
        emit statusMessage("Cleared device mod resources dir.", "info");
    }

    // ── Step 2: Re-create the resources/ directory on the device.
    ensure_device_dir(dev_path + "resources");

    // ── Step 3: Push properties.toml and icon.png directly from project root.
    push_with_scoped_storage_fallback(
        m_current.local_path + "properties.toml",
        dev_path + "properties.toml"
    );

    if (QFile::exists(m_current.local_path + "icon.png")) {
        push_with_scoped_storage_fallback(
            m_current.local_path + "icon.png",
            dev_path + "icon.png"
        );
    }

    // ── Step 4: Push ONLY modified/imported resources (not vanilla files).
    // The launcher falls back to the vanilla APK for any file absent from the
    // mod dir, so pushing unchanged vanilla files wastes bandwidth and time.
    QString res_dir_str = m_current.local_path + "resources";
    QDir res_dir(res_dir_str);
    QDirIterator it(res_dir_str, QDir::Files, QDirIterator::Subdirectories);

    int count = 0;
    while (it.hasNext()) {
        it.next();
        const QString file_path = it.filePath();
        if (is_file_modified(file_path)) {
            bool ok = push_resource(file_path);
            if (!ok) all_ok = false;
            ++count;
        }
    }

    emit syncFinished(all_ok);
    emit statusMessage(QString("Sync complete: pushed %1 modified file(s).").arg(count), all_ok ? "success" : "warning");
    return all_ok;
}

bool ProjectManager::export_mod_zip(const QString& dest_zip_path) {
    if (!m_has_project) return false;

    // Structure of zip:
    // properties.toml (at root)
    // icon.png (optional, at root)
    // resources/... (only modified/added files)
    QString staging = m_current.local_path + ".studio/staging_zip";
    QDir(staging).removeRecursively();
    QDir().mkpath(staging);

    // 1. Copy properties.toml
    if (QFile::exists(m_current.local_path + "properties.toml")) {
        QFile::copy(m_current.local_path + "properties.toml", staging + "/properties.toml");
    }

    // 2. Copy icon.png if exists
    if (QFile::exists(m_current.local_path + "icon.png")) {
        QFile::copy(m_current.local_path + "icon.png", staging + "/icon.png");
    }

    // 3. Copy modified resources into staging/resources/...
    QDir res_dir(m_current.local_path + "resources");
    QDirIterator it(m_current.local_path + "resources", QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        QString f = it.filePath();
        if (is_file_modified(f)) {
            QString rel = res_dir.relativeFilePath(f);
            QString dest = staging + "/resources/" + rel;
            QDir().mkpath(QFileInfo(dest).path());
            QFile::copy(f, dest);
        }
    }

    QProcess proc;
    proc.setWorkingDirectory(staging);
    proc.start("zip", {"-r", dest_zip_path, "."});
    bool ok = proc.waitForFinished(60000) && proc.exitCode() == 0;

    QDir(staging).removeRecursively();

    if (!ok) {
        emit statusMessage("Failed to export mod as zip.", "error");
        return false;
    }

    emit statusMessage(QString("Mod exported successfully to %1").arg(dest_zip_path), "success");
    return true;
}

bool ProjectManager::update_project_metadata(const ModProject& updated) {
    if (!m_has_project) return false;
    m_current.name = updated.name;
    m_current.version = updated.version;
    m_current.author = updated.author;
    m_current.description = updated.description;
    m_current.icon_path = updated.icon_path;

    if (!write_properties_toml(m_current)) return false;

    // Synchronize .studio/project.json
    QJsonObject json;
    json["id"]          = m_current.id;
    json["name"]        = m_current.name;
    json["version"]     = m_current.version;
    json["description"] = m_current.description;
    json["author"]      = m_current.author;
    json["icon_path"]   = m_current.icon_path;
    json["local_path"]  = m_current.local_path;
    QDir(m_current.local_path).mkpath(".studio");
    QFile jf(m_current.local_path + ".studio/project.json");
    if (jf.open(QIODevice::WriteOnly)) {
        jf.write(QJsonDocument(json).toJson(QJsonDocument::Indented));
        jf.close();
    }

    // Push properties.toml and icon.png
    QString dev_path = device_mod_path(m_current.id);
    ensure_device_dir(dev_path);
    bool pushed_toml = push_with_scoped_storage_fallback(
        m_current.local_path + "properties.toml",
        dev_path + "properties.toml"
    );
    bool pushed_icon = true;
    if (QFile::exists(m_current.local_path + "icon.png")) {
        pushed_icon = push_with_scoped_storage_fallback(
            m_current.local_path + "icon.png",
            dev_path + "icon.png"
        );
    }

    save_recent(m_current);
    emit projectOpened(m_current);
    if (AdbManager::instance().is_device_connected()) {
        emit statusMessage(pushed_toml ? "Metadata saved and pushed to device (/Android/data)." : "Metadata saved locally; push failed.", pushed_toml ? "success" : "warning");
    } else {
        emit statusMessage("Project structure saved locally (connect device to push).", "info");
    }
    return true;
}

QStringList ProjectManager::list_device_mod_ids() {
    QStringList list;
    if (!AdbManager::instance().is_device_connected()) return list;
    QString out;
    if (AdbManager::instance().shell("ls -1 /sdcard/Android/data/net.kiwi.launcher/files/mods/", &out)) {
        for (const QString& line : out.split('\n', Qt::SkipEmptyParts)) {
            QString s = line.trimmed();
            if (!s.isEmpty() && s != "." && s != ".." && !s.contains("No such file") && !s.contains("Permission denied")) {
                list.append(s);
            }
        }
    }
    return list;
}

bool ProjectManager::delete_mod(const QString& mod_id_or_path, bool delete_from_local, bool delete_from_device, bool preserve_saves, QString* out_error) {
    QString mod_id;
    QString local_path;

    if (QDir(mod_id_or_path).exists()) {
        local_path = QDir::cleanPath(mod_id_or_path);
        QString json_path = local_path + "/.studio/project.json";
        if (!QFile::exists(json_path)) json_path = local_path + "/project.json";
        if (QFile::exists(json_path)) {
            ModProject p = load_project_json(json_path);
            mod_id = p.id;
        } else {
            mod_id = QFileInfo(local_path).fileName();
        }
    } else {
        mod_id = sanitize_id(mod_id_or_path);
        local_path = projects_base_dir() + "/" + mod_id;
        if (!QDir(local_path).exists()) {
            local_path.clear();
        }
    }

    if (m_has_project && (m_current.id == mod_id || (!local_path.isEmpty() && m_current.local_path.startsWith(local_path)))) {
        mod_id = m_current.id;
        if (local_path.isEmpty()) local_path = m_current.local_path;
        close_project();
    }

    if (mod_id.isEmpty()) {
        if (out_error) *out_error = "Could not identify mod ID to delete.";
        return false;
    }

    bool success = true;

    // 1. Delete from Android device (/sdcard/Android/data/net.kiwi.launcher/files/mods/<id>/)
    if (delete_from_device) {
        if (AdbManager::instance().is_device_connected()) {
            QString dev_path = device_mod_path(mod_id);
            QString cmd;
            if (preserve_saves) {
                // Remove mod resources, manifest, and assets while keeping saves/ and data/
                cmd = QString("rm -rf \"%1/resources\" \"%1/properties.toml\" \"%1/icon.png\" \"%1/classes.dex\" \"%1/.studio\"").arg(dev_path);
            } else {
                cmd = QString("rm -rf \"%1\"").arg(dev_path);
            }
            QString out;
            bool ok = AdbManager::instance().shell(cmd, &out);

            // Fallback via run-as net.kiwi.launcher if shell direct deletion failed
            if (!ok || out.contains("Permission denied")) {
                QString fallback_cmd;
                if (preserve_saves) {
                    fallback_cmd = QString("run-as net.kiwi.launcher rm -rf \"files/mods/%1/resources\" \"files/mods/%1/properties.toml\" \"files/mods/%1/icon.png\"").arg(mod_id);
                } else {
                    fallback_cmd = QString("run-as net.kiwi.launcher rm -rf \"files/mods/%1\"").arg(mod_id);
                }
                AdbManager::instance().shell(fallback_cmd, &out);
            }

            emit statusMessage(QString("Deleted mod '%1' from Android device (/Android/data/net.kiwi.launcher/files/mods/%1)").arg(mod_id), "success");
        } else {
            emit statusMessage("Device not connected: skipped Android /Android/data deletion.", "warning");
        }
    }

    // 2. Delete local project files
    if (delete_from_local && !local_path.isEmpty() && QDir(local_path).exists()) {
        QDir d(local_path);
        if (!d.removeRecursively()) {
            if (out_error) *out_error = QString("Failed to remove local project folder: %1").arg(local_path);
            success = false;
        } else {
            emit statusMessage(QString("Deleted local mod project folder '%1'").arg(local_path), "success");
        }
    }

    return success;
}
