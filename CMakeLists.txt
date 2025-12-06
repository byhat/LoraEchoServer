cmake_minimum_required(VERSION 3.19)
project(LoraEchoServer)

add_subdirectory(thirdparty)
add_subdirectory(src)

include(GNUInstallDirs)
install(TARGETS LoraCmd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
