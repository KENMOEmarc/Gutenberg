cmake_minimum_required(VERSION 4.4)
project(Library_system C)

set(CMAKE_C_STANDARD 11)

include_directories(.)

add_executable(Library_system
        library.c
        library.h
        main.c)
