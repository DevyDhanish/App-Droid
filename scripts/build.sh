#!/usr/bin/env zsh

cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
cd build 
make
cd ..