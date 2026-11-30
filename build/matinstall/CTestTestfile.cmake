# CMake generated Testfile for 
# Source directory: /mnt/c/Users/iris8/Downloads/yes/apps/matinstall
# Build directory: /mnt/c/Users/iris8/Downloads/yes/build/matinstall
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[matinstall]=] "/mnt/c/Users/iris8/Downloads/yes/build/matinstall/matinstall-tests")
set_tests_properties([=[matinstall]=] PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/Users/iris8/Downloads/yes/apps/matinstall/CMakeLists.txt;34;add_test;/mnt/c/Users/iris8/Downloads/yes/apps/matinstall/CMakeLists.txt;0;")
subdirs("matinstall-core")
