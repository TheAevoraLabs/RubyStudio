#pragma once

#include <QString>
#include <functional>

class QWidget;

namespace ruby {

bool blenderSupports(const QString& path);
void openBlenderBridge(QWidget* parent, const QString& path, const QString& resources,
                       std::function<bool(const QString&)> canSave,
                       std::function<void(const QString&)> saved,
                       std::function<void(const QString&, bool)> notify);

} // namespace ruby
