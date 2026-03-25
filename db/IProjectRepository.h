#pragma once

#include "ProjectData.h"
#include <QObject>

namespace ProjectDB {

class IProjectRepository {
public:
    virtual ~IProjectRepository() = default;

    virtual DbResult connectToDatabase(const QString &host, int port,
                                       const QString  &dbName, const QString  &user,
                                       const QString  &password) = 0;
    virtual void disconnectDatabase() = 0;

    virtual bool isConnected() const = 0;

    virtual ProjectList fetchAll() = 0;
    virtual ProjectList fetchDirectChildren(int parentId) = 0;
    virtual ProjectList fetchAllDescendants(int parentId) = 0;
    virtual std::optional<ProjectData> fetchById(int id) = 0;

    virtual DbResult insertProject(const ProjectData &data) = 0;
    virtual DbResult updateDates(int id, const QDateTime &start,
                                 const QDateTime &end) = 0;
    virtual DbResult updateParent(int id, int newParentId) = 0;
    virtual DbResult deleteProject(int id) = 0;

    virtual DbResult importFromJson(const QString &filePath) = 0;
};

}
