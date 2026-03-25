#pragma once

#include <QString>
#include <QDateTime>
#include <QList>
#include <QVariant>
#include <optional>

namespace ProjectDB {

struct ProjectData {
    int         id          = -1;
    QString     designation;
    QDateTime   startDate;
    QDateTime   endDate;
    QString     comment;
    int         parentId    = -1;
    int         depth       = 0;
};

using ProjectList = QList<ProjectData>;

struct DbResult {
    bool    success = false;
    QString error;

    static DbResult ok()                      { return {true, {}}; }
    static DbResult fail(const QString &msg)  { return {false, msg}; }
};

}

Q_DECLARE_METATYPE(ProjectDB::ProjectData)
Q_DECLARE_METATYPE(ProjectDB::ProjectList)
Q_DECLARE_METATYPE(ProjectDB::DbResult)
