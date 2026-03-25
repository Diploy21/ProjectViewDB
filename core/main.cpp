#include "AppCore.h"
#include <QGuiApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setOrganizationName(QStringLiteral("ProjectDB"));
    app.setApplicationName(QStringLiteral("Project Database"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));

    ProjectDB::AppCore core;
    if (!core.initialize())
        return -1;

    return app.exec();
}
