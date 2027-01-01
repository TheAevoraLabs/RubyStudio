// ============================================================================
// main_mobile.cpp — Entry Point for Ruby GG Mobile (Android Edition, Qt Quick)
// ============================================================================

#include <QGuiApplication>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickStyle>
#include <string>

#include "ruby_file_model.h"
#include "ruby_texture_provider.h"
#include "ruby_highlighter_bridge.h"
#include "ruby_quick_viewport.h"
#include "ruby_recaver_viewport.h"
#include "ruby_audio_bridge.h"
#include "ruby_tools_bridge.h"
#include "ruby_settings_bridge.h"
#include "scene_orientation.h"
#include "ruby/core/project/ruby_project.h"

#include <QSettings>
#include <QVersionNumber>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#ifdef CAVER_VULKAN
#include <QVulkanInstance>
#include <QVulkanFunctions>
#endif

#if __has_include("RubyTouchShellBuildIdentity.h")
#include "RubyTouchShellBuildIdentity.h"
#endif

#if defined(Q_OS_ANDROID)
#include <QJniObject>
#endif

// Defined for libswcore asset paths
std::string g_instance_assets_dir = "assets";

namespace {
constexpr const char* kBackendKey = "ruby_mobile/viewport_backend";
constexpr const char* kVulkanBootPendingKey = "ruby_mobile/vulkan_boot_pending";
constexpr const char* kVulkanLastErrorKey = "ruby_mobile/vulkan_last_error";

void recordStartupError(const QString& msg) {
    qWarning("Ruby Touch startup: %s", qUtf8Printable(msg));
    QSettings s;
    s.setValue(QLatin1String(kVulkanLastErrorKey), msg);
    s.sync();
}

#ifdef CAVER_VULKAN
bool initPersistentVulkanInstance(QVulkanInstance& instance, QString* outError) {
    instance.setApiVersion(QVersionNumber(1, 0));
    if (!instance.create()) {
        if (outError) {
            *outError = QStringLiteral("QVulkanInstance::create() failed (err=%1)").arg(int(instance.errorCode()));
        }
        return false;
    }
    auto* funcs = instance.functions();
    if (!funcs) {
        if (outError) *outError = QStringLiteral("Vulkan instance functions unavailable.");
        instance.destroy();
        return false;
    }
    uint32_t gpuCount = 0;
    const VkResult res = funcs->vkEnumeratePhysicalDevices(instance.vkInstance(), &gpuCount, nullptr);
    if (res != VK_SUCCESS || gpuCount == 0) {
        if (outError) {
            *outError = QStringLiteral("No Vulkan physical device found (res=%1, count=%2)")
                            .arg(int(res)).arg(gpuCount);
        }
        instance.destroy();
        return false;
    }
    qInfo("Ruby Touch: persistent QVulkanInstance ready (%u physical device(s), api=%s).",
          gpuCount, qUtf8Printable(instance.apiVersion().toString()));
    return true;
}
#endif
} // namespace

int main(int argc, char* argv[]) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

#if defined(Q_OS_ANDROID)
    if (!qEnvironmentVariableIsSet("QSG_RENDER_LOOP"))
        qputenv("QSG_RENDER_LOOP", "threaded");
    qputenv("CAVER_PREFER_PNG", "1");
#endif

    QGuiApplication app(argc, argv);
    app.setApplicationName("Ruby Touch");
    app.setOrganizationName("Aevora");

#ifdef RUBYTOUCHSHELL_BUILD_IDENTITY
    qInfo("%s", RUBYTOUCHSHELL_RUNTIME_BANNER);
    qInfo("Shell: %s", RUBYTOUCHSHELL_BUILD_IDENTITY);
    qInfo("Engine: %s", RUBY_CAVER_BUILD_IDENTITY);
    qInfo("Viewport backend default: %s", RUBY_TOUCH_VIEWPORT_BACKEND_STR);
#endif

    // Enable Material 3 Style
    QQuickStyle::setStyle("Material");

    // Determine requested viewport backend (env override > persisted setting > "legacy").
    QSettings settings;
    const QString envBackend = qEnvironmentVariable("RUBY_VIEWPORT_BACKEND").trimmed().toLower();
    QString savedBackend = settings.value(QLatin1String(kBackendKey),
                                          QStringLiteral("legacy")).toString().trimmed().toLower();

    // Crash-safe boot guard: if a previous Vulkan launch stalled or crashed
    // before presenting its first frame, automatically recover to Legacy GLES
    // so the app can never get stuck in a Vulkan bootloop.
    if (envBackend.isEmpty() && savedBackend == QLatin1String("recaver") &&
        settings.value(QLatin1String(kVulkanBootPendingKey), false).toBool()) {
        recordStartupError(QStringLiteral(
            "Previous ReCaver Vulkan launch did not finish starting; auto-recovered to Legacy GLES."));
        savedBackend = QStringLiteral("legacy");
        settings.setValue(QLatin1String(kBackendKey), QStringLiteral("legacy"));
        settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
        settings.sync();
    }

    const QString requestedBackend = !envBackend.isEmpty() ? envBackend : savedBackend;

    QString activeBackend = QStringLiteral("legacy");
    QString activeGraphicsApi = QStringLiteral("OpenGL ES");
    bool vulkanSupported = false;
    bool vulkanBootGuardActive = false;

#ifdef CAVER_VULKAN
    QVulkanInstance persistentVulkan;
