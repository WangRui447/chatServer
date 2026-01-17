#!/bin/bash

clear

if [ ! -d "build/" ]; then
  mkdir ./build
else
  rm -rf ./build/*
  /bin/echo -e "\e[33mclear build\e[0m"
fi

if [ ! -d "bin/" ]; then
  mkdir ./bin
else
  rm -rf ./bin/*
  /bin/echo -e "\e[33mclear bin\e[0m"
fi

cmake -S . -B ./build

cmake --build ./build -j4


# ./bin/ChatServer

# ./bin/ChatClient 127.0.0.1 8000