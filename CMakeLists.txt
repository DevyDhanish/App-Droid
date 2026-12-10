
cmake_minimum_required(VERSION 3.20)

project(Droidlet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(gRPC CONFIG REQUIRED)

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

set(BUILD_DIRS
    build/
)

# Build generated files into a static library
add_library(droidlet_proto STATIC
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

# Include generated headers
target_include_directories(droidlet_proto PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/generated
    ${CMAKE_CURRENT_SOURCE_DIR}/src/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link protobuf and gRPC
target_link_libraries(droidlet_proto PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

# Main application
add_executable(droidlet
    src/main.cpp
    src/ConfigReader.cpp
)

target_link_libraries(droidlet PRIVATE
    droidlet_proto
)
