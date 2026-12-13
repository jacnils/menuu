cmake_minimum_required(VERSION 3.18)
project(menuu VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WIN32)
    set(MENUU_DEFAULT_UNIX OFF)
else()
    set(MENUU_DEFAULT_UNIX ON)
endif()

option(X11 "Enable X11 support" ${MENUU_DEFAULT_UNIX})
option(WAYLAND "Enable Wayland support" ${MENUU_DEFAULT_UNIX})
option(IMLIB2 "Decode images with Imlib2 (many formats) instead of cairo (PNG only). Not used on Windows, which has its own decoders." ${MENUU_DEFAULT_UNIX})
option(FRIBIDI "Enable Fribidi support" ON)
option(XINERAMA "Enable Xinerama support" ${MENUU_DEFAULT_UNIX})

if(WIN32)
    set(X11 OFF)
    set(WAYLAND OFF)
    set(XINERAMA OFF)
endif()

include_directories(include)

if(APPLE)
    include_directories(/usr/local/include)
    link_directories(/usr/local/lib)
    set(WAYLAND OFF)
endif()

set(PROJECT_SOURCE_FILES
        src/image/cache.cpp
        src/image/loader.cpp
        src/layout/builtin.cpp
        src/layout/default.cpp
        src/layout/image.cpp
        src/layout/layout.cpp
        src/layout/parse.cpp
        src/py/canvas.cpp
        src/py/modules.cpp
        src/config/config.cpp
        src/regex/regex.c
        src/arg.cpp
        src/argv.cpp
        src/draw.cpp
        src/history.cpp
        src/macros.cpp
        src/menuu.cpp
        src/match.cpp
        src/rtl.cpp
        src/schemes.cpp
        src/sort.cpp
        src/stream.cpp
        src/functions.cpp
        src/config/load.cpp
        src/py/python.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED cairo)
pkg_check_modules(PANGO REQUIRED pango)
pkg_check_modules(PANGOCAIRO REQUIRED pangocairo)
find_library(M_LIB m)

find_package(Python3 REQUIRED COMPONENTS Development.Embed)

set(PROJECT_DEPENDENCIES
    ${CAIRO_LIBRARIES}
    ${PANGO_LIBRARIES}
    ${PANGOCAIRO_LIBRARIES}
    Python3::Python
)
if(M_LIB)
    list(APPEND PROJECT_DEPENDENCIES ${M_LIB})
endif()

set(MENUU_PYTHON_DIR "${CMAKE_INSTALL_PREFIX}/share/menuu/python")

set(BUILD_ARGS
    -DVERSION="${PROJECT_VERSION}"
    -DMENUU_PRIMITIVE_IMPL=1
    -DMENUU_PYTHON_DIR="${MENUU_PYTHON_DIR}"
)

if(WIN32)
    list(APPEND BUILD_ARGS
        -DMENUU_WINDOWS=1
        -DNOMINMAX
        -DWIN32_LEAN_AND_MEAN
    )
    list(APPEND PROJECT_DEPENDENCIES user32 gdi32 shell32 ole32 windowscodecs uuid)
    list(APPEND PROJECT_SOURCE_FILES
        src/win/binds.cpp
        src/win/client.cpp
        src/win/clipboard.cpp
        src/win/event.cpp
        src/win/init.cpp
        src/win/key.cpp
        src/win/mouse.cpp
        src/win/util.cpp
    )
endif()

if(X11)
    pkg_check_modules(X11 REQUIRED x11)
    pkg_check_modules(XRENDER REQUIRED xrender)
    list(APPEND PROJECT_DEPENDENCIES ${X11_LIBRARIES} ${XRENDER_LIBRARIES})
    list(APPEND BUILD_ARGS -DX11)
    list(APPEND BUILD_ARGS -DMENUU_PRIMITIVE_X11)
    list(APPEND PROJECT_SOURCE_FILES
        src/x11/client.cpp
        src/x11/clipboard.cpp
        src/x11/event.cpp
        src/x11/focus.cpp
        src/x11/init.cpp
        src/x11/key.cpp
        src/x11/mouse.cpp
        src/x11/xim.cpp
        src/x11/xrdb.cpp
    )
endif()

