cmake_minimum_required(VERSION 3.20)
project(riscv_emulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(emulator
    src/main.cpp
    src/core/cpu/cpu.cpp
    src/core/bus/bus.cpp
    src/core/Assembler/Assembler.cpp
)

target_include_directories(emulator PRIVATE
    src/core/cpu
    src/core/bus
    src/core/Assembler
)