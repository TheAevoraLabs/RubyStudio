#pragma once

#include <QString>

namespace ruby::android::logs {

/// Install the thread-safe 5-minute Qt/QML/Vulkan ring-buffer message handler.
/// Call as early as possible in main() (before QGuiApplication if possible, or right after).
void install();

/// Record app/engine header metadata included at the top of shared logs.
void setHeaderContext(const QString& key, const QString& value);

/// Append a manual line directly into the 5-minute ring buffer and logcat.
void append(const QString& tag, const QString& message);

/// Approximate number of retained entries in the last-5-minute ring buffer.
int entryCount();

/// Collect the last 5 minutes of Qt/QML/Vulkan ring-buffer logs, current-PID
/// Android logcat (which captures CaverVulkan, QRhiVulkan, and GPU driver logs),
/// and any saved last_crash.txt trace.
QString collectLastFiveMinutesReport();

/// Write the full last-5-minute report to app external files storage and return its path.
QString saveLastFiveMinutesReport();

/// Copy the last-5-minute report to the system clipboard.
bool copyLastFiveMinutesReport();

/// Save the full report and open the Android Share Sheet (Intent.ACTION_SEND).
void shareLastFiveMinutesReport();

} // namespace ruby::android::logs
