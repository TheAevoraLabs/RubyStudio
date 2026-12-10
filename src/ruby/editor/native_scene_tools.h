#pragma once

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QPointF>
#include <QSet>
#include <QVector3D>
#include <functional>
#include <QString>
#include <QStringList>

namespace ruby::native_scene {

QByteArray serializedObject(const QByteArray& scene, int index);
QByteArray editObjectOnLoad(const QByteArray& scene, int index, const QByteArray& program);
QByteArray editObjectIdentity(const QByteArray& scene, int index, const QString* newName,
                              const bool* hidden);
QList<QByteArray> serializedComponents(const QByteArray& object);
QByteArray makePrimitive(const QString& kind, const QString& name);
QByteArray appendObject(const QByteArray& scene, const QByteArray& singleObjectScene,
                        const QString& name, float x, float y, float z);
QByteArray serializedObjectLibrary(const QByteArray& scene);
QByteArray serializedTemplate(const QByteArray& library, const QString& name);
QMap<QString, QByteArray> serializedTemplates(const QByteArray& library);
QByteArray templateObject(const QByteArray& definition);
QByteArray packComponents(const QList<QByteArray>& components);
QByteArray withComponentId(const QByteArray& component, int id);
QByteArray editComponents(const QByteArray& scene, int index, int localIndex,
                          const QByteArray& expected, const QList<QByteArray>& replacements);
QByteArray unlinkTemplate(const QByteArray& scene, int index, const QByteArray& definition,
                          float effectiveScale, const QSet<int>& inheritedIds);
QByteArray localizeTemplate(const QByteArray& scene, int index, const QByteArray& definition,
                            const QString& name);
QByteArray createSceneTemplate(const QByteArray& scene, int index, const QString& name);
QByteArray replaceSceneTemplate(const QByteArray& scene, const QString& name,
                                const QByteArray& expected, const QByteArray& replacement);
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
struct CaverTerrainSettings {
    float width = 80.0f;
    float noise = 0.0f;
    float hatHeight = 10.0f;
    float hatWidth = 14.0f;
    float frontScale = 250.0f;
    float surfaceScale = 200.0f;
    int seed = 1291618994;
    bool roundedHat = true;
};
QByteArray createCaverTerrain(const QList<QPointF>& outline, const QString& name, float depth,
                              const QString& frontTexture, const QString& surfaceTexture,
                              const CaverTerrainSettings& settings, QString& error);

struct TerrainVertex {
    QPointF position;
    float frontDepth;
    float backDepth;
};
struct TerrainOutline {
    QByteArray source;
    QByteArray bakedMesh;
    QList<TerrainVertex> vertices;
    int generator = 2;
    bool nativeCaver = false;
    bool collides = false;
    QStringList recipe;
    QStringList diagnostics;
};
TerrainOutline terrainOutline(const QByteArray& scene, int index,
                              const QList<QByteArray>& inherited = {}, const QSet<int>& overrides = {});
QByteArray previewTerrain(const QByteArray& source, const QList<TerrainVertex>& vertices, int generator,
                          QString* error = nullptr);
QByteArray regenerateTerrain(const QByteArray& scene, int index, const QList<TerrainVertex>& vertices,
                             int generator, QString& error, const QList<QByteArray>& inherited = {});

int sceneType(const QByteArray& scene);
bool hasExplicitSceneType(const QByteArray& scene);
QByteArray setSceneType(const QByteArray& scene, int sceneType);
bool hasLegacyJoltCollision(const QByteArray& scene);
QByteArray autoUpgradeLegacyJoltScene(const QByteArray& scene, bool* upgraded = nullptr);

}
