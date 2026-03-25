add_library(db STATIC
    IProjectRepository.h
    DatabaseModule.h
    DatabaseModule.cpp
)

target_include_directories(db PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR})

target_link_libraries(db PUBLIC
    Qt6::Core
    Qt6::Sql
)
