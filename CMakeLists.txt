cmake_minimum_required(VERSION 3.16)
project(FlightReservationSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(SQLite3 REQUIRED)

add_executable(FlightReservationSystem
    main.cpp
    Domain.h
    Domain.cpp
    DatabaseManager.h
    DatabaseManager.cpp
    Controllers.h
    Controllers.cpp
    MainWindow.h
    MainWindow.cpp
)

target_link_libraries(FlightReservationSystem PRIVATE Qt6::Widgets SQLite::SQLite3)
