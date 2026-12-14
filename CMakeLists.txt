cmake_minimum_required(VERSION 3.10)
project(yizhan_4k_firmware VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(yizhan_probe
    src/main.cpp
)
target_include_directories(yizhan_probe PRIVATE include)
target_compile_options(yizhan_probe PRIVATE -Wall -Wextra -O2)
target_link_libraries(yizhan_probe PRIVATE dl pthread)

add_executable(yizhan_app
    src/app.cpp
)
target_include_directories(yizhan_app PRIVATE include)
target_compile_options(yizhan_app PRIVATE -Wall -Wextra -O2)
target_link_libraries(yizhan_app PRIVATE dl pthread)

add_executable(yizhan_flash
    src/flash.cpp
)
target_compile_options(yizhan_flash PRIVATE -Wall -Wextra -O2)

add_executable(yizhan_engine
    src/engine_main.cpp
    src/engine_pipeline.cpp
    src/engine_recorder.cpp
    src/engine_uvc.cpp
    src/engine_hid.cpp
)
target_include_directories(yizhan_engine PRIVATE include)
target_compile_options(yizhan_engine PRIVATE -Wall -Wextra -O2)
target_link_libraries(yizhan_engine PRIVATE dl pthread)
