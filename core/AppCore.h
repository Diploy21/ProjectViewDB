#pragma once

#include <QObject>
#include <QQmlApplicationEngine>
#include <memory>

namespace ProjectDB {

class DatabaseModule;
class GuiBackend;

class AppCore : public QObject {
    Q_OBJECT

public:
    explicit AppCore(QObject *parent = nullptr);
    ~AppCore() override;

    bool initialize();

private:
    void wireModules();
    void registerQmlTypes();

    std::unique_ptr<DatabaseModule>        m_dbModule;
    std::unique_ptr<GuiBackend>            m_guiBackend;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
};

}
