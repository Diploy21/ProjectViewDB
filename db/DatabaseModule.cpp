#include "DatabaseModule.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QUuid>
#include <QDebug>

namespace ProjectDB {

DatabaseModule::DatabaseModule(QObject *parent)
    : QObject(parent)
    , m_connectionName(QUuid::createUuid().toString(QUuid::WithoutBraces))
{}

DatabaseModule::~DatabaseModule()
{
    disconnectDatabase();
}


DbResult DatabaseModule::connectToDatabase(const QString &host,
                                           int            port,
                                           const QString &dbName,
                                           const QString &user,
                                           const QString &password)
{
    if (m_db.isValid())
    {
        m_db.close();
        m_db = QSqlDatabase();
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), m_connectionName);
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(dbName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    if (!m_db.open()) {
        const QString msg = m_db.lastError().text();
        emit connectionError(msg);
        return DbResult::fail(msg);
    }

    if (!ensureSchema())
    {
        const QString msg = QStringLiteral("Failed to create schema: ") + m_db.lastError().text();
        emit connectionError(msg);
        return DbResult::fail(msg);
    }

    emit connected();
    return DbResult::ok();
}

void DatabaseModule::disconnectDatabase()
{
    if (m_db.isValid())
    {
        m_db.close();
        m_db = QSqlDatabase();
    }

    if (QSqlDatabase::contains(m_connectionName))
        QSqlDatabase::removeDatabase(m_connectionName);
    emit disconnected();
}

bool DatabaseModule::isConnected() const
{
    return m_db.isOpen();
}

bool DatabaseModule::ensureSchema()
{
    QSqlQuery q(m_db);
    return q.exec(R"sql(
        CREATE TABLE IF NOT EXISTS projects (
            id          SERIAL PRIMARY KEY,
            designation TEXT        NOT NULL UNIQUE,
            start_date  TIMESTAMPTZ NOT NULL,
            end_date    TIMESTAMPTZ NOT NULL,
            comment     TEXT        DEFAULT '',
            parent_id   INT         REFERENCES projects(id) ON DELETE CASCADE,
            depth       INT         NOT NULL DEFAULT 0,
            CHECK (end_date > start_date)
        )
    )sql");
}


ProjectData DatabaseModule::rowToProject(const QSqlQuery &q) const
{
    ProjectData p;
    p.id          = q.value(QStringLiteral("id")).toInt();
    p.designation = q.value(QStringLiteral("designation")).toString();
    p.startDate   = q.value(QStringLiteral("start_date")).toDateTime();
    p.endDate     = q.value(QStringLiteral("end_date")).toDateTime();
    p.comment     = q.value(QStringLiteral("comment")).toString();
    p.parentId    = q.value(QStringLiteral("parent_id")).isNull()
                        ? -1
                        : q.value(QStringLiteral("parent_id")).toInt();
    p.depth       = q.value(QStringLiteral("depth")).toInt();
    return p;
}

int DatabaseModule::calcDepth(int parentId)
{
    if (parentId == -1)
        return 0;

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT depth FROM projects WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), parentId);

    if (q.exec() && q.next())
        return q.value(0).toInt() + 1;

    return 0;
}

DbResult DatabaseModule::validateDates(const QDateTime &start,
                                       const QDateTime &end,
                                       int              parentId,
                                       int              excludeId)
{
    if (!start.isValid() || !end.isValid())
        return DbResult::fail(QStringLiteral("Invalid date values"));

    if (end <= start)
        return DbResult::fail(QStringLiteral("End date must be after start date"));

    if (parentId == -1)
        return DbResult::ok();


    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT start_date, end_date FROM projects WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), parentId);

    if (!q.exec() || !q.next())
        return DbResult::fail(QStringLiteral("Parent project not found"));

    const QDateTime pStart = q.value(0).toDateTime();
    const QDateTime pEnd   = q.value(1).toDateTime();

    if (start < pStart || end > pEnd)
        return DbResult::fail(QStringLiteral(
            "Sub-project dates must be within parent project range [%1 – %2]")
                .arg(pStart.toString(Qt::ISODate),
                     pEnd.toString(Qt::ISODate)));

    return DbResult::ok();
}


ProjectList DatabaseModule::fetchAll()
{
    ProjectList list;
    QSqlQuery q(m_db);
    q.exec(QStringLiteral(
        "SELECT * FROM projects ORDER BY depth, parent_id NULLS FIRST, start_date"));

    while (q.next())
        list.append(rowToProject(q));

    return list;
}

ProjectList DatabaseModule::fetchDirectChildren(int parentId)
{
    ProjectList list;
    QSqlQuery q(m_db);

    if (parentId == -1)
    {
        q.exec(QStringLiteral(
            "SELECT * FROM projects WHERE parent_id IS NULL ORDER BY start_date"));
    }
    else
    {
        q.prepare(QStringLiteral(
            "SELECT * FROM projects WHERE parent_id = :pid ORDER BY start_date"));
        q.bindValue(QStringLiteral(":pid"), parentId);
        q.exec();
    }

    while (q.next())
        list.append(rowToProject(q));

    return list;
}

ProjectList DatabaseModule::fetchAllDescendants(int parentId)
{
    ProjectList list;
    QSqlQuery q(m_db);

    q.prepare(QStringLiteral(R"sql(
        WITH RECURSIVE descendants AS (
            SELECT * FROM projects WHERE id = :pid
            UNION ALL
            SELECT p.* FROM projects p
            INNER JOIN descendants d ON p.parent_id = d.id
        )
        SELECT * FROM descendants WHERE id != :pid2 ORDER BY depth, start_date
    )sql"));
    q.bindValue(QStringLiteral(":pid"),  parentId);
    q.bindValue(QStringLiteral(":pid2"), parentId);
    q.exec();

    while (q.next())
        list.append(rowToProject(q));

    return list;
}

std::optional<ProjectData> DatabaseModule::fetchById(int id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT * FROM projects WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);

    if (q.exec() && q.next())
        return rowToProject(q);

    return std::nullopt;
}

DbResult DatabaseModule::insertProject(const ProjectData &data)
{
    const int depth = calcDepth(data.parentId);
    if (depth >= 5)
        return DbResult::fail(QStringLiteral("Maximum nesting depth (5) exceeded"));

    auto dateCheck = validateDates(data.startDate, data.endDate, data.parentId);
    if (!dateCheck.success)
        return dateCheck;

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
        INSERT INTO projects (designation, start_date, end_date, comment, parent_id, depth)
        VALUES (:des, :sd, :ed, :cmt, :pid, :depth)
        RETURNING id
    )sql"));
    q.bindValue(QStringLiteral(":des"),   data.designation);
    q.bindValue(QStringLiteral(":sd"),    data.startDate);
    q.bindValue(QStringLiteral(":ed"),    data.endDate);
    q.bindValue(QStringLiteral(":cmt"),   data.comment);
    q.bindValue(QStringLiteral(":pid"),   data.parentId == -1 ? QVariant() : QVariant(data.parentId));
    q.bindValue(QStringLiteral(":depth"), depth);

    if (!q.exec())
        return DbResult::fail(q.lastError().text());

    ProjectData inserted = data;
    q.next();
    inserted.id    = q.value(0).toInt();
    inserted.depth = depth;

    emit projectInserted(inserted);
    return DbResult::ok();
}

DbResult DatabaseModule::updateDates(int id,
                                     const QDateTime &start,
                                     const QDateTime &end)
{
    auto proj = fetchById(id);
    if (!proj)
        return DbResult::fail(QStringLiteral("Project not found: %1").arg(id));

    auto dateCheck = validateDates(start, end, proj->parentId, id);
    if (!dateCheck.success)
        return dateCheck;


    const ProjectList children = fetchAllDescendants(id);
    for (const auto &child : children)
    {
        if (child.startDate < start || child.endDate > end)
            return DbResult::fail(
                QStringLiteral("Child project '%1' would fall outside new date range")
                    .arg(child.designation));
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE projects SET start_date = :sd, end_date = :ed WHERE id = :id"));
    q.bindValue(QStringLiteral(":sd"),  start);
    q.bindValue(QStringLiteral(":ed"),  end);
    q.bindValue(QStringLiteral(":id"),  id);

    if (!q.exec())
        return DbResult::fail(q.lastError().text());

    emit datesUpdated(id, start, end);
    return DbResult::ok();
}

DbResult DatabaseModule::updateParent(int id, int newParentId)
{
    auto proj = fetchById(id);
    if (!proj)
        return DbResult::fail(QStringLiteral("Project not found: %1").arg(id));


    if (newParentId == id)
        return DbResult::fail(QStringLiteral("Project cannot be its own parent"));

    if (newParentId != -1)
    {
        const ProjectList desc = fetchAllDescendants(id);
        for (const auto &d : desc) {
            if (d.id == newParentId)
                return DbResult::fail(QStringLiteral(
                    "Cannot move project under one of its own descendants"));
        }

        const int newDepth = calcDepth(newParentId) + 1;
        if (newDepth >= 5)
            return DbResult::fail(QStringLiteral("Maximum nesting depth (5) exceeded"));


        auto dateCheck = validateDates(proj->startDate, proj->endDate, newParentId, id);
        if (!dateCheck.success)
            return dateCheck;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE projects SET parent_id = :pid WHERE id = :id"));
    q.bindValue(QStringLiteral(":pid"),
                newParentId == -1 ? QVariant() : QVariant(newParentId));
    q.bindValue(QStringLiteral(":id"), id);

    if (!q.exec())
        return DbResult::fail(q.lastError().text());


    QSqlQuery qDepth(m_db);
    qDepth.exec(QStringLiteral(R"sql(
        WITH RECURSIVE sub AS (SELECT id, parent_id FROM projects WHERE id = )sql") +
        QString::number(id) + QStringLiteral(R"sql( UNION ALL SELECT p.id, p.parent_id FROM projects p JOIN sub s ON p.parent_id = s.id)
        UPDATE projects p2
        SET depth = ( SELECT COUNT(*) - 1 FROM (
                WITH RECURSIVE anc AS ( SELECT id, parent_id FROM projects WHERE id = p2.id
                    UNION ALL SELECT pr.id, pr.parent_id FROM projects pr JOIN anc a ON pr.id = a.parent_id
                ) SELECT id FROM anc
            ) sub2
        )
        FROM sub WHERE p2.id = sub.id
    )sql"));

    emit parentUpdated(id, newParentId);
    return DbResult::ok();
}

DbResult DatabaseModule::deleteProject(int id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM projects WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);

    if (!q.exec())
        return DbResult::fail(q.lastError().text());

    emit projectDeleted(id);
    return DbResult::ok();
}

DbResult DatabaseModule::importFromJson(const QString &filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly))
        return DbResult::fail(QStringLiteral("Cannot open file: ") + filePath);

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();

    if (doc.isNull())
        return DbResult::fail(QStringLiteral("JSON parse error: ") + err.errorString());

    const QJsonArray arr = doc.array();
    int count = 0;

    m_db.transaction();

    QMap<QString, int> designationToId;

    for (const QJsonValue &v : arr)
    {
        const QJsonObject o = v.toObject();
        ProjectData p;
        p.designation = o[QStringLiteral("designation")].toString();
        p.startDate = QDateTime::fromString(o[QStringLiteral("start_date")].toString(), Qt::ISODate);
        p.endDate = QDateTime::fromString(o[QStringLiteral("end_date")].toString(), Qt::ISODate);
        p.comment = o[QStringLiteral("comment")].toString();
        p.parentId = -1;

        if (p.designation.isEmpty() || !p.startDate.isValid() || !p.endDate.isValid())
        {
            m_db.rollback();
            return DbResult::fail(QStringLiteral(
                "Invalid entry: designation='%1'").arg(p.designation));
        }

        QSqlQuery q(m_db);
        q.prepare(QStringLiteral(R"sql(
            INSERT INTO projects (designation, start_date, end_date, comment, parent_id, depth)
            VALUES (:des, :sd, :ed, :cmt, NULL, 0)
            ON CONFLICT (designation) DO UPDATE
              SET start_date = EXCLUDED.start_date,
                  end_date = EXCLUDED.end_date,
                  comment = EXCLUDED.comment
            RETURNING id
        )sql"));
        q.bindValue(QStringLiteral(":des"), p.designation);
        q.bindValue(QStringLiteral(":sd"),  p.startDate);
        q.bindValue(QStringLiteral(":ed"),  p.endDate);
        q.bindValue(QStringLiteral(":cmt"), p.comment);

        if (!q.exec())
        {
            m_db.rollback();
            return DbResult::fail(q.lastError().text());
        }

        q.next();
        designationToId[p.designation] = q.value(0).toInt();
        ++count;
    }


    for (const QJsonValue &v : arr)
    {
        const QJsonObject o = v.toObject();
        const QString parentDes = o[QStringLiteral("parent")].toString();

        if (parentDes.isEmpty())
            continue;

        const QString des = o[QStringLiteral("designation")].toString();

        if (!designationToId.contains(parentDes))
        {
            m_db.rollback();
            return DbResult::fail(QStringLiteral(
                "Parent '%1' not found for '%2'").arg(parentDes, des));
        }

        const int childId  = designationToId[des];
        const int parentId = designationToId[parentDes];
        const int depth = calcDepth(parentId);

        if (depth >= 6)
        {
            m_db.rollback();
            return DbResult::fail(QStringLiteral(
                "Depth overflow for '%1'").arg(des));
        }

        QSqlQuery q(m_db);
        q.prepare(QStringLiteral(
            "UPDATE projects SET parent_id = :pid, depth = :d WHERE id = :id"));
        q.bindValue(QStringLiteral(":pid"), parentId);
        q.bindValue(QStringLiteral(":d"),   depth);
        q.bindValue(QStringLiteral(":id"),  childId);
        q.exec();
    }

    m_db.commit();
    emit importCompleted(count);
    return DbResult::ok();
}

void DatabaseModule::onConnectRequested(const QString &host, int port,
                                        const QString &dbName,
                                        const QString &user, const QString &password)
{
    const auto r = connectToDatabase(host, port, dbName, user, password);
    if (!r.success)
        emit operationError(QStringLiteral("connect"), r.error);
}

void DatabaseModule::onDisconnectRequested() { disconnectDatabase(); }

void DatabaseModule::onFetchAllRequested()
{
    emit allProjectsFetched(fetchAll());
}

void DatabaseModule::onFetchDirectChildrenRequested(int parentId)
{
    emit directChildrenFetched(parentId, fetchDirectChildren(parentId));
}

void DatabaseModule::onFetchAllDescendantsRequested(int parentId)
{
    emit allDescendantsFetched(parentId, fetchAllDescendants(parentId));
}

void DatabaseModule::onFetchByIdRequested(int id)
{
    auto p = fetchById(id);
    if (p)
        emit projectFetched(*p);
    else
        emit operationError(QStringLiteral("fetchById"),
                            QStringLiteral("Not found: %1").arg(id));
}

void DatabaseModule::onInsertProjectRequested(const ProjectData &data)
{
    const auto r = insertProject(data);
    if (!r.success)
        emit operationError(QStringLiteral("insert"), r.error);
}

void DatabaseModule::onUpdateDatesRequested(int id,
                                            const QDateTime &start,
                                            const QDateTime &end)
{
    const auto r = updateDates(id, start, end);
    if (!r.success)
        emit operationError(QStringLiteral("updateDates"), r.error);
}

void DatabaseModule::onUpdateParentRequested(int id, int newParentId)
{
    const auto r = updateParent(id, newParentId);
    if (!r.success)
        emit operationError(QStringLiteral("updateParent"), r.error);
}

void DatabaseModule::onDeleteProjectRequested(int id)
{
    const auto r = deleteProject(id);
    if (!r.success)
        emit operationError(QStringLiteral("delete"), r.error);
}

void DatabaseModule::onImportFromJsonRequested(const QString &filePath)
{
    const auto r = importFromJson(filePath);
    if (!r.success)
        emit operationError(QStringLiteral("import"), r.error);
}

}
