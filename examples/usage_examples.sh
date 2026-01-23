#!/bin/bash

# Build the project
make clean
make

echo "--- Basic Listing ---"
./ls

echo -e "\n--- Long Format ---"
./ls -l

echo -e "\n--- All Files (Hidden) ---"
./ls -a

echo -e "\n--- Recursive src/ ---"
./ls -R src

echo -e "\n--- Sorted by Time (Newest First) ---"
./ls -lt src

echo -e "\n--- Human Readable Sizes ---"
./ls -lh
