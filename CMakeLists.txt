cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(VCPKG_TARGET_TRIPLET "x64-windows-custom" CACHE STRING "Custom vcpkg triplet")

project(PhotoCoverageAnalyzer LANGUAGES CXX VERSION 1.0.0)
set(PROJECT_FRIENDLY_NAME "Photo coverage analyzer")
add_compile_definitions(PROJECT_VERSION="${PROJECT_VERSION}" PROJECT_FRIENDLY_NAME="${PROJECT_FRIENDLY_NAME}")

find_package(wxWidgets CONFIG REQUIRED COMPONENTS core base gl)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(meshoptimizer CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB_RECURSE SOURCES
    src/*.cpp
    src/*.h
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        wx::core
        wx::base
	wx::gl
        glm::glm
        assimp::assimp
        meshoptimizer::meshoptimizer
        glad::glad
        OpenGL::GL
	appsdk
)

# Add Shaders to executable
file(GLOB SHADER_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*")

set(GENERATED_SHADER_HEADERS "")

foreach(shader ${SHADER_FILES})
    get_filename_component(shader_filename ${shader} NAME)
    set(output_header "${CMAKE_BINARY_DIR}/generated/${shader_filename}.h")

    add_custom_command(
        OUTPUT ${output_header}
        COMMAND ${CMAKE_COMMAND}
            -DINPUT_FILE=${shader}
            -DOUTPUT_FILE=${output_header}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake
        DEPENDS ${shader}
        COMMENT "Embedding shader ${shader_filename}"
    )

    list(APPEND GENERATED_SHADER_HEADERS ${output_header})
endforeach()

add_custom_target(embed_shaders DEPENDS ${GENERATED_SHADER_HEADERS})
add_dependencies(${PROJECT_NAME} embed_shaders)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_BINARY_DIR}/generated
)
# End Add Shaders to executable


target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if (MSVC)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(${PROJECT_NAME}
        PRIVATE
        resources/resources.rc
        resources/main.manifest
    )
    set_property(GLOBAL PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
endif()

add_subdirectory(sdk)
add_subdirectory(plugins/BlocksExchange)