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
#include "ruby_log_recorder.h"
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
#include <QLoggingCategory>
#include <QTimer>
#include <atomic>
#ifdef CAVER_VULKAN
#include <QVulkanInstance>
#include <QVulkanFunctions>
#include <vector>
#endif

#if __has_include("RubyTouchShellBuildIdentity.h")
#include "RubyTouchShellBuildIdentity.h"
#endif

#if defined(Q_OS_ANDROID)
#include <QJniObject>
#include <android/api-level.h>
#endif

// Defined for libswcore asset paths
std::string g_instance_assets_dir = "assets";

namespace {
constexpr const char* kBackendKey = "ruby_mobile/viewport_backend";
constexpr const char* kVulkanBootPendingKey = "ruby_mobile/vulkan_boot_pending";
constexpr const char* kVulkanLastErrorKey = "ruby_mobile/vulkan_last_error";
constexpr const char* kVulkanCapabilityStatusKey = "ruby_mobile/vulkan_capability_status";
constexpr const char* kVulkanLastProbeResultKey = "ruby_mobile/vulkan_last_probe_result";
constexpr const char* kVulkanLastGpuKey = "ruby_mobile/vulkan_last_gpu";
constexpr const char* kVulkanRenderLoopKey = "ruby_mobile/vulkan_render_loop";

void recordStartupError(const QString& msg) {
    qWarning("[VK-BOOT] %s", qUtf8Printable(msg));
    ruby::android::logs::setHeaderContext(QStringLiteral("lastStartupError"), msg);
    QSettings s;
    s.setValue(QLatin1String(kVulkanLastErrorKey), msg);
    s.sync();
}

void recordVulkanProbeResult(bool supported, const QString& summary, const QString& gpu0 = {}) {
    QSettings s;
    s.setValue(QLatin1String(kVulkanCapabilityStatusKey),
               supported ? QStringLiteral("supported") : QStringLiteral("unsupported"));
    s.setValue(QLatin1String(kVulkanLastProbeResultKey), summary);
    if (!gpu0.isEmpty()) {
        s.setValue(QLatin1String(kVulkanLastGpuKey), gpu0);
    }
    s.sync();
    ruby::android::logs::setHeaderContext(
        QStringLiteral("vulkanCapabilityStatus"),
        supported ? QStringLiteral("supported") : QStringLiteral("unsupported"));
    ruby::android::logs::setHeaderContext(QStringLiteral("vulkanLastProbeResult"), summary);
    if (!gpu0.isEmpty()) {
        ruby::android::logs::setHeaderContext(QStringLiteral("gpu0"), gpu0);
    }
}

#ifdef CAVER_VULKAN
bool initPersistentVulkanInstance(QVulkanInstance& instance, QString* outError, QString* outGpu0) {
    const QVersionNumber supportedApi = instance.supportedApiVersion();
    const auto supportedLayers = instance.supportedLayers();
    const auto supportedExts = instance.supportedExtensions();

    qInfo("[VK-BOOT] supportedApiVersion=%s layers=%d extensions=%d",
          qUtf8Printable(supportedApi.toString()),
          int(supportedLayers.size()),
          int(supportedExts.size()));

    QStringList extNames;
    bool hasProps2 = false;
    bool hasExtMemCaps = false;
    for (const auto& ext : supportedExts) {
        const QByteArray name = ext.name;
        extNames << QString::fromLatin1(name);
        if (name == "VK_KHR_get_physical_device_properties2") hasProps2 = true;
        if (name == "VK_KHR_external_memory_capabilities") hasExtMemCaps = true;
    }
    qInfo("[VK-BOOT] instanceExts=%s", qUtf8Printable(extNames.join(QStringLiteral(", "))));

    QByteArrayList requestedExts;
    if (hasProps2) requestedExts << "VK_KHR_get_physical_device_properties2";
    if (hasExtMemCaps) requestedExts << "VK_KHR_external_memory_capabilities";
    if (!requestedExts.isEmpty()) {
        instance.setExtensions(requestedExts);
        qInfo("[VK-BOOT] requesting extra extensions: %s",
              qUtf8Printable(QString::fromLatin1(requestedExts.join(", "))));
    }

    // Try 1.1 if supported (preferred by Qt 6 QRhiVulkan), retry 1.0 as safe fallback.
    const QVersionNumber targetApi =
        (supportedApi >= QVersionNumber(1, 1)) ? QVersionNumber(1, 1) : QVersionNumber(1, 0);
    instance.setApiVersion(targetApi);
    qInfo("[VK-BOOT] calling QVulkanInstance::create(api=%s)...", qUtf8Printable(targetApi.toString()));
    if (!instance.create()) {
        const int err1 = int(instance.errorCode());
        qWarning("[VK-BOOT] create(api=%s) failed (VkResult=%d); retrying with api=1.0 and default extensions...",
                 qUtf8Printable(targetApi.toString()), err1);
        instance.setExtensions({});
        instance.setApiVersion(QVersionNumber(1, 0));
        if (!instance.create()) {
            if (outError) {
                *outError = QStringLiteral("QVulkanInstance::create() failed (err1=%1, err2=%2)")
                                .arg(err1).arg(int(instance.errorCode()));
            }
            return false;
        }
    }

    qInfo("[VK-BOOT] QVulkanInstance created! handle=%p api=%s enabledExts=%d",
          reinterpret_cast<void*>(instance.vkInstance()),
          qUtf8Printable(instance.apiVersion().toString()),
          int(instance.extensions().size()));

    auto* funcs = instance.functions();
    if (!funcs) {
        if (outError) *outError = QStringLiteral("Vulkan instance functions unavailable.");
        instance.destroy();
        return false;
    }

    uint32_t gpuCount = 0;
    const VkResult res = funcs->vkEnumeratePhysicalDevices(instance.vkInstance(), &gpuCount, nullptr);
    qInfo("[VK-BOOT] vkEnumeratePhysicalDevices count query: res=%d count=%u", int(res), gpuCount);
    if (res != VK_SUCCESS || gpuCount == 0) {
        if (outError) {
            *outError = QStringLiteral("No Vulkan physical device found (res=%1, count=%2)")
                            .arg(int(res)).arg(gpuCount);
        }
        instance.destroy();
        return false;
    }

    std::vector<VkPhysicalDevice> gpus(gpuCount);
    const VkResult res2 = funcs->vkEnumeratePhysicalDevices(instance.vkInstance(), &gpuCount, gpus.data());
    if (res2 != VK_SUCCESS && res2 != VK_INCOMPLETE) {
        if (outError) {
            *outError = QStringLiteral("vkEnumeratePhysicalDevices fetch failed (res=%1)").arg(int(res2));
        }
        instance.destroy();
        return false;
    }

    for (uint32_t i = 0; i < gpuCount; ++i) {
        VkPhysicalDeviceProperties props{};
        funcs->vkGetPhysicalDeviceProperties(gpus[i], &props);
        uint32_t qfCount = 0;
        funcs->vkGetPhysicalDeviceQueueFamilyProperties(gpus[i], &qfCount, nullptr);
        const QString devSummary = QStringLiteral("GPU[%1]='%2' vendor=0x%3 device=0x%4 type=%5 api=%6.%7.%8 driver=0x%9 queues=%10")
            .arg(i)
            .arg(QString::fromUtf8(props.deviceName))
            .arg(props.vendorID, 4, 16, QLatin1Char('0'))
            .arg(props.deviceID, 4, 16, QLatin1Char('0'))
            .arg(int(props.deviceType))
            .arg(VK_VERSION_MAJOR(props.apiVersion))
            .arg(VK_VERSION_MINOR(props.apiVersion))
            .arg(VK_VERSION_PATCH(props.apiVersion))
            .arg(props.driverVersion, 0, 16)
            .arg(qfCount);
        qInfo("[VK-BOOT] %s", qUtf8Printable(devSummary));
        if (i == 0 && outGpu0) {
            *outGpu0 = devSummary;
        }
    }
    return true;
}
#endif
} // namespace

