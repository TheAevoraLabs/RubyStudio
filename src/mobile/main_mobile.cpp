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
bool probeVulkanDeviceAvailable() {
#ifdef CAVER_VULKAN
    QVulkanInstance probe;
    if (!probe.create()) {
        qWarning("Ruby Touch: QVulkanInstance::create() failed; falling back to OpenGL ES.");
        return false;
    }
    auto* funcs = probe.functions();
    if (!funcs) {
        qWarning("Ruby Touch: Vulkan functions unavailable; falling back to OpenGL ES.");
        return false;
    }
    uint32_t gpuCount = 0;
    const VkResult res = funcs->vkEnumeratePhysicalDevices(probe.vkInstance(), &gpuCount, nullptr);
    if (res != VK_SUCCESS || gpuCount == 0) {
        qWarning("Ruby Touch: no Vulkan physical device found (res=%d, count=%u); falling back to OpenGL ES.",
                 int(res), gpuCount);
        return false;
    }
    qInfo("Ruby Touch: Vulkan device probe succeeded (%u physical device(s)).", gpuCount);
    return true;
#else
    return false;
#endif
}
} // namespace

int main(int argc, char* argv[]) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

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
    const QString savedBackend = settings.value(QStringLiteral("ruby_mobile/viewport_backend"),
                                                QStringLiteral("legacy")).toString().trimmed().toLower();
    const QString requestedBackend = !envBackend.isEmpty() ? envBackend : savedBackend;

    QString activeBackend = QStringLiteral("legacy");
    QString activeGraphicsApi = QStringLiteral("OpenGL ES");
    bool vulkanSupported = false;

    if (requestedBackend == QLatin1String("recaver")) {
        activeBackend = QStringLiteral("recaver");
        vulkanSupported = probeVulkanDeviceAvailable();
        if (vulkanSupported) {
            QQuickWindow::setGraphicsApi(QSGRendererInterface::Vulkan);
            activeGraphicsApi = QStringLiteral("Vulkan");
        } else {
            QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
            activeGraphicsApi = QStringLiteral("OpenGL ES");
        }
    } else {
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
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
            qCritical("Ruby Touch: failed to load root QML %s", qUtf8Printable(objUrl.toString()));
            QCoreApplication::exit(-1);
        } else if (obj && url == objUrl) {
#if defined(Q_OS_ANDROID)
            // Signal to Java that Qt/QML is loaded so the splash screen smoothly fades out
            QJniObject::callStaticMethod<void>(
                "in/aevora/ruby/RubyActivity",
                "onNativeInitialized",
                "()V"
            );
#endif
        }
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
