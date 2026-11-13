cmake_minimum_required(VERSION 3.25)
project(myDPet)

set(CMAKE_CXX_STANDARD 17)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
)
FetchContent_MakeAvailable(raylib)

add_executable(myDPet src/main.cpp)
target_link_libraries(myDPet PRIVATE raylib)

add_custom_command(TARGET myDPet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:myDPet>
        ${CMAKE_SOURCE_DIR}/myDPet
)