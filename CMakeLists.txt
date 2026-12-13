cmake_minimum_required(VERSION 3.21)
project(OSChatSystems LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The current implementation uses the Windows API and requires Windows.")
endif()

add_executable(os-chat WIN32 src/main.cpp)
target_compile_features(os-chat PRIVATE cxx_std_17)
target_compile_definitions(os-chat PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_link_libraries(os-chat PRIVATE ws2_32 user32 gdi32)
if(MSVC)
    target_compile_options(os-chat PRIVATE /W4 /permissive-)
endif()
