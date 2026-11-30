# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles/matinstall-tests_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/matinstall-tests_autogen.dir/ParseCache.txt"
  "CMakeFiles/matinstall_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/matinstall_autogen.dir/ParseCache.txt"
  "matinstall-core/CMakeFiles/matinstall-core_autogen.dir/AutogenUsed.txt"
  "matinstall-core/CMakeFiles/matinstall-core_autogen.dir/ParseCache.txt"
  "matinstall-core/CMakeFiles/matinstall_core_autogen.dir/AutogenUsed.txt"
  "matinstall-core/CMakeFiles/matinstall_core_autogen.dir/ParseCache.txt"
  "matinstall-core/matinstall-core_autogen"
  "matinstall-core/matinstall-tests/CMakeFiles/matinstall_core_tests_autogen.dir/AutogenUsed.txt"
  "matinstall-core/matinstall-tests/CMakeFiles/matinstall_core_tests_autogen.dir/ParseCache.txt"
  "matinstall-core/matinstall-tests/matinstall_core_tests_autogen"
  "matinstall-core/matinstall_core_autogen"
  "matinstall-tests_autogen"
  "matinstall_autogen"
  )
endif()