#endif

    if (requestedBackend == QLatin1String("recaver")) {
        activeBackend = QStringLiteral("recaver");
#ifdef CAVER_VULKAN
        QString vkErr;
        if (initPersistentVulkanInstance(persistentVulkan, &vkErr)) {
            vulkanSupported = true;
            vulkanBootGuardActive = true;
            settings.setValue(QLatin1String(kVulkanBootPendingKey), true);
            settings.setValue(QLatin1String(kVulkanLastErrorKey), QString());
            settings.sync();
            QQuickWindow::setGraphicsApi(QSGRendererInterface::Vulkan);
            activeGraphicsApi = QStringLiteral("Vulkan");
        } else {
            recordStartupError(vkErr + QStringLiteral("; falling back to OpenGL ES."));
            settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
            settings.sync();
            QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
            activeGraphicsApi = QStringLiteral("OpenGL ES");
        }
#else
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
#endif
    } else {
        settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
        settings.sync();
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    }

    qInfo("Ruby Touch active viewport backend: %s (%s)",
          qUtf8Printable(activeBackend), qUtf8Printable(activeGraphicsApi));

    // Register C++ Quick types
    qmlRegisterType<ruby::android::RubyQuickViewport>("Ruby", 1, 0, "RubyQuickViewport");
    qmlRegisterType<ruby::android::RubyRecaverViewport>("Ruby", 1, 0, "RubyRecaverViewport");
    qmlRegisterType<ruby::android::RubyHighlighterBridge>("Ruby", 1, 0, "RubyHighlighterBridge");
    qmlRegisterType<ruby::android::RubyAudioBridge>("Ruby", 1, 0, "RubyAudioBridge");

    QQmlApplicationEngine engine;

    // Instantiate bridges
    ruby::android::RubyFileModel fileModel;
    ruby::android::RubyTextureBridge textureBridge;
    ruby::android::RubyCodeBridge codeBridge;
    ruby::android::RubyToolsBridge toolsBridge;
    ruby::android::RubySettingsBridge settingsBridge;
    settingsBridge.setRuntimeInfo(activeBackend, activeGraphicsApi, vulkanSupported);
    ruby::android::RubyAudioBridge audioBridge;
    // Runtime screen-orientation policy: the landscape-only scene editor asks
    // this to hold the activity in landscape and to hand portrait back on exit.
    ruby::android::SceneOrientation screenOrientation;

    // Register custom image provider for PVR / TEX textures
    auto* textureProvider = new ruby::android::RubyTextureProvider();
    textureProvider->setBridge(&textureBridge);
    engine.addImageProvider(QStringLiteral("ruby_pvr"), textureProvider);

    engine.rootContext()->setContextProperty("rubyFileModel", &fileModel);
    engine.rootContext()->setContextProperty("textureBridge", &textureBridge);
    engine.rootContext()->setContextProperty("codeBridge", &codeBridge);
    engine.rootContext()->setContextProperty("toolsBridge", &toolsBridge);
    engine.rootContext()->setContextProperty("rubyToolsBridge", &toolsBridge);
    engine.rootContext()->setContextProperty("settingsBridge", &settingsBridge);
    engine.rootContext()->setContextProperty("rubySettings", &settingsBridge);
    engine.rootContext()->setContextProperty("audioBridge", &audioBridge);
    engine.rootContext()->setContextProperty("screenOrientation", &screenOrientation);
    engine.rootContext()->setContextProperty("androidContext", &screenOrientation);
    engine.rootContext()->setContextProperty("rubyProject", &ruby::core::RubyProject::instance());

    engine.addImportPath(QStringLiteral("assets:/qml"));
    engine.addImportPath(QStringLiteral("assets:/--bundled-resources--/qml"));
    engine.addImportPath(QStringLiteral("qrc:/"));

    const QUrl url(QStringLiteral("qrc:/qml/Main.qml"));
#if defined(Q_OS_ANDROID)
    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
                     &app, [](const QList<QQmlError>& warnings) {
        for (const auto& w : warnings) {
            qWarning("QML: %s", qUtf8Printable(w.toString()));
        }
    });
#endif
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url, &app, &vulkanBootGuardActive, activeGraphicsApi
#ifdef CAVER_VULKAN
                            , &persistentVulkan
#endif
                     ](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
            qCritical("Ruby Touch: failed to load root QML %s", qUtf8Printable(objUrl.toString()));
            QCoreApplication::exit(-1);
        } else if (obj && url == objUrl) {
            if (auto* win = qobject_cast<QQuickWindow*>(obj)) {
#ifdef CAVER_VULKAN
                if (activeGraphicsApi == QLatin1String("Vulkan") && persistentVulkan.isValid()) {
                    win->setVulkanInstance(&persistentVulkan);
                    qInfo("Ruby Touch: attached persistent QVulkanInstance to root QQuickWindow.");
                }
#endif
                QObject::connect(win, &QQuickWindow::sceneGraphError, &app,
                                 [](QQuickWindow::SceneGraphError err, const QString& msg) {
                    recordStartupError(QStringLiteral("SceneGraphError(%1): %2").arg(int(err)).arg(msg));
                });
                QObject::connect(win, &QQuickWindow::frameSwapped, &app, [&vulkanBootGuardActive]() {
                    if (vulkanBootGuardActive) {
                        vulkanBootGuardActive = false;
                        QSettings s;
                        s.setValue(QLatin1String(kVulkanBootPendingKey), false);
                        s.sync();
                        qInfo("Ruby Touch: first Vulkan frame swapped; boot guard cleared.");
                    }
                }, Qt::QueuedConnection);
                if (!win->isVisible())
                    win->show();
            }
#if defined(Q_OS_ANDROID)
            // Signal to Java that Qt/QML is loaded so the splash screen smoothly fades out
            QJniObject::callStaticMethod<void>(
                "in/aevora/ruby/RubyActivity",
                "onNativeInitialized",
                "()V"
            );
#endif
        }
    }, Qt::DirectConnection);

    engine.load(url);

    return app.exec();
}
