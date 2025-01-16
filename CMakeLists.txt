cmake_minimum_required(VERSION 3.30)
project(http_server C)

set(CMAKE_C_STANDARD 11)

add_executable(http_server main.c
        threadpool.c
        test.c
        server.c)
