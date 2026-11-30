#pragma once

#include <QList>
#include <QStringList>
#include <QPair>

namespace ruby {

struct RuntimeSection {
    QString name;
    QList<QPair<QString, QString>> fields;
};

struct RuntimeSnapshot {
    QString status;
    QStringList namedObjects;
    QList<RuntimeSection> sections;
};

}
