cmake_minimum_required(VERSION 3.16)
project(BlocksExchangePlugin LANGUAGES CXX)

# Plugin as a shared library
add_library(${PROJECT_NAME} SHARED
    BlocksExchange.cpp
    BlocksExchange.h
)


# Export symbols
target_compile_definitions(${PROJECT_NAME} PRIVATE PLUGIN_EXPORTS)

# C++ standard
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)

find_package(tinyxml2 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        tinyxml2::tinyxml2
        glm::glm
	appsdk
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "blocks_exchange"
)

# Copy to target folder plugins/
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:PhotoCoverageAnalyzer>/plugins"
    COMMAND ${CMAKE_COMMAND} -E copy
            "$<TARGET_FILE:${PROJECT_NAME}>"
            "$<TARGET_FILE_DIR:PhotoCoverageAnalyzer>/plugins"
)
