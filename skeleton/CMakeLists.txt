cmake_minimum_required(VERSION 3.25)

project(website VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CPPONLY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cpponly" CACHE PATH "cpponly source tree, the git submodule by default")
set(CPPONLY_GIT_URL "https://github.com/Pixako-oss/cpponly.git" CACHE STRING "cpponly repository downloaded when there is no source tree or installed package")
set(CPPONLY_GIT_TAG "main" CACHE STRING "cpponly branch, tag or commit to download")

if(EXISTS "${CPPONLY_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory(${CPPONLY_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/cpponly EXCLUDE_FROM_ALL)
else()
    find_package(cpponly 0.5 CONFIG QUIET)
    if(NOT cpponly_FOUND)
        message(STATUS "cpponly not found, downloading ${CPPONLY_GIT_URL} at ${CPPONLY_GIT_TAG}")
        include(FetchContent)
        FetchContent_Declare(cpponly GIT_REPOSITORY ${CPPONLY_GIT_URL} GIT_TAG ${CPPONLY_GIT_TAG} GIT_SHALLOW ON)
        FetchContent_MakeAvailable(cpponly)
    endif()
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