int main(int argc, char* argv[]) {
    ruby::android::logs::install();
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

#if defined(Q_OS_ANDROID)
    qputenv("CAVER_PREFER_PNG", "1");
    qInfo("[VK-BOOT] Android API level=%d CAVER_PREFER_PNG=%s envRenderLoop='%s'",
          android_get_device_api_level(),
          qgetenv("CAVER_PREFER_PNG").constData(),
          qgetenv("QSG_RENDER_LOOP").constData());
#endif

    QGuiApplication app(argc, argv);
    app.setApplicationName("Ruby Touch");
    app.setOrganizationName("Aevora");

    // Rotate prior runtime log -> rubytouch_prev_session.log after appName/orgName are set.
    ruby::android::logs::initPersistence();
    ruby::android::logs::setHeaderContext(QStringLiteral("qtVersion"), QStringLiteral(QT_VERSION_STR));
#ifdef RUBYTOUCHSHELL_BUILD_IDENTITY
    qInfo("%s", RUBYTOUCHSHELL_RUNTIME_BANNER);
    qInfo("Shell: %s", RUBYTOUCHSHELL_BUILD_IDENTITY);
    qInfo("Engine: %s", RUBY_CAVER_BUILD_IDENTITY);
    qInfo("Viewport backend default: %s", RUBY_TOUCH_VIEWPORT_BACKEND_STR);
    ruby::android::logs::setHeaderContext(QStringLiteral("shell"), QStringLiteral(RUBYTOUCHSHELL_BUILD_IDENTITY));
    ruby::android::logs::setHeaderContext(QStringLiteral("engine"), QStringLiteral(RUBY_CAVER_BUILD_IDENTITY));
#endif

    // Enable Material 3 Style
    QQuickStyle::setStyle("Material");

    // Determine requested viewport backend (env override > persisted setting > "legacy").
    QSettings settings;
    const QString envBackend = qEnvironmentVariable("RUBY_VIEWPORT_BACKEND").trimmed().toLower();
    QString savedBackend = settings.value(QLatin1String(kBackendKey),
                                          QStringLiteral("legacy")).toString().trimmed().toLower();
    const QString savedRenderLoop = settings.value(QLatin1String(kVulkanRenderLoopKey),
                                                   QStringLiteral("threaded")).toString().trimmed().toLower();
    const bool prevBootPending = settings.value(QLatin1String(kVulkanBootPendingKey), false).toBool();
    const QString prevCapabilityStatus = settings.value(QLatin1String(kVulkanCapabilityStatusKey),
                                                        QStringLiteral("unknown")).toString();
    const QString prevProbeResult = settings.value(QLatin1String(kVulkanLastProbeResultKey),
                                                   QStringLiteral("Not probed yet")).toString();
    const QString prevGpu0 = settings.value(QLatin1String(kVulkanLastGpuKey)).toString();
    qInfo("[VK-BOOT] envBackend='%s' savedBackend='%s' savedLoop='%s' prevBootPending=%d prevCapability='%s'",
          qUtf8Printable(envBackend), qUtf8Printable(savedBackend), qUtf8Printable(savedRenderLoop),
          int(prevBootPending), qUtf8Printable(prevCapabilityStatus));

    // Crash-safe boot guard: if a previous Vulkan launch stalled or crashed
    // before presenting its first frame, automatically recover to Legacy GLES
    // so the app can never get stuck in a Vulkan bootloop. Crucially, do NOT
    // overwrite the persisted Vulkan trace file or mark device capability unsupported.
    bool autoRecoveredFromVulkan = false;
    if (envBackend.isEmpty() && savedBackend == QLatin1String("recaver") && prevBootPending) {
        autoRecoveredFromVulkan = true;
        recordStartupError(QStringLiteral(
            "Previous ReCaver Vulkan launch did not finish starting; auto-recovered to Legacy GLES. "
            "See LATEST VULKAN BOOT TRACE in diagnostics logs."));
        savedBackend = QStringLiteral("legacy");
        settings.setValue(QLatin1String(kBackendKey), QStringLiteral("legacy"));
        settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
        settings.sync();
    }

    const QString requestedBackend = !envBackend.isEmpty() ? envBackend : savedBackend;

    // Pick Qt Quick render loop before creating QQuickWindow/QQmlApplicationEngine.
    QString effectiveRenderLoop = qEnvironmentVariable("QSG_RENDER_LOOP").trimmed().toLower();
    if (effectiveRenderLoop.isEmpty()) {
        if (requestedBackend == QLatin1String("recaver") && savedRenderLoop == QLatin1String("basic")) {
            effectiveRenderLoop = QStringLiteral("basic");
        } else {
            effectiveRenderLoop = QStringLiteral("threaded");
        }
        qputenv("QSG_RENDER_LOOP", effectiveRenderLoop.toLatin1());
    }
    ruby::android::logs::setHeaderContext(QStringLiteral("renderLoop"), effectiveRenderLoop);

    QString activeBackend = QStringLiteral("legacy");
    QString activeGraphicsApi = QStringLiteral("OpenGL ES");
    bool vulkanProbedOk = false;
    bool vulkanBootGuardActive = false;

#ifdef CAVER_VULKAN
    QVulkanInstance persistentVulkan;
#endif

    if (requestedBackend == QLatin1String("recaver")) {
        activeBackend = QStringLiteral("recaver");
        // Enable verbose Qt RHI / SceneGraph / Vulkan tracing for Vulkan attempts so
        // the exact first-frame swapchain/pipeline/present stage is persisted on disk.
        qputenv("QSG_INFO", "1");
        QLoggingCategory::setFilterRules(QStringLiteral(
            "qt.rhi.general=true\n"
            "qt.scenegraph.general=true\n"
            "qt.vulkan=true"));
        // Rotate & open the unbuffered fsync-backed Vulkan boot trace + signal handler
        // ONLY for actual Vulkan attempts so recovery launches preserve the dead PID's trace.
        ruby::android::logs::beginVulkanBootTrace(
            (!envBackend.isEmpty() ? QStringLiteral("env:%1").arg(envBackend)
                                   : QStringLiteral("saved_setting"))
            + QStringLiteral(" loop=%1").arg(effectiveRenderLoop));
#ifdef CAVER_VULKAN
        QString vkErr;
        QString gpu0;
        if (initPersistentVulkanInstance(persistentVulkan, &vkErr, &gpu0)) {
            vulkanProbedOk = true;
            vulkanBootGuardActive = true;
            const QString probeSummary = !gpu0.isEmpty()
                ? QStringLiteral("OK (%1)").arg(gpu0)
                : QStringLiteral("OK (api=%1)").arg(persistentVulkan.apiVersion().toString());
            recordVulkanProbeResult(true, probeSummary, gpu0);
            settings.setValue(QLatin1String(kVulkanBootPendingKey), true);
            settings.setValue(QLatin1String(kVulkanLastErrorKey), QString());
            settings.sync();
            qputenv("QSG_RHI_BACKEND", "vulkan");
            QQuickWindow::setGraphicsApi(QSGRendererInterface::Vulkan);
            activeGraphicsApi = QStringLiteral("Vulkan");
            qInfo("[VK-BOOT] setGraphicsApi(Vulkan) + QSG_RHI_BACKEND=vulkan applied.");
        } else {
            recordVulkanProbeResult(false, QStringLiteral("Failed: %1").arg(vkErr));
            recordStartupError(vkErr + QStringLiteral("; falling back to OpenGL ES."));
            settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
            settings.sync();
            qputenv("QSG_RHI_BACKEND", "opengl");
            QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
            activeGraphicsApi = QStringLiteral("OpenGL ES");
        }
#else
        recordVulkanProbeResult(false, QStringLiteral("Binary built without CAVER_VULKAN"));
        qputenv("QSG_RHI_BACKEND", "opengl");
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
        qWarning("[VK-BOOT] Binary built without CAVER_VULKAN.");
#endif
    } else {
        settings.setValue(QLatin1String(kVulkanBootPendingKey), false);
        settings.sync();
        qputenv("QSG_RHI_BACKEND", "opengl");
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
        ruby::android::logs::setHeaderContext(QStringLiteral("vulkanCapabilityStatus"), prevCapabilityStatus);
        ruby::android::logs::setHeaderContext(QStringLiteral("vulkanLastProbeResult"), prevProbeResult);
        if (!prevGpu0.isEmpty()) {
            ruby::android::logs::setHeaderContext(QStringLiteral("gpu0"), prevGpu0);
        }
    }

    const QString effectiveCapStatus = settings.value(QLatin1String(kVulkanCapabilityStatusKey),
                                                      QStringLiteral("unknown")).toString();
    ruby::android::logs::setHeaderContext(QStringLiteral("requestedBackend"), requestedBackend);
    ruby::android::logs::setHeaderContext(QStringLiteral("activeBackend"), activeBackend);
    ruby::android::logs::setHeaderContext(QStringLiteral("activeGraphicsApi"), activeGraphicsApi);
    ruby::android::logs::setHeaderContext(QStringLiteral("vulkanProbedThisSession"),
                                          vulkanProbedOk ? QStringLiteral("true") : QStringLiteral("false"));
    ruby::android::logs::setHeaderContext(QStringLiteral("autoRecoveredFromVulkan"),
                                          autoRecoveredFromVulkan ? QStringLiteral("true") : QStringLiteral("false"));
    ruby::android::logs::setHeaderContext(QStringLiteral("hasPersistedVulkanTrace"),
                                          ruby::android::logs::hasPersistedVulkanTrace()
                                              ? QStringLiteral("true") : QStringLiteral("false"));
    qInfo("[VK-BOOT] active=%s (%s) probedThisSession=%d deviceCapability=%s autoRecovered=%d",
          qUtf8Printable(activeBackend),
          qUtf8Printable(activeGraphicsApi),
          int(vulkanProbedOk),
          qUtf8Printable(effectiveCapStatus),
          int(autoRecoveredFromVulkan));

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
    settingsBridge.setRuntimeInfo(activeBackend, activeGraphicsApi, vulkanProbedOk, autoRecoveredFromVulkan);
    ruby::android::RubyAudioBridge audioBridge;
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
    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
                     &app, [](const QList<QQmlError>& warnings) {
        for (const auto& w : warnings) {
            qWarning("QML: %s", qUtf8Printable(w.toString()));
        }
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url, &app, &vulkanBootGuardActive, activeGraphicsApi
#ifdef CAVER_VULKAN
                            , &persistentVulkan
#endif
                     ](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
            qCritical("[VK-BOOT] failed to load root QML %s", qUtf8Printable(objUrl.toString()));
            QCoreApplication::exit(-1);
        } else if (obj && url == objUrl) {
            qInfo("[VK-BOOT] root QML object created: %s", qUtf8Printable(obj->metaObject()->className()));
            if (auto* win = qobject_cast<QQuickWindow*>(obj)) {
                qInfo("[VK-BOOT] root QQuickWindow pre-attach handle=%p existingVk=%p surfaceType=%d size=%dx%d dpr=%.2f",
                      reinterpret_cast<void*>(win->handle()),
                      reinterpret_cast<void*>(win->vulkanInstance()),
                      int(win->surfaceType()),
                      win->width(), win->height(),
                      win->devicePixelRatio());
#ifdef CAVER_VULKAN
                if (activeGraphicsApi == QLatin1String("Vulkan") && persistentVulkan.isValid()) {
                    if (win->surfaceType() != QSurface::VulkanSurface) {
                        win->setSurfaceType(QSurface::VulkanSurface);
                        qInfo("[VK-BOOT] forced win->setSurfaceType(QSurface::VulkanSurface).");
                    }
                    win->setVulkanInstance(&persistentVulkan);
                    qInfo("[VK-BOOT] attached persistent QVulkanInstance=%p surfaceType=%d to root QQuickWindow.",
                          reinterpret_cast<void*>(win->vulkanInstance()),
                          int(win->surfaceType()));
                }
#endif
                // Shared per-stage counters (bounded to first 2 frames so logs stay tiny).
                static std::atomic<int> s_beforeSync{0};
                static std::atomic<int> s_afterSync{0};
                static std::atomic<int> s_beforeRender{0};
                static std::atomic<int> s_beforePass{0};
                static std::atomic<int> s_afterPass{0};
                static std::atomic<int> s_afterRender{0};
                static std::atomic<int> s_afterFrameEnd{0};
                static std::atomic<int> s_afterAnim{0};
                static std::atomic<int> s_frameSwappedDirect{0};

                const bool traceVulkan = (activeGraphicsApi == QLatin1String("Vulkan"));

                QObject::connect(win, &QQuickWindow::sceneGraphInitialized, &app, [win]() {
                    const auto api = win->rendererInterface()
                        ? win->rendererInterface()->graphicsApi()
                        : QSGRendererInterface::Unknown;
                    qInfo("[VK-BOOT] sceneGraphInitialized! api=%d vkInstance=%p rhi=%p swapChain=%p surfaceType=%d size=%dx%d dpr=%.2f handle=%p",
                          int(api),
                          reinterpret_cast<void*>(win->vulkanInstance()),
                          reinterpret_cast<void*>(win->rhi()),
                          reinterpret_cast<void*>(win->swapChain()),
                          int(win->surfaceType()),
                          win->width(), win->height(),
                          win->devicePixelRatio(),
                          reinterpret_cast<void*>(win->handle()));
                }, Qt::DirectConnection);

                if (traceVulkan) {
                    QObject::connect(win, &QQuickWindow::beforeSynchronizing, &app, [win]() {
                        const int n = ++s_beforeSync;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d beforeSynchronizing rhi=%p swapChain=%p size=%dx%d",
                                          n, reinterpret_cast<void*>(win->rhi()),
                                          reinterpret_cast<void*>(win->swapChain()),
                                          win->width(), win->height());
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::afterSynchronizing, &app, []() {
                        const int n = ++s_afterSync;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d afterSynchronizing", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::beforeRendering, &app, [win]() {
                        const int n = ++s_beforeRender;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d beforeRendering rhi=%p swapChain=%p",
                                          n, reinterpret_cast<void*>(win->rhi()),
                                          reinterpret_cast<void*>(win->swapChain()));
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::beforeRenderPassRecording, &app, []() {
                        const int n = ++s_beforePass;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d beforeRenderPassRecording", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::afterRenderPassRecording, &app, []() {
                        const int n = ++s_afterPass;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d afterRenderPassRecording", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::afterRendering, &app, []() {
                        const int n = ++s_afterRender;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d afterRendering", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::afterFrameEnd, &app, []() {
                        const int n = ++s_afterFrameEnd;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d afterFrameEnd", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::afterAnimating, &app, []() {
                        const int n = ++s_afterAnim;
                        if (n <= 2) qInfo("[VK-BOOT] frame#%d afterAnimating", n);
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::sceneGraphAboutToStop, &app, []() {
                        qWarning("[VK-BOOT] sceneGraphAboutToStop!");
                    }, Qt::DirectConnection);
                    QObject::connect(win, &QQuickWindow::sceneGraphInvalidated, &app, []() {
                        qWarning("[VK-BOOT] sceneGraphInvalidated!");
                    }, Qt::DirectConnection);

                    // Direct render-thread frameSwapped proof (fires even if GUI thread is stuck).
                    QObject::connect(win, &QQuickWindow::frameSwapped, &app, []() {
                        const int n = ++s_frameSwappedDirect;
                        if (n == 1) {
                            ruby::android::logs::markVulkanBootSucceeded();
                            qInfo("[VK-BOOT] frameSwapped DIRECT (render thread) frame#1!");
                        } else if (n == 2) {
                            qInfo("[VK-BOOT] frameSwapped DIRECT (render thread) frame#2!");
                        }
                    }, Qt::DirectConnection);

                    // GUI-thread heartbeats so a silent hang reveals whether GUI thread is alive.
                    for (int delayMs : { 5000, 15000 }) {
                        QTimer::singleShot(delayMs, &app, [delayMs, win, &vulkanBootGuardActive]() {
                            qInfo("[VK-BOOT] heartbeat +%dms: guiAlive=1 bootGuard=%d directSwapped=%d visible=%d exposed=%d size=%dx%d",
                                  delayMs, int(vulkanBootGuardActive), s_frameSwappedDirect.load(),
                                  int(win->isVisible()), int(win->isExposed()),
                                  win->width(), win->height());
                        });
                    }
                }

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
                        qInfo("[VK-BOOT] frameSwapped QUEUED (GUI thread); boot guard cleared!");
                    }
                }, Qt::QueuedConnection);
                if (!win->isVisible()) {
                    qInfo("[VK-BOOT] calling win->show()...");
                    win->show();
                }
            }
#if defined(Q_OS_ANDROID)
            QJniObject::callStaticMethod<void>(
                "in/aevora/ruby/RubyActivity",
                "onNativeInitialized",
                "()V"
            );
#endif
        }
    }, Qt::DirectConnection);

    qInfo("[VK-BOOT] calling engine.load(%s)...", qUtf8Printable(url.toString()));
    engine.load(url);

    return app.exec();
}
