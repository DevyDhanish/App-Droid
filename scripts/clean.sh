#!/usr/bin/env zsh

echo "========CLEANING========"

rm -r CMakeFiles
rm droidlet
rm *.a
rm Makefile
rm CMakeCache.txt
rm cmake_install.cmake

cd build
rm -r *
cd ..


echo "========DONE========="