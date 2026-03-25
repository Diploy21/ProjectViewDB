#include "AppCore.h"

#include "../db/DatabaseModule.h"
#include "../gui/GuiBackend.h"
#include "../gui/ProjectTreeModel.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QDebug>

namespace ProjectDB {

AppCore::AppCore(QObject *parent)
    : QObject(parent)
    , m_dbModule(std::make_unique<DatabaseModule>())
    , m_guiBackend(std::make_unique<GuiBackend>())
    , m_engine(std::make_unique<QQmlApplicationEngine>())
{}

AppCore::~AppCore() = default;

bool AppCore::initialize()
{
    registerQmlTypes();

    wireModules();

    m_engine->rootContext()->setContextProperty(
        QStringLiteral("Backend"), m_guiBackend.get());

    m_engine->rootContext()->setContextProperty(
        QStringLiteral("TreeModel"), m_guiBackend->treeModel());

    const QUrl url(QStringLiteral("qrc:/qt/qml/ProjectDB/qml/Main.qml"));

    QObject::connect(m_engine.get(), &QQmlApplicationEngine::objectCreated,
                     this, [url](QObject *obj, const QUrl &objUrl) {
                         if (!obj && url == objUrl)
                             qFatal("Failed to load QML root");
                     }, Qt::QueuedConnection);

    m_engine->load(url);
    return !m_engine->rootObjects().isEmpty();
}

void AppCore::wireModules()
{
    auto *db  = m_dbModule.get();
    auto *gui = m_guiBackend.get();


    connect(gui, &GuiBackend::connectRequested,
            db,  &DatabaseModule::onConnectRequested);

    connect(gui, &GuiBackend::disconnectRequested,
            db,  &DatabaseModule::onDisconnectRequested);

    connect(gui, &GuiBackend::fetchAllRequested,
            db,  &DatabaseModule::onFetchAllRequested);

    connect(gui, &GuiBackend::updateDatesRequested,
            db,  &DatabaseModule::onUpdateDatesRequested);

    connect(gui, &GuiBackend::updateParentRequested,
            db,  &DatabaseModule::onUpdateParentRequested);

    connect(gui, &GuiBackend::deleteProjectRequested,
            db,  &DatabaseModule::onDeleteProjectRequested);

    connect(gui, &GuiBackend::importFromJsonRequested,
            db,  &DatabaseModule::onImportFromJsonRequested);


    connect(db,  &DatabaseModule::connected,
            gui, &GuiBackend::onConnected);

    connect(db,  &DatabaseModule::disconnected,
            gui, &GuiBackend::onDisconnected);

    connect(db,  &DatabaseModule::connectionError,
            gui, &GuiBackend::onConnectionError);

    connect(db,  &DatabaseModule::allProjectsFetched,
            gui, &GuiBackend::onAllProjectsFetched);

    connect(db,  &DatabaseModule::projectInserted,
            gui, &GuiBackend::onProjectInserted);

    connect(db,  &DatabaseModule::datesUpdated,
            gui, &GuiBackend::onDatesUpdated);

    connect(db,  &DatabaseModule::parentUpdated,
            gui, &GuiBackend::onParentUpdated);

    connect(db,  &DatabaseModule::projectDeleted,
            gui, &GuiBackend::onProjectDeleted);

    connect(db,  &DatabaseModule::importCompleted,
            gui, &GuiBackend::onImportCompleted);

    connect(db,  &DatabaseModule::operationError,
            gui, &GuiBackend::onOperationError);
}

void AppCore::registerQmlTypes()
{
    qRegisterMetaType<ProjectDB::ProjectData>();
    qRegisterMetaType<ProjectDB::ProjectList>();
    qRegisterMetaType<ProjectDB::DbResult>();

    qmlRegisterType<ProjectTreeModel>("ProjectDB", 1, 0, "ProjectTreeModel");
}

}
