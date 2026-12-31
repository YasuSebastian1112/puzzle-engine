file(GLOB_RECURSE CLASSES_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_classes STATIC ${CLASSES_SOURCES})

target_include_directories(puzzle_classes PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external/stb
)

target_link_libraries(puzzle_classes
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_globals
        puzzle_core
        glm::glm
)

if(NOT EMSCRIPTEN)
    target_link_libraries(puzzle_classes PUBLIC glad)
endif()