cmake_minimum_required(VERSION 4.0)

project(dwmstatus)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_executable(dwmstatus)
target_compile_features(dwmstatus PRIVATE cxx_std_20)
target_sources(dwmstatus PRIVATE 
    dwmstatus.cpp
    util.cpp
)
target_link_libraries(dwmstatus PRIVATE X11)
target_compile_options(dwmstatus PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -O2
    -g
)

install(TARGETS dwmstatus
    RUNTIME DESTINATION bin
)



