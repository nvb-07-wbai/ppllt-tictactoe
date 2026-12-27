cmake_minimum_required(VERSION 3.16)

project(PhatDaoTicTacToe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_SDL "Build with SDL2 GUI support" ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
if(NOT ENABLE_SDL)
    list(FILTER SOURCES EXCLUDE REGEX ".*/src/sdl/.*\\.cpp$")
endif()

add_executable(game ${SOURCES})

if(ENABLE_SDL)
    find_package(SDL2 REQUIRED)
    find_package(SDL2_ttf REQUIRED)
    find_package(SDL2_image REQUIRED)
    find_package(SDL2_mixer REQUIRED)

    target_include_directories(game PRIVATE ${SDL2_INCLUDE_DIRS})

    if(MINGW)
        target_link_libraries(game PRIVATE mingw32)
    endif()
    if(WIN32 AND TARGET SDL2::SDL2main)
        target_link_libraries(game PRIVATE SDL2::SDL2main)
    endif()

    target_link_libraries(game PRIVATE
        SDL2::SDL2
        SDL2_ttf::SDL2_ttf
        SDL2_image::SDL2_image
        SDL2_mixer::SDL2_mixer
    )
else()
    target_compile_definitions(game PRIVATE DISABLE_SDL)
endif()

if(MSVC)
    target_compile_options(game PRIVATE /W4 /O2 /utf-8)
else()
    target_compile_options(game PRIVATE
        -Wall
        -Wextra
        -O2
        -finput-charset=UTF-8
        -fexec-charset=UTF-8
    )
endif()

# Copy assets/ beside the built executable only if local media assets are present.
if(ENABLE_SDL AND EXISTS "${CMAKE_SOURCE_DIR}/assets/background")
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:game>/assets"
    )
endif()
