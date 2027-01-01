#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QtGlobal>

#if __has_include("RubyTouchShellBuildIdentity.h")
#include "RubyTouchShellBuildIdentity.h"
#endif

namespace ruby::android {

// Shared QSettings keys for the Zypher "look" (hat/top style + tuning). Both
// editors — the settings bridge (studio style GUI) and the viewport (live mesh
// edit) — read and write these, so a look picked in either one is the same
// look in the other instead of two divergent per-widget states.
namespace zypher_look {
inline const char kHatStyle[]  = "ruby_mobile/zypher_hat";
inline const char kTopStyle[]  = "ruby_mobile/zypher_top";
inline const char kFrequency[] = "ruby_mobile/zypher_freq";
inline const char kDepth[]     = "ruby_mobile/zypher_depth";
inline const char kMinColl[]   = "ruby_mobile/zypher_mincoll";
// Defaults mirror RubyQuickViewport's members (Vanilla / Flat / 6 / 14 / 8),
// so an untouched editor emits identical geometry wherever it is read from.
inline const char kDefaultHatStyle[] = "vanilla";
inline const char kDefaultTopStyle[] = "plain";
inline constexpr double kDefaultFrequency = 6.0;
inline constexpr double kDefaultDepth     = 14.0;
inline constexpr double kDefaultMinColl   = 8.0;
} // namespace zypher_look

class RubySettingsBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString userName READ userName WRITE setUserName NOTIFY userNameChanged)
    Q_PROPERTY(QString userTitle READ userTitle WRITE setUserTitle NOTIFY userTitleChanged)
    Q_PROPERTY(QString avatarImage READ avatarImage WRITE setAvatarImage NOTIFY avatarImageChanged)
    Q_PROPERTY(bool showGrid READ showGrid WRITE setShowGrid NOTIFY showGridChanged)
    Q_PROPERTY(bool msaaEnabled READ msaaEnabled WRITE setMsaaEnabled NOTIFY msaaEnabledChanged)
    Q_PROPERTY(bool wireframeMode READ wireframeMode WRITE setWireframeMode NOTIFY wireframeModeChanged)
    Q_PROPERTY(bool snapCamera READ snapCamera WRITE setSnapCamera NOTIFY snapCameraChanged)
    Q_PROPERTY(bool autoCompileProtobuf READ autoCompileProtobuf WRITE setAutoCompileProtobuf NOTIFY autoCompileProtobufChanged)
    Q_PROPERTY(bool flipUvOnExport READ flipUvOnExport WRITE setFlipUvOnExport NOTIFY flipUvOnExportChanged)
    Q_PROPERTY(bool lineNumbers READ lineNumbers WRITE setLineNumbers NOTIFY lineNumbersChanged)
    Q_PROPERTY(bool syntaxHighlighting READ syntaxHighlighting WRITE setSyntaxHighlighting NOTIFY syntaxHighlightingChanged)
    Q_PROPERTY(bool hapticsEnabled READ hapticsEnabled WRITE setHapticsEnabled NOTIFY hapticsEnabledChanged)
    Q_PROPERTY(bool holdToSelect READ holdToSelect WRITE setHoldToSelect NOTIFY holdToSelectChanged)
    // Ground-mesh generator choice for BOTH mesh editors (the in-scene editor
    // and the Ground Mesh Studio). Persisted, and pushed into boulderx straight
    // away, so the picker changes the next regenerated mesh rather than the
    // next launch. Values are the stable ids "boulder", "boulderx" (Zenith)
    // and "zypher"; the default is "zypher" (Gen 3).
    Q_PROPERTY(QString groundGenerator READ groundGenerator WRITE setGroundGenerator
                   NOTIFY groundGeneratorChanged)
    Q_PROPERTY(QString runtimePlugin READ runtimePlugin WRITE setRuntimePlugin NOTIFY runtimePluginChanged)
    Q_PROPERTY(QString themeId READ themeId WRITE setThemeId NOTIFY themeIdChanged)
    Q_PROPERTY(int nameDatabaseCount READ nameDatabaseCount CONSTANT)
    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString shellBuildIdentity READ shellBuildIdentity CONSTANT)
    Q_PROPERTY(QString engineBuildIdentity READ engineBuildIdentity CONSTANT)
    Q_PROPERTY(QString runtimeBanner READ runtimeBanner CONSTANT)
    Q_PROPERTY(QString editionString READ editionString CONSTANT)
    Q_PROPERTY(QString viewportBackend READ viewportBackend WRITE setViewportBackend NOTIFY viewportBackendChanged)
    Q_PROPERTY(QString activeViewportBackend READ activeViewportBackend CONSTANT)
    Q_PROPERTY(QString activeGraphicsApi READ activeGraphicsApi CONSTANT)
    Q_PROPERTY(bool vulkanSupported READ vulkanSupported CONSTANT)
    Q_PROPERTY(QString vulkanCapabilityStatus READ vulkanCapabilityStatus NOTIFY vulkanStatusChanged)
    Q_PROPERTY(QString vulkanLastProbeResult READ vulkanLastProbeResult NOTIFY vulkanStatusChanged)
    Q_PROPERTY(QString vulkanLastGpu READ vulkanLastGpu NOTIFY vulkanStatusChanged)
    Q_PROPERTY(bool vulkanAutoRecovered READ vulkanAutoRecovered CONSTANT)
    Q_PROPERTY(bool vulkanBootPending READ vulkanBootPending NOTIFY vulkanStatusChanged)
    Q_PROPERTY(bool vulkanHasPrevTrace READ vulkanHasPrevTrace NOTIFY vulkanStatusChanged)
    Q_PROPERTY(QString vulkanRenderLoop READ vulkanRenderLoop NOTIFY vulkanStatusChanged)
    Q_PROPERTY(QString vulkanLastError READ vulkanLastError NOTIFY vulkanStatusChanged)
    Q_PROPERTY(int lightingMode READ lightingMode WRITE setLightingMode NOTIFY lightingModeChanged)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    // Provenance shown on the About card.  Kept here rather than hard-coded in
    // QML so the desktop and mobile About panels cannot drift apart.
    Q_PROPERTY(QString copyrightHolder READ copyrightHolder CONSTANT)
    Q_PROPERTY(QString licenseName READ licenseName CONSTANT)
    Q_PROPERTY(QString licenseUrl READ licenseUrl CONSTANT)
    Q_PROPERTY(QString vendorName READ vendorName CONSTANT)
    Q_PROPERTY(QVariantList customMeshPresets READ customMeshPresets NOTIFY customMeshPresetsChanged)

public:
    explicit RubySettingsBridge(QObject* parent = nullptr);

    QString userName() const;
    void setUserName(const QString& name);

    QString userTitle() const;
    void setUserTitle(const QString& title);

    QString avatarImage() const;
    void setAvatarImage(const QString& path);

    bool showGrid() const;
    void setShowGrid(bool val);

    bool msaaEnabled() const;
    void setMsaaEnabled(bool val);

    bool wireframeMode() const;
    void setWireframeMode(bool val);

    bool snapCamera() const;
    void setSnapCamera(bool val);

    bool autoCompileProtobuf() const;
    void setAutoCompileProtobuf(bool val);

    bool flipUvOnExport() const;
    void setFlipUvOnExport(bool val);

    bool lineNumbers() const;
    void setLineNumbers(bool val);

    bool syntaxHighlighting() const;
    void setSyntaxHighlighting(bool val);

    int editorFontSize() const;
    void setEditorFontSize(int size);

    bool hapticsEnabled() const;
    void setHapticsEnabled(bool val);

    bool holdToSelect() const;
    void setHoldToSelect(bool val);

    QString groundGenerator() const;
    void setGroundGenerator(const QString& id);

    QString runtimePlugin() const;
    void setRuntimePlugin(const QString& id);

    QString themeId() const;
    void setThemeId(const QString& id);

    int nameDatabaseCount() const;
    QString appName() const { return QStringLiteral("Ruby Touch"); }
#ifdef RUBYTOUCHSHELL_VERSION_STR
    QString appVersion() const { return QStringLiteral(RUBYTOUCHSHELL_VERSION_STR); }
#elif defined(RUBY_BUILD_VERSION)
    QString appVersion() const { return QStringLiteral(RUBY_BUILD_VERSION); }
#else
    QString appVersion() const { return QStringLiteral("2.0beta"); }
#endif
#ifdef RUBYTOUCHSHELL_BUILD_IDENTITY
    QString shellBuildIdentity() const { return QStringLiteral(RUBYTOUCHSHELL_BUILD_IDENTITY); }
    QString engineBuildIdentity() const { return QStringLiteral(RUBY_CAVER_BUILD_IDENTITY); }
    QString runtimeBanner() const { return QStringLiteral(RUBYTOUCHSHELL_RUNTIME_BANNER); }
    QString editionString() const { return QStringLiteral(RUBYTOUCHSHELL_EDITION_STR); }
