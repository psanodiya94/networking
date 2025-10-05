# Server executable
add_executable(server
    src/server.cpp
)

target_include_directories(server PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)