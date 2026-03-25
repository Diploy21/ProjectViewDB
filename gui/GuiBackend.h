#pragma once

#include "ProjectData.h"
#include "ProjectTreeModel.h"
#include <QObject>
#include <QQmlEngine>
#include <memory>

namespace ProjectDB {

class GuiBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(ProjectDB::ProjectTreeModel* treeModel
               READ treeModel CONSTANT)
    Q_PROPERTY(bool connected
               READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(QString statusMessage
               READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit GuiBackend(QObject *parent = nullptr);
    ~GuiBackend() override = default;

    ProjectTreeModel *treeModel()    const { return m_treeModel.get(); }
    bool isConnected()  const { return m_connected; }
    QString statusMessage() const { return m_statusMessage; }

    Q_INVOKABLE void connectToDb(const QString &host, int port,
                                 const QString &dbName, const QString &user,
                                 const QString &password);

    Q_INVOKABLE void disconnectDb();
    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE void updateDates(int projectId, const QString &startIso,
                                 const QString &endIso);
    Q_INVOKABLE void updateParent(int projectId, int newParentId);
    Q_INVOKABLE void deleteProject(int projectId);
    Q_INVOKABLE void importFromJson(const QString &filePath);
    Q_INVOKABLE QVariantList getAllProjectsFlat();

signals:
    void connectedChanged();
    void statusMessageChanged();

    // forwarded to DB module
    void connectRequested(const QString &host, int port,
                          const QString &dbName, const QString &user, const QString &password);
    void disconnectRequested();
    void fetchAllRequested();
    void updateDatesRequested(int id, const QDateTime &start, const QDateTime &end);
    void updateParentRequested(int id, int newParentId);
    void deleteProjectRequested(int id);
    void importFromJsonRequested(const QString &filePath);

    // error/info feedback
    void errorOccurred(const QString &operation, const QString &message);
    void infoMessage(const QString &message);

public slots:
    void onConnected();
    void onDisconnected();
    void onConnectionError(const QString &message);
    void onAllProjectsFetched(const ProjectDB::ProjectList &projects);
    void onProjectInserted(const ProjectDB::ProjectData &project);
    void onDatesUpdated(int id, const QDateTime &start, const QDateTime &end);
    void onParentUpdated(int id, int newParentId);
    void onProjectDeleted(int id);
    void onImportCompleted(int count);
    void onOperationError(const QString &operation, const QString &message);

private:
    void setConnected(bool v);
    void setStatus(const QString &msg);

    std::unique_ptr<ProjectTreeModel> m_treeModel;
    bool    m_connected = false;
    QString m_statusMessage;
    ProjectList m_allProjects;
};

} // namespace ProjectDB
