#pragma once

#include <QByteArray>
#include <QList>
#include <memory>

class QString;
class RecaverViewport;

namespace ruby {

class SceneResources;

bool hasNativeComponentClipboard();
void copyNativeComponents(const QByteArray& bytes, const std::shared_ptr<SceneResources>& source);
bool pasteNativeComponents(RecaverViewport& viewport, const QList<int>& targets,
                           const std::shared_ptr<SceneResources>& destination, QString& error);

}
