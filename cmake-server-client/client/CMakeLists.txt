# Client executable
add_executable(client
    src/client.cpp
)

target_include_directories(client PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