if(WAYLAND)
    pkg_check_modules(WAYLAND_CLIENT REQUIRED wayland-client)
    pkg_check_modules(WAYLAND_SCANNER REQUIRED wayland-scanner)
    pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols)
    pkg_check_modules(XKBCOMMON REQUIRED xkbcommon)
    list(APPEND PROJECT_DEPENDENCIES
        ${WAYLAND_CLIENT_LIBRARIES}
        ${WAYLAND_SCANNER_LIBRARIES}
        ${WAYLAND_PROTOCOLS_LIBRARIES}
        ${XKBCOMMON_LIBRARIES}
    )
    add_custom_command(
        OUTPUT protocols_generated
        COMMAND bash scripts/generate_wayland_c.sh
        DEPENDS scripts/generate_wayland_c.sh
    )
    list(APPEND PROJECT_SOURCE_FILES
        src/wl/wlr-layer-shell-unstable-v1-protocol.c
        src/wl/xdg-output-unstable-v1-protocol.c
        src/wl/xdg-shell-protocol.c
        src/wl/init.cpp
        src/wl/shm.cpp
        src/wl/wayland.cpp
    )
    list(APPEND BUILD_ARGS -DWAYLAND)
    list(APPEND BUILD_ARGS -DMENUU_PRIMITIVE_CANVAS)
endif()

if(IMLIB2 AND NOT WIN32)
    pkg_check_modules(IMLIB2 REQUIRED imlib2)
    list(APPEND PROJECT_DEPENDENCIES ${IMLIB2_LIBRARIES})
    list(APPEND BUILD_ARGS -DMENUU_IMLIB2=1)
endif()

if(FRIBIDI)
    pkg_check_modules(FRIBIDI REQUIRED fribidi)
    list(APPEND PROJECT_DEPENDENCIES ${FRIBIDI_LIBRARIES})
    list(APPEND BUILD_ARGS -DRTL)
endif()

if(XINERAMA AND X11)
    pkg_check_modules(XINERAMA REQUIRED xinerama)
    list(APPEND PROJECT_DEPENDENCIES ${XINERAMA_LIBRARIES})
    list(APPEND BUILD_ARGS -DXINERAMA)
endif()

add_executable(${PROJECT_NAME} ${PROJECT_SOURCE_FILES})
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CAIRO_INCLUDE_DIRS}
    ${PANGO_INCLUDE_DIRS}
    ${PANGOCAIRO_INCLUDE_DIRS}
    ${X11_INCLUDE_DIRS}
    ${WAYLAND_CLIENT_INCLUDE_DIRS}
    ${WAYLAND_SCANNER_INCLUDE_DIRS}
    ${WAYLAND_PROTOCOLS_INCLUDE_DIRS}
    ${XKBCOMMON_INCLUDE_DIRS}
    ${IMLIB2_INCLUDE_DIRS}
    ${FRIBIDI_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_DEPENDENCIES})
target_compile_options(${PROJECT_NAME} PRIVATE ${BUILD_ARGS})

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)

    if(MSVC)
        target_link_options(${PROJECT_NAME} PRIVATE /ENTRY:mainCRTStartup)
    endif()
endif()

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)
if(NOT WIN32)
    install(FILES ${PROJECT_NAME}.1 TYPE MAN)
endif()

if(WIN32)
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/libmenuu/"
            DESTINATION libmenuu
            PATTERN "__pycache__" EXCLUDE
            PATTERN "*.pyc" EXCLUDE
    )
else()
    install(DIRECTORY libmenuu/libmenuu
            DESTINATION share/menuu/python
            PATTERN "__pycache__" EXCLUDE
    )
endif()

option(MENUU_BUILD_RUN "Build menuu_run" ON)
if (MENUU_BUILD_RUN)
    find_package(Threads REQUIRED)

    add_executable(menuu_run
            runner/main.cpp runner/app.cpp runner/config.cpp runner/platform.cpp
            runner/run.cpp runner/fm.cpp runner/desktop.cpp)

    target_link_libraries(menuu_run PRIVATE Threads::Threads)

    if(WIN32)
        target_link_libraries(menuu_run PRIVATE shell32 ole32 gdi32 uuid)

        if(MSVC)
            target_compile_options(menuu_run PRIVATE /utf-8 /W3)
            target_compile_definitions(menuu_run PRIVATE _CRT_SECURE_NO_WARNINGS)
            target_link_options(menuu_run PRIVATE /ENTRY:mainCRTStartup)
        endif()

        set_target_properties(menuu_run PROPERTIES WIN32_EXECUTABLE ON)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(menuu_run PRIVATE -Wall -Wextra)
    endif()

    install(TARGETS menuu_run RUNTIME DESTINATION bin)
endif()