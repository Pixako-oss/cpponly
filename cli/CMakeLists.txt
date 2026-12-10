add_library(cpponly_cli STATIC
    src/AddCommand.cpp
    src/AssetBuilder.cpp
    src/AssetsCommand.cpp
    src/CssMinifier.cpp
    src/JsMinifier.cpp
    src/MigrateCommand.cpp
    src/BuildCommand.cpp
    src/Cli.cpp
    src/KeyCommand.cpp
    src/Names.cpp
    src/NewCommand.cpp
    src/Process.cpp
    src/Project.cpp
    src/RunCommand.cpp
    src/SetupCommand.cpp
    src/Skeleton.cpp
)
target_include_directories(cpponly_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(cpponly_cli PUBLIC cpponly::cpponly nlohmann_json::nlohmann_json)
target_compile_definitions(cpponly_cli PRIVATE CPPONLY_SKELETON_SOURCE="${CPPONLY_SKELETON_DIR}" CPPONLY_SKELETON_INSTALLED="${CMAKE_INSTALL_FULL_DATADIR}/cpponly/skeleton" CPPONLY_SOURCE_ROOT="${PROJECT_SOURCE_DIR}")

add_executable(only src/main.cpp)
target_link_libraries(only PRIVATE cpponly_cli)
set_target_properties(only PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})
