cmake_minimum_required(VERSION 3.25)
project(myDPet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
set(CMAKE_TLS_VERIFY OFF)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
)
FetchContent_MakeAvailable(raylib)

add_executable(myDPet src/main.cpp)
target_link_libraries(myDPet PRIVATE raylib)

if(WIN32)
    target_link_libraries(myDPet PRIVATE winmm gdi32 user32 shell32)
    set(COPIED_EXECUTABLE "${CMAKE_SOURCE_DIR}/myDPet.exe")
elseif(UNIX AND NOT APPLE)
    set(COPIED_EXECUTABLE "${CMAKE_SOURCE_DIR}/myDPet")
else()
    set(COPIED_EXECUTABLE "${CMAKE_SOURCE_DIR}/myDPet")
endif()

add_custom_command(TARGET myDPet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:myDPet>
        ${COPIED_EXECUTABLE}
)
