file(GLOB_RECURSE EDITOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_editor STATIC ${EDITOR_SOURCES})

target_include_directories(puzzle_editor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(puzzle_editor
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
        puzzle_classes
        puzzle_globals
        puzzle_script
)

if(WIN32)
    target_link_libraries(puzzle_editor PRIVATE shell32 ole32)
endif()