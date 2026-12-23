# ========================================================================= #
# Ejecutable principal: PuzzleEngine
# ========================================================================= #

file(GLOB MAIN_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/platform/windows/puzzle_engine.rc")
    list(APPEND MAIN_SOURCES "${CMAKE_SOURCE_DIR}/platform/windows/puzzle_engine.rc")
endif()

add_executable(${PROJECT_NAME} ${MAIN_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}
)

find_package(Threads REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE
    puzzle_options

    # Modulos internos del motor
    puzzle_editor
    puzzle_globals
    puzzle_core
    puzzle_classes
    puzzle_script
    puzzle_modules
    puzzle_platform

    # Dependencias graficas y de sistema
    glad
    glfw
    OpenGL::GL
    Threads::Threads
)