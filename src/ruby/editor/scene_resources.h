#pragma once

#include <QString>
#include <QStringList>
#include <QMap>
#include <memory>

class QTemporaryDir;

namespace ruby {

// ReCaver resolves all game resources relative to one assets directory.
// The view lives as long as the editor session or the launched process.
class SceneResources {
public:
    bool prepare(const QString& scenePath, const QStringList& baseCandidates,
                 const QString& projectResources, bool requireGameResources, QString& error,
                 const QString& looseRoot = {});
    const QString& directory() const { return m_directory; }
    QString publishModel(const QString& source, const QMap<QString, QString>& sidecars,
                         QStringList& created, QString& error) const;
    ~SceneResources();
    SceneResources();
private:
    std::unique_ptr<QTemporaryDir> m_staging;
    QString m_directory;
    QString m_authoringDirectory;
};

}
