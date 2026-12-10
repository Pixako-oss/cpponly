cmake_minimum_required(VERSION 3.25)

project(website VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CPPONLY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cpponly" CACHE PATH "cpponly source tree, the git submodule by default")

if(EXISTS "${CPPONLY_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory(${CPPONLY_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/cpponly EXCLUDE_FROM_ALL)
else()
    find_package(cpponly 0.3 CONFIG REQUIRED)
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
