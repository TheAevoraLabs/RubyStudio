#pragma once

#include <QString>

namespace ruby::android::logs {

/// Install the thread-safe 5-minute Qt/QML/Vulkan ring-buffer message handler.
/// Call as early as possible in main() (before QGuiApplication).
void install();

/// Initialize persistent on-disk log rotation once QGuiApplication/appName are set.
/// Rotates rubytouch_runtime.log -> rubytouch_prev_session.log once per process and
/// flushes any early ring-buffer lines captured before QGuiApplication existed.
void initPersistence();

/// Begin a fresh persistent Vulkan boot trace for this process.
/// Rotates vulkan_boot_trace.log -> vulkan_boot_prev.log, opens an unbuffered
/// raw POSIX fd with fsync per critical line, and installs an async-signal-safe
/// native crash handler (SIGSEGV/SIGABRT/SIGBUS/SIGFPE) for this Vulkan attempt.
void beginVulkanBootTrace(const QString& reason);

/// Synchronously append and fsync a line into the active Vulkan boot trace
/// (no-op if beginVulkanBootTrace() has not been called in this process).
void writeVulkanTraceLine(const QString& line);

/// Mark the active Vulkan boot trace as having successfully presented its first frame.
void markVulkanBootSucceeded();

/// True if a persisted Vulkan boot trace (latest or previous) exists and is non-empty.
bool hasPersistedVulkanTrace();

/// Record app/engine header metadata included at the top of shared logs.
void setHeaderContext(const QString& key, const QString& value);

/// Append a manual line directly into the 5-minute ring buffer and logcat.
void append(const QString& tag, const QString& message);

/// Approximate number of retained entries in the last-5-minute ring buffer.
int entryCount();

/// Collect the last 5 minutes of Qt/QML/Vulkan ring-buffer logs, persisted
/// Vulkan boot traces (surviving process death), native & Java crash traces,
/// previous session tail, and current-PID Android logcat.
QString collectLastFiveMinutesReport();

/// Write the full last-5-minute report to app external files storage and return its path.
QString saveLastFiveMinutesReport();

/// Copy the last-5-minute report to the system clipboard.
bool copyLastFiveMinutesReport();

/// Save the full report and open the Android Share Sheet (Intent.ACTION_SEND).
void shareLastFiveMinutesReport();

} // namespace ruby::android::logs
