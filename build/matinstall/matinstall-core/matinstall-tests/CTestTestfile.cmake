# CMake generated Testfile for 
# Source directory: /mnt/c/Users/iris8/Downloads/yes/tests/unit/installer
# Build directory: /mnt/c/Users/iris8/Downloads/yes/build/matinstall/matinstall-core/matinstall-tests
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[matinstall_core_tests]=] "/mnt/c/Users/iris8/Downloads/yes/build/matinstall/matinstall-core/matinstall-tests/matinstall_core_tests")
set_tests_properties([=[matinstall_core_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/CMakeLists.txt;17;add_test;/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/CMakeLists.txt;0;")
add_test([=[matinstall_core_cli_safety]=] "/usr/bin/python3.10" "/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/check_cli.py" "/mnt/c/Users/iris8/Downloads/yes/build/matinstall/matinstall-core/matinstall-core" "/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/../../../installer/matinstall-core/examples/answer.json")
set_tests_properties([=[matinstall_core_cli_safety]=] PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/CMakeLists.txt;21;add_test;/mnt/c/Users/iris8/Downloads/yes/tests/unit/installer/CMakeLists.txt;0;")
