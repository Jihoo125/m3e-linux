cmake_minimum_required(VERSION 3.22)
project(MaterializedInstaller LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
option(MAT_ENABLE_TESTS "Build component unit tests" ON)
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Qml Quick)

# Wrap the existing safe installer engine. When the root tree builds it too
# (MAT_ENABLE_INSTALLER), reuse that target instead of adding it twice; a plain
# "if(NOT TARGET ...)" is unreliable here because the nested project() above
# starts a new directory scope.
if(NOT TARGET matinstall_core AND NOT MAT_ENABLE_INSTALLER)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../installer/matinstall-core"
                     "${CMAKE_CURRENT_BINARY_DIR}/matinstall-core")
endif()

add_executable(matinstall main.cpp install_backend.cpp install_backend.hpp)
qt_add_resources(matinstall resources PREFIX /matinstall FILES
    Main.qml
    WelcomePage.qml
    DiskPage.qml
    OptionsPage.qml
    SummaryPage.qml
    ConfirmPage.qml
    ProgressPage.qml
    DonePage.qml)
target_link_libraries(matinstall PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick matinstall_core)

if(MAT_ENABLE_TESTS)
    enable_testing()
    add_executable(matinstall-tests install_test.cpp install_backend.cpp install_backend.hpp)
    target_link_libraries(matinstall-tests PRIVATE Qt6::Core matinstall_core)
    add_test(NAME matinstall COMMAND matinstall-tests)
endif()