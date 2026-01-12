cmake_minimum_required(VERSION 3.16)
project(finance_ledger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(finance_app
    src/main.cpp
    src/cli.cpp
    src/finance_app.cpp
    src/storage.cpp
    src/report.cpp
    src/json_min.cpp
)

target_include_directories(finance_app PRIVATE include)
