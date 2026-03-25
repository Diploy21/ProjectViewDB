qt6_add_executable(ProjectDB
    main.cpp
    AppCore.h
    AppCore.cpp
)


target_link_libraries(ProjectDB PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    db
    gui
)

set_target_properties(ProjectDB PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE    TRUE
)
