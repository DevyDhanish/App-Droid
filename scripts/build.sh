#!/usr/bin/env zsh

cmake -S . -B build
cd build
make
cd ..