cmake_minimum_required(VERSION 3.25)

project(cpponly VERSION 0.5.0 LANGUAGES CXX)

option(CPPONLY_BUILD_TESTS "Build the cpponly test suite" ${PROJECT_IS_TOP_LEVEL})
option(CPPONLY_INSTALL "Generate the cpponly install and package config" ${PROJECT_IS_TOP_LEVEL})
option(CPPONLY_BUILD_FUZZERS "Build libFuzzer targets (Clang only)" OFF)

if(PROJECT_IS_TOP_LEVEL AND NOT WIN32)
    set(CPPONLY_CLI_DEFAULT ON)
else()
    set(CPPONLY_CLI_DEFAULT OFF)
endif()
option(CPPONLY_BUILD_CLI "Build the only command line tool" ${CPPONLY_CLI_DEFAULT})
set(CPPONLY_SKELETON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/skeleton" CACHE PATH "Website skeleton copied by only new")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(cmake/Dependencies.cmake)

if(CPPONLY_INSTALL AND CPPONLY_FETCHED_DEPENDENCIES)
    message(WARNING "Install rules are off because Boost or nlohmann_json were downloaded; install them to get an installable cpponly")
    set(CPPONLY_INSTALL OFF)
endif()

add_library(cpponly
    src/AccessLogMiddleware.cpp
    src/App.cpp
    src/Auth.cpp
    src/BeastServer.cpp
    src/Clock.cpp
    src/Bytes.cpp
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
    src/db/MySqlJobStore.cpp
    src/db/MySqlSessionStore.cpp
    src/db/Query.cpp
    src/db/Value.cpp
    src/jobs/CronExpression.cpp
    src/jobs/JobRecord.cpp
    src/jobs/MemoryJobStore.cpp
    src/jobs/Queue.cpp
    src/jobs/Registry.cpp
    src/jobs/Schedule.cpp
    src/jobs/Time.cpp
    src/jobs/Worker.cpp
    src/uploads/ChunkedUploads.cpp
    src/uploads/CompletedUpload.cpp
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
