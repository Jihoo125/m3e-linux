find_package(Qt6 REQUIRED COMPONENTS Test)

# The built Materialized QML module (libs/libm3-qt) lives in the shared build
# tree by default; override when the shell is configured elsewhere.
set(MAT_M3_IMPORT_PATH "${CMAKE_CURRENT_BINARY_DIR}/../../qml/qml" CACHE PATH
    "Directory containing the built Materialized QML module")
set(MAT_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

add_executable(workspace_client_test workspace_client_test.cpp ../workspace_client.cpp ../workspace_client.hpp)
target_include_directories(workspace_client_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(workspace_client_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME workspace_client_test COMMAND workspace_client_test)

set(SHELL_SOURCES
    ../application_model.cpp ../application_model.hpp
    ../notification_server.cpp ../notification_server.hpp
    ../theme_controller.cpp ../theme_controller.hpp
    ../device_backend.cpp ../device_backend.hpp
    ../power_backend.cpp ../power_backend.hpp
    ../workspace_client.cpp ../workspace_client.hpp)
add_executable(desktop_smoke_test desktop_smoke_test.cpp ${SHELL_SOURCES})
qt_add_resources(desktop_smoke_test shell_test_resources PREFIX /shell
    FILES ../Main.qml ../Panel.qml ../Launcher.qml ../QuickSettings.qml ../NotificationCenter.qml
          ../DesktopMenu.qml ../WorkspaceOsd.qml ../Overlay.qml ../VolumeOsd.qml)
target_include_directories(desktop_smoke_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(desktop_smoke_test PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus Qt6::Test matdbus)
add_test(NAME desktop_smoke_test COMMAND desktop_smoke_test)
set_tests_properties(workspace_client_test desktop_smoke_test PROPERTIES
    WORKING_DIRECTORY "${MAT_REPO_ROOT}"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;LIBGL_ALWAYS_SOFTWARE=1;QML2_IMPORT_PATH=${MAT_M3_IMPORT_PATH}")