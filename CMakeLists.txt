# Поставил версию 3.20, потому что CMake 4.1 еще не существует в природе :)
cmake_minimum_required(VERSION 3.20)
project(wiiu_sd_dummer)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(wiiu_sd_dummer main.cpp)

# === МАГИЯ СТАТИЧЕСКОЙ ЛИНКОВКИ ===

# Если ты компилируешь через MinGW / GCC (твой случай)
if(CMAKE_COMPILER_IS_GNUCXX OR MINGW)
    target_link_options(wiiu_sd_dummer PRIVATE
            "-static"
            "-static-libgcc"
            "-static-libstdc++"
    )
endif()

# На всякий случай, если вдруг переключишься на MSVC (компилятор Visual Studio)
if(MSVC)
    set_property(TARGET wiiu_sd_dummer PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()