cmake_minimum_required(VERSION 3.16)
project(MaterializedShell LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick DBus)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
pkg_check_modules(XKBCOMMON REQUIRED IMPORTED_TARGET xkbcommon)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
if(NOT TARGET matdbus)
    add_subdirectory(../../libs/libmatdbus ${CMAKE_BINARY_DIR}/libmatdbus)
endif()
# The shell presents itself as a wlr-layer-shell background surface; generate
# the client protocol bindings from the compositor's protocol definition.
set(LAYER_SHELL_PROTOCOL "${CMAKE_CURRENT_SOURCE_DIR}/../../compositor/protocols/wlr-layer-shell-unstable-v1.xml")
# The layer-shell private code references xdg_popup_interface, so the xdg-shell
# client protocol code must be compiled and linked alongside it.
find_program(WAYLAND_PROTOCOLS_DIR NAMES wayland-protocols PATHS /usr/share/wayland-protocols /usr/local/share/wayland-protocols NO_DEFAULT_PATH)
set(XDG_SHELL_PROTOCOL "/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.h"
    COMMAND "${WAYLAND_SCANNER}" client-header "${XDG_SHELL_PROTOCOL}" "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.h"
    DEPENDS "${XDG_SHELL_PROTOCOL}")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.c"
    COMMAND "${WAYLAND_SCANNER}" private-code "${XDG_SHELL_PROTOCOL}" "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.c"
    DEPENDS "${XDG_SHELL_PROTOCOL}")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.h"
    COMMAND "${WAYLAND_SCANNER}" client-header "${LAYER_SHELL_PROTOCOL}" "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.h"
    DEPENDS "${LAYER_SHELL_PROTOCOL}")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.c"
    COMMAND "${WAYLAND_SCANNER}" private-code "${LAYER_SHELL_PROTOCOL}" "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.c"
    DEPENDS "${LAYER_SHELL_PROTOCOL}")
add_executable(matshell main.cpp application_model.cpp application_model.hpp notification_server.cpp notification_server.hpp power_backend.cpp power_backend.hpp theme_controller.cpp theme_controller.hpp device_backend.cpp device_backend.hpp workspace_client.cpp workspace_client.hpp layer_shell.cpp layer_shell.hpp
    "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.h" "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-client-protocol.c"
    "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.h" "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.c")
qt_add_resources(matshell shell_resources PREFIX /shell FILES Main.qml Panel.qml Launcher.qml QuickSettings.qml NotificationCenter.qml DesktopMenu.qml WorkspaceOsd.qml Overlay.qml VolumeOsd.qml)
target_include_directories(matshell PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(matshell PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus matdbus PkgConfig::WAYLAND_CLIENT PkgConfig::XKBCOMMON)
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
