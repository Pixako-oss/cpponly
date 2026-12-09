cmake_minimum_required(VERSION 3.25)

project(website VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(cpponly 0.3 CONFIG QUIET)

set(CPPONLY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../cpponly" CACHE PATH "cpponly source tree used when no installed cpponly package is found")

if(NOT cpponly_FOUND)
    add_subdirectory(${CPPONLY_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/cpponly EXCLUDE_FROM_ALL)
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/Routes.cpp
    src/controllers/AuthController.cpp
    src/controllers/HomeController.cpp
    src/services/GuestbookService.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE src)
target_link_libraries(${PROJECT_NAME} PRIVATE cpponly::cpponly)
