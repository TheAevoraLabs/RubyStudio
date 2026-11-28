#pragma once

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QPointF>
#include <QVector3D>
#include <functional>
#include <QString>

namespace ruby::native_scene {

QByteArray serializedObject(const QByteArray& scene, int index);
QList<QByteArray> serializedComponents(const QByteArray& object);
QByteArray appendObject(const QByteArray& scene, const QByteArray& singleObjectScene,
                        const QString& name, float x, float y, float z);
QByteArray serializedObjectLibrary(const QByteArray& scene);
QByteArray serializedTemplate(const QByteArray& library, const QString& name);
QMap<QString, QByteArray> serializedTemplates(const QByteArray& library);
QByteArray copyObjects(const QByteArray& scene, const QList<int>& indices,
                       const QMap<QString, QByteArray>& templates,
                       const QMap<QString, QString>& resolvedNames = {});
QByteArray pasteObjects(const QByteArray& scene, const QByteArray& clipboard, const QVector3D& anchor,
                        const std::function<QByteArray(const QString&)>& templateDefinition,
                        int& addedCount);
QByteArray removeObjects(const QByteArray& scene, const QList<int>& indices);
QByteArray addModelCollision(const QByteArray& scene, int index, const QByteArray& sourceTemplate,
                             const QString& newTemplateName);
QByteArray setModelRotation(const QByteArray& scene, int index, float x, float y);
struct TerrainVertex {
    QPointF position;
    float frontDepth;
    float backDepth;
};
struct TerrainOutline {
    QByteArray source;
    QList<TerrainVertex> vertices;
    int generator = 2;
};
TerrainOutline terrainOutline(const QByteArray& scene, int index);
QByteArray previewTerrain(const QByteArray& source, const QList<TerrainVertex>& vertices, int generator);
QByteArray regenerateTerrain(const QByteArray& scene, int index, const QList<TerrainVertex>& vertices,
                             int generator, QString& error);

}
