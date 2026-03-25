qt_add_library(gui STATIC
    GuiBackend.h
    GuiBackend.cpp
    ProjectTreeModel.h
    ProjectTreeModel.cpp
)

target_include_directories(gui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR})

target_link_libraries(gui PUBLIC
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    db
)
