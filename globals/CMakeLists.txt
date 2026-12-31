file(GLOB_RECURSE GLOBALS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_globals STATIC ${GLOBALS_SOURCES})

target_include_directories(puzzle_globals PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(puzzle_globals
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
        puzzle_classes
)

if(NOT EMSCRIPTEN)
    target_link_libraries(puzzle_globals PUBLIC
        glad
        glfw
        OpenGL::GL
    )
endif()

if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
    find_package(X11 REQUIRED)
    target_link_libraries(puzzle_globals PRIVATE ${X11_LIBRARIES})
endif()