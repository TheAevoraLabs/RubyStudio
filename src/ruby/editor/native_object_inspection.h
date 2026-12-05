#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace ruby {

enum class ComponentOrigin { Local, Inherited, Override };

struct InspectedComponent {
    QString className;
    QString label;
    std::optional<int> id;
    QByteArray source;
    ComponentOrigin origin;
    int localIndex = -1;
    bool uniqueId = false;
    bool templateDependent = false;
};

struct InspectedSceneObject {
    int sceneIndex = -1;
    int roleComponent = -1;
    QString roleLabel;
    QString shapeReadOnlyReason;
    QString name;
    QString templateName;
    bool templateResolved = false;
    bool locked = false;
    bool hidden = false;
    bool modelCollision = false;
    bool canAddModelCollision = false;
    bool templateSourceAvailable = false;
    bool templateCollision = false;
    bool sceneTemplate = false;
    QString templateSourcePath;
    QByteArray bounds;
    QByteArray onLoad;
    QStringList meshes;
    QStringList textures;
    QStringList backgrounds;
    QList<InspectedComponent> components;
};

}
