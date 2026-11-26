#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <optional>

namespace ruby {

enum class ComponentOrigin { Local, Inherited, Override };

struct InspectedComponent {
    QString className;
    QString label;
    std::optional<int> id;
    QByteArray source;
    ComponentOrigin origin;
};

struct InspectedSceneObject {
    QString templateName;
    bool templateResolved = false;
    bool locked = false;
    bool hidden = false;
    QByteArray bounds;
    QByteArray onLoad;
    QList<InspectedComponent> components;
};

}
