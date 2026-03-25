cmake_minimum_required(VERSION 3.21)
project(ProjectDB VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Quick
    Sql
    Network
    Qml
)

qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(db)
add_subdirectory(gui)
add_subdirectory(core)

set_source_files_properties(qml/Style.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt6_add_qml_module(ProjectDB
    URI "ProjectDB"
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ConnectionBar.qml
        qml/ProjectTree.qml
        qml/ProjectEditor.qml
        qml/StatusBar.qml
        qml/Style.qml
)

target_include_directories(ProjectDB PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

