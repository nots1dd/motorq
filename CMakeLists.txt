cmake_minimum_required(VERSION 3.30)
project(FleetManager LANGUAGES CXX VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Boost REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBPQXX REQUIRED libpqxx)

include_directories(
  ${LIBPQXX_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
)

add_executable(fleet_main
  main.cc
  src/DBMan.cpp
  src/VehicleRepo.cpp
  src/TelemetryRepo.cpp
  src/AlertService.cpp
  src/Analytics.cpp
)

target_include_directories(fleet_main PRIVATE ${CMAKE_SOURCE_DIR}/include)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -g")

target_link_libraries(fleet_main
  ${LIBPQXX_LIBRARIES}
  pthread
)
