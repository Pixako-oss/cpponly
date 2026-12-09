cmake_minimum_required(VERSION 3.25)

project(cpponly VERSION 0.3.0 LANGUAGES CXX)

option(CPPONLY_BUILD_TESTS "Build the cpponly test suite" ${PROJECT_IS_TOP_LEVEL})
option(CPPONLY_INSTALL "Generate the cpponly install and package config" ${PROJECT_IS_TOP_LEVEL})
option(CPPONLY_BUILD_FUZZERS "Build libFuzzer targets (Clang only)" OFF)

if(PROJECT_IS_TOP_LEVEL AND NOT WIN32)
    set(CPPONLY_CLI_DEFAULT ON)
else()
    set(CPPONLY_CLI_DEFAULT OFF)
endif()
option(CPPONLY_BUILD_CLI "Build the only command line tool" ${CPPONLY_CLI_DEFAULT})
set(CPPONLY_SKELETON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../website" CACHE PATH "Website skeleton copied by only new")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(FetchContent)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Boost 1.83 REQUIRED CONFIG)
set(CPPONLY_BOOST_LIBRARIES Boost::headers)
if(Boost_VERSION VERSION_GREATER_EQUAL 1.85)
    find_package(Boost ${Boost_VERSION} EXACT REQUIRED CONFIG COMPONENTS charconv)
    list(APPEND CPPONLY_BOOST_LIBRARIES Boost::charconv)
endif()
find_package(nlohmann_json 3.11 REQUIRED CONFIG)
find_package(inja 3.5 CONFIG QUIET)

if(NOT inja_FOUND)
    set(INJA_USE_EMBEDDED_JSON OFF CACHE BOOL "" FORCE)
    set(INJA_INSTALL OFF CACHE BOOL "" FORCE)
    set(INJA_EXPORT OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(BUILD_BENCHMARK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(inja GIT_REPOSITORY https://github.com/pantor/inja.git GIT_TAG 7d1b4600b68595085a949743331c2e5673f511ea SYSTEM)
    FetchContent_MakeAvailable(inja)
endif()

add_library(cpponly
    src/AccessLogMiddleware.cpp
    src/App.cpp
    src/Auth.cpp
    src/BeastServer.cpp
    src/Clock.cpp
    src/Config.cpp
    src/Cookie.cpp
    src/CsrfMiddleware.cpp
    src/DotEnv.cpp
    src/Log.cpp
    src/MemorySessionStore.cpp
    src/Multipart.cpp
    src/Password.cpp
    src/Random.cpp
    src/RateLimitMiddleware.cpp
    src/Request.cpp
    src/Response.cpp
    src/Router.cpp
    src/SecureHeadersMiddleware.cpp
    src/Session.cpp
    src/SessionMiddleware.cpp
    src/Signer.cpp
    src/StaticFilesMiddleware.cpp
    src/UploadedFile.cpp
    src/UrlCodec.cpp
    src/Validator.cpp
    src/View.cpp
    src/db/Database.cpp
    src/db/Identifier.cpp
    src/db/MySqlConnection.cpp
    src/db/MySqlSessionStore.cpp
    src/db/Query.cpp
    src/db/Value.cpp
    src/live/Broadcaster.cpp
    src/live/EventStream.cpp
    src/live/LiveReload.cpp
)
add_library(cpponly::cpponly ALIAS cpponly)

target_compile_features(cpponly PUBLIC cxx_std_20)
target_include_directories(cpponly PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(cpponly PUBLIC nlohmann_json::nlohmann_json PRIVATE ${CPPONLY_BOOST_LIBRARIES} OpenSSL::SSL OpenSSL::Crypto Threads::Threads $<BUILD_INTERFACE:pantor::inja>)

if(MSVC)
    target_compile_options(cpponly PRIVATE /W4 /permissive-)
else()
    target_compile_options(cpponly PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wno-sign-conversion)
endif()

if(CPPONLY_BUILD_CLI)
    add_subdirectory(cli)
endif()

if(CPPONLY_INSTALL)
    include(CMakePackageConfigHelpers)
    install(TARGETS cpponly EXPORT cpponlyTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT cpponlyTargets NAMESPACE cpponly:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpponly)
    configure_package_config_file(cmake/cpponlyConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/cpponlyConfig.cmake INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpponly)
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/cpponlyConfigVersion.cmake COMPATIBILITY SameMinorVersion)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cpponlyConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/cpponlyConfigVersion.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cpponly)
    if(CPPONLY_BUILD_CLI)
        install(TARGETS only RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
        install(DIRECTORY ${CPPONLY_SKELETON_DIR}/ DESTINATION ${CMAKE_INSTALL_DATADIR}/cpponly/skeleton PATTERN "build" EXCLUDE PATTERN ".env" EXCLUDE PATTERN "README.md" EXCLUDE PATTERN "Dockerfile" EXCLUDE)
    endif()
endif()

if(CPPONLY_BUILD_FUZZERS)
    add_subdirectory(fuzz)
endif()

if(CPPONLY_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
