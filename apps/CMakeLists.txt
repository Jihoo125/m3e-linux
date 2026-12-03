# Alpha 0.1 application targets.
# matgallery is built by libs/libm3-qt, not added a second time here.
add_subdirectory(matcalc)
add_subdirectory(matcal)
add_subdirectory(matfiles)
add_subdirectory(matsettings)
add_subdirectory(matshot)
add_subdirectory(matsysmon)
add_subdirectory(matterminal)
add_subdirectory(mattext)
add_subdirectory(matview)
# The graphical installer wizard is developed in parallel; include it once present.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/matinstall/CMakeLists.txt")
    add_subdirectory(matinstall)
endif()
