file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(puzzle_core STATIC ${CORE_SOURCES})

target_include_directories(puzzle_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(puzzle_core
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_classes
        glm::glm
)

if(NOT EMSCRIPTEN)
    target_link_libraries(puzzle_core PUBLIC glad)
endif()