cmake_minimum_required(VERSION 3.16)
project(FileMerger)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED gtkmm-4.0)

add_executable(file_merger main.cpp)
target_include_directories(file_merger PRIVATE ${GTKMM_INCLUDE_DIRS})
target_link_libraries(file_merger ${GTKMM_LIBRARIES})
target_compile_options(file_merger PRIVATE ${GTKMM_CFLAGS_OTHER})

# link with stdc++fs if needed (for older compilers)
find_library(STDCPPFS_LIBRARY stdc++fs)
if(STDCPPFS_LIBRARY)
    target_link_libraries(file_merger ${STDCPPFS_LIBRARY})
endif()