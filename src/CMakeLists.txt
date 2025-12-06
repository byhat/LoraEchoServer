cmake_minimum_required(VERSION 3.19)
project(LoraCmd LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core SerialPort)
qt_standard_project_setup()

qt_add_executable(LoraCmd
    main.cpp
    domain/EchoServer.hpp
    domain/EchoServer.cpp
)

target_link_libraries(LoraCmd PRIVATE
    Qt6::Core
    Qt6::SerialPort
    LoRaCore
)
