#include "GuiBackend.h"
#include <QDateTime>
#include <QDebug>

namespace ProjectDB {

GuiBackend::GuiBackend(QObject *parent)
    : QObject(parent)
    , m_treeModel(std::make_unique<ProjectTreeModel>())
{}


void GuiBackend::connectToDb(const QString &host, int port,
                             const QString &dbName,
                             const QString &user, const QString &password)
{
    setStatus(QStringLiteral("Соединение с %1:%2/%3…").arg(host).arg(port).arg(dbName));
    emit connectRequested(host, port, dbName, user, password);
}

void GuiBackend::disconnectDb()
{
    emit disconnectRequested();
}

void GuiBackend::refreshAll()
{
    emit fetchAllRequested();
}

void GuiBackend::updateDates(int projectId,
                             const QString &startIso,
                             const QString &endIso)
{
    const QDateTime start = QDateTime::fromString(startIso, Qt::ISODate);
    const QDateTime end   = QDateTime::fromString(endIso,   Qt::ISODate);

    if (!start.isValid() || !end.isValid()) {
        emit errorOccurred(QStringLiteral("Обновление даты"),
                           QStringLiteral("Некорректнай формат даты (ожидается ISO 8601)"));
        return;
    }
    emit updateDatesRequested(projectId, start, end);
}

void GuiBackend::updateParent(int projectId, int newParentId)
{
    emit updateParentRequested(projectId, newParentId);
}

void GuiBackend::deleteProject(int projectId)
{
    emit deleteProjectRequested(projectId);
}

void GuiBackend::importFromJson(const QString &filePath)
{
    QString path = filePath;
    if (path.startsWith(QStringLiteral("file::///")))
        path.remove(0, 8);

    setStatus(QStringLiteral("Импорт из %1…").arg(path));
    emit importFromJsonRequested(path);
}

QVariantList GuiBackend::getAllProjectsFlat()
{
    QVariantList result;
    QVariantMap none;
    none[QStringLiteral("id")]          = -1;
    none[QStringLiteral("designation")] = QStringLiteral("— Нет —");
    result.append(none);

    for (const auto &p : m_allProjects) {
        QVariantMap m;
        m[QStringLiteral("id")]          = p.id;
        m[QStringLiteral("designation")] = QString(p.depth * 2, QChar(u' '))
                                          + p.designation;
        result.append(m);
    }
    return result;
}




void GuiBackend::onConnected()
{
    setConnected(true);
    setStatus(QStringLiteral("Соединено. Загрузка проектов…"));
    emit fetchAllRequested();
}

void GuiBackend::onDisconnected()
{
    setConnected(false);
    setStatus(QStringLiteral(""));
    m_treeModel->setProjects({});
    m_allProjects.clear();
}

void GuiBackend::onConnectionError(const QString &message)
{
    setConnected(false);
    setStatus(QStringLiteral("Ошибка соединения: ") + message);
    emit errorOccurred(QStringLiteral("connect"), message);
}

void GuiBackend::onAllProjectsFetched(const ProjectList &projects)
{
    m_allProjects = projects;
    m_treeModel->setProjects(projects);
    setStatus(QStringLiteral("Загружено %1 проектов").arg(projects.size()));
}

void GuiBackend::onProjectInserted(const ProjectData &project)
{
    m_allProjects.append(project);
    m_treeModel->addProject(project);
    setStatus(QStringLiteral("Проект '%1' добавлен").arg(project.designation));
}

void GuiBackend::onDatesUpdated(int id, const QDateTime &start, const QDateTime &end)
{
    m_treeModel->updateDates(id, start, end);
    for (auto &p : m_allProjects)
        if (p.id == id) { p.startDate = start; p.endDate = end; break; }
    setStatus(QStringLiteral("Обновленные даты для проекта #%1").arg(id));
}

void GuiBackend::onParentUpdated(int id, int newParentId)
{
    m_treeModel->updateParent(id, newParentId);
    for (auto &p : m_allProjects)
        if (p.id == id) { p.parentId = newParentId; break; }
    setStatus(QStringLiteral("Родительский проект обновлен для проекта #%1").arg(id));
}

void GuiBackend::onProjectDeleted(int id)
{
    m_treeModel->removeProject(id);
    m_allProjects.erase(
        std::remove_if(m_allProjects.begin(), m_allProjects.end(),
                       [id](const ProjectData &p){ return p.id == id; }),
        m_allProjects.end());
    setStatus(QStringLiteral("Проект #%1 удален").arg(id));
}

void GuiBackend::onImportCompleted(int count)
{
    setStatus(QStringLiteral("Импортировано %1 проектов").arg(count));
    emit fetchAllRequested();
}

void GuiBackend::onOperationError(const QString &operation, const QString &message)
{
    setStatus(QStringLiteral("[Ошибка] %1: %2").arg(operation, message));
    emit errorOccurred(operation, message);
}




void GuiBackend::setConnected(bool v)
{
    if (m_connected != v) {
        m_connected = v;
        emit connectedChanged();
    }
}

void GuiBackend::setStatus(const QString &msg)
{
    if (m_statusMessage != msg) {
        m_statusMessage = msg;
        emit statusMessageChanged();
        emit infoMessage(msg);
    }
}

}