#else
    QString shellBuildIdentity() const { return QString(); }
    QString engineBuildIdentity() const { return QString(); }
    QString runtimeBanner() const { return QStringLiteral("RubyTouchShell, Powered by Aevora's ReCaver RUNTIME"); }
    QString editionString() const { return QStringLiteral("ReCaver edition RUBY TOUCH"); }
#endif
    QString viewportBackend() const;
    void setViewportBackend(const QString& id);
    QString activeViewportBackend() const { return m_activeViewportBackend; }
    QString activeGraphicsApi() const { return m_activeGraphicsApi; }
    bool vulkanSupported() const { return m_vulkanSupported; }
    QString vulkanCapabilityStatus() const;
    QString vulkanLastProbeResult() const;
    QString vulkanLastGpu() const;
    bool vulkanAutoRecovered() const { return m_vulkanAutoRecovered; }
    bool vulkanBootPending() const;
    bool vulkanHasPrevTrace() const;
    QString vulkanRenderLoop() const;
    QString vulkanLastError() const;
    int lightingMode() const;
    void setLightingMode(int mode);
    void setRuntimeInfo(const QString& activeBackend,
                        const QString& graphicsApi,
                        bool vulkanProbedOk,
                        bool autoRecovered = false);
    QString qtVersion() const { return QStringLiteral(QT_VERSION_STR); }

    QString copyrightHolder() const { return QStringLiteral("MrSinup"); }
    QString licenseName() const { return QStringLiteral("GNU General Public License v3.0"); }
    QString licenseUrl() const { return QStringLiteral("https://www.gnu.org/licenses/gpl-3.0.html"); }
    QString vendorName() const { return QStringLiteral("Aevora Labs"); }

    // ── Zypher look (shared style GUI state) ─────────────────────────────
    // Same call shape as RubyQuickViewport so MeshStyleBar can take EITHER
    // object as its `host` without knowing which editor it was embedded in.
    Q_INVOKABLE bool zypherActive() const;
    Q_INVOKABLE QVariantMap getZypherLook() const;
    Q_INVOKABLE void setZypherLook(const QString& hatStyle, const QString& topStyle,
                                   float frequency, float depth, float minCollisionRadius);

    Q_INVOKABLE QString randomizeUserName();
    Q_INVOKABLE QString getRandomName() const;
    Q_INVOKABLE QStringList getPresetNames() const;
    Q_INVOKABLE QString randomizeAvatarImage();
    Q_INVOKABLE QStringList getPresetAvatars() const;
    Q_INVOKABLE void resetToDefaults();

    QVariantList customMeshPresets() const;
    Q_INVOKABLE void saveCustomMeshPreset(const QString& name, const QString& topTex, const QString& groundTex);
    Q_INVOKABLE void deleteCustomMeshPreset(int index);

    // ── Diagnostics / Last 5 Minutes Logs ─────────────────────────────────
    Q_INVOKABLE void shareLastFiveMinutesLog();
    Q_INVOKABLE bool copyLastFiveMinutesLog();
    Q_INVOKABLE QString saveLastFiveMinutesLog();
    Q_INVOKABLE int logEntryCount() const;
    Q_INVOKABLE void retryVulkan();
    Q_INVOKABLE void retryVulkanWithLoop(const QString& loopMode);

signals:
    void userNameChanged(const QString& name);
    void userTitleChanged(const QString& title);
    void avatarImageChanged(const QString& path);
    void showGridChanged(bool val);
    void msaaEnabledChanged(bool val);
    void wireframeModeChanged(bool val);
    void snapCameraChanged(bool val);
    void autoCompileProtobufChanged(bool val);
    void flipUvOnExportChanged(bool val);
    void lineNumbersChanged(bool val);
    void syntaxHighlightingChanged(bool val);
    void editorFontSizeChanged(int size);
    void hapticsEnabledChanged(bool val);
    void holdToSelectChanged(bool val);
    void groundGeneratorChanged(const QString& id);
    void runtimePluginChanged(const QString& id);
    void viewportBackendChanged(const QString& id);
    void vulkanStatusChanged();
    void lightingModeChanged(int mode);
    void themeIdChanged(const QString& id);
    void customMeshPresetsChanged();

private:
    QString m_activeViewportBackend = QStringLiteral("legacy");
    QString m_activeGraphicsApi = QStringLiteral("OpenGL ES");
    bool m_vulkanSupported = false;
    bool m_vulkanAutoRecovered = false;
};

} // namespace ruby::android
