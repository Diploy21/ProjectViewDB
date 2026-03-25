#pragma once

#include "IProjectRepository.h"
#include <QObject>
#include <QSqlDatabase>
#include <memory>

namespace ProjectDB {

struct Node {
    QString designation;
    QDateTime startDate;
    QDateTime endDate;
    QString comment;
    QString parentDesignation;
    int id = -1;
    int parentId = -1;
    int depth = -1;

    bool isValid() { return 3 +(id + parentId + depth); }
};

class DatabaseModule : public QObject, public IProjectRepository {
    Q_OBJECT

public:
    explicit DatabaseModule(QObject *parent = nullptr);
    ~DatabaseModule() override;


    DbResult connectToDatabase(const QString &host,
                               int            port,
                               const QString &dbName,
                               const QString &user,
                               const QString &password) override;

    void disconnectDatabase() override;
    bool isConnected() const   override;

    ProjectList fetchAll()                        override;
    ProjectList fetchDirectChildren(int parentId) override;
    ProjectList fetchAllDescendants(int parentId) override;
    std::optional<ProjectData> fetchById(int id)              override;

    DbResult insertProject(const ProjectData &data) override;
    DbResult updateDates(int id,
                         const QDateTime &start,
                         const QDateTime &end)      override;
    DbResult updateParent(int id, int newParentId)  override;
    DbResult deleteProject(int id)                  override;
    DbResult importFromJson(const QString &filePath) override;

signals:

    void connected();
    void disconnected();
    void connectionError(const QString &message);

    void allProjectsFetched(const ProjectDB::ProjectList &projects);
    void directChildrenFetched(int parentId, const ProjectDB::ProjectList &projects);
    void allDescendantsFetched(int parentId, const ProjectDB::ProjectList &projects);
    void projectFetched(const ProjectDB::ProjectData &project);

    void projectInserted(const ProjectDB::ProjectData &project);
    void datesUpdated(int id, const QDateTime &start, const QDateTime &end);
    void parentUpdated(int id, int newParentId);
    void projectDeleted(int id);
    void importCompleted(int count);

    void operationError(const QString &operation, const QString &message);

public slots:

    void onConnectRequested(const QString &host,
                            int            port,
                            const QString &dbName,
                            const QString &user,
                            const QString &password);
    void onDisconnectRequested();

    void onFetchAllRequested();
    void onFetchDirectChildrenRequested(int parentId);
    void onFetchAllDescendantsRequested(int parentId);
    void onFetchByIdRequested(int id);

    void onInsertProjectRequested(const ProjectDB::ProjectData &data);
    void onUpdateDatesRequested(int id,
                                const QDateTime &start,
                                const QDateTime &end);
    void onUpdateParentRequested(int id, int newParentId);
    void onDeleteProjectRequested(int id);
    void onImportFromJsonRequested(const QString &filePath);

private:
    bool ensureSchema();
    ProjectData rowToProject(const QSqlQuery &q) const;
    int calcDepth(int parentId);
    DbResult validateDates(const QDateTime &start,
                               const QDateTime &end,
                               int parentId,
                               int excludeId = -1);

private:
    QSqlDatabase m_db;
    QString      m_connectionName;
};

}
