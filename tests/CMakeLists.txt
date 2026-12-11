find_package(Catch2 3 REQUIRED)

add_executable(cpponly_tests
    AppTest.cpp
    AuthTest.cpp
    CacheTest.cpp
    ConfigTest.cpp
    FormsTest.cpp
    HardeningTest.cpp
    JobsTest.cpp
    LiveTest.cpp
    MiddlewareTest.cpp
    ModelTest.cpp
    MySqlTest.cpp
    QueryTest.cpp
    RequestTest.cpp
    RouterTest.cpp
    ServerTest.cpp
    UploadsTest.cpp
    SignerTest.cpp
    ViewTest.cpp
)
target_link_libraries(cpponly_tests PRIVATE cpponly::cpponly Catch2::Catch2WithMain ${CPPONLY_BOOST_LIBRARIES})
target_compile_definitions(cpponly_tests PRIVATE CPPONLY_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")

include(Catch)
catch_discover_tests(cpponly_tests PROPERTIES SKIP_RETURN_CODE 4)

if(CPPONLY_BUILD_CLI)
    add_executable(cpponly_cli_tests cli/CliTest.cpp)
    target_link_libraries(cpponly_cli_tests PRIVATE cpponly_cli Catch2::Catch2WithMain)
    target_compile_definitions(cpponly_cli_tests PRIVATE CPPONLY_SKELETON_FOR_TESTS="${CPPONLY_SKELETON_DIR}")
    catch_discover_tests(cpponly_cli_tests)
endif()
