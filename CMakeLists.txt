
cmake_minimum_required(VERSION 3.20)

project(Droidlet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies
find_package(gRPC CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)

if(NOT TARGET protobuf::libprotobuf)
    find_package(Protobuf REQUIRED)
endif()

# Generated protobuf files
set(PROTO_SRCS
    src/generated/emulator_controller.pb.cc
    src/generated/emulator_controller.grpc.pb.cc
)

set(PROTO_HDRS
    src/generated/emulator_controller.grpc.pb.h
    src/generated/emulator_controller.pb.h
)

# Protobuf static library
add_library(droidlet_proto STATIC
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

target_include_directories(droidlet_proto PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/generated
    ${CMAKE_CURRENT_SOURCE_DIR}/src/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(droidlet_proto PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

file(GLOB_RECURSE DROIDLET_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# Main application
add_executable(droidlet
    "${DROIDLET_SOURCES}"
)

target_link_libraries(droidlet PRIVATE
    droidlet_proto
    SDL3::SDL3
)

# Put executable in build directory
set_target_properties(droidlet PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

# Copy config.json into build directory
configure_file(
    "${CMAKE_SOURCE_DIR}/config.json"
    "${CMAKE_BINARY_DIR}/config.json"
    COPYONLY
)
