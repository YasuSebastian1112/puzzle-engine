file(GLOB_RECURSE MODULES_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_modules STATIC ${MODULES_SOURCES})

target_include_directories(puzzle_modules PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(puzzle_modules
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
)