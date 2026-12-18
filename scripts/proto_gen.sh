#!/usr/bin/env zsh


mkdir src/generated
protoc -I=protos/ --cpp_out=src/generated --grpc_out=src/generated --plugin=protoc-gen-grpc="$(which grpc_cpp_plugin)" protos/emulator_controller.proto