file(GLOB_RECURSE SCRIPT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_script STATIC ${SCRIPT_SOURCES})

target_include_directories(puzzle_script PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(puzzle_script
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
)