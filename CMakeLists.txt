cmake_minimum_required(VERSION 3.21)
project(QuirewiseIcns VERSION 0.10.0 LANGUAGES C)

# Quirewise ICNS: standalone reader for the PNG-chunk subset of Apple ICNS.
# Read-only. ICNS was unwired in Image; this package is direct-probe only.
# Dependencies: quirewise-types (status) and quirewise-png (PNG payloads).

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(QUIREWISE_ICNS_BUILD_SHARED "Build as a shared library" OFF)

if(QUIREWISE_ICNS_BUILD_SHARED)
    set(QW_LIBRARY_TYPE SHARED)
else()
    set(QW_LIBRARY_TYPE STATIC)
endif()

# ------------------------------------------------------------ dependencies ---

if(NOT TARGET Quirewise::Types)
    if(QUIREWISE_TYPES_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_TYPES_SOURCE_DIR}"
                         "${CMAKE_CURRENT_BINARY_DIR}/quirewise-types")
    else()
        find_package(QuirewiseTypes CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Png)
    if(QUIREWISE_PNG_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_PNG_SOURCE_DIR}"
                         "${CMAKE_CURRENT_BINARY_DIR}/quirewise-png")
    else()
        find_package(QuirewisePng CONFIG REQUIRED)
    endif()
endif()

# --------------------------------------------------------------- library ----

add_library(quirewise_icns ${QW_LIBRARY_TYPE} src/icns.c)
add_library(Quirewise::Icns ALIAS quirewise_icns)
set_target_properties(quirewise_icns PROPERTIES
    EXPORT_NAME Icns
    OUTPUT_NAME quirewise_icns
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_VISIBILITY_PRESET hidden)
if(QUIREWISE_ICNS_BUILD_SHARED)
    target_compile_definitions(quirewise_icns
        PRIVATE QW_ICNS_EXPORTS
        PUBLIC QW_ICNS_BUILD_SHARED)
endif()
target_link_libraries(quirewise_icns PUBLIC Quirewise::Types Quirewise::Png)
target_compile_features(quirewise_icns PUBLIC c_std_11)
target_include_directories(quirewise_icns
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(quirewise_icns PRIVATE /W4)
else()
    target_compile_options(quirewise_icns PRIVATE -Wall -Wextra -Wpedantic
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes)
endif()

# --------------------------------------------------------------- install ----

install(TARGETS quirewise_icns EXPORT QuirewiseIcnsTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT QuirewiseIcnsTargets
    NAMESPACE Quirewise::
    FILE QuirewiseIcnsTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseIcns)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuirewiseIcnsConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseIcnsConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseIcns)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseIcnsConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseIcnsConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseIcnsConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseIcns)

# ----------------------------------------------------------------- tests ----

if(BUILD_TESTING)
    add_executable(quirewise_icns_test tests/icns_test.c)
    target_compile_features(quirewise_icns_test PRIVATE c_std_11)
    target_link_libraries(quirewise_icns_test PRIVATE Quirewise::Icns)
    add_test(NAME quirewise_icns_test COMMAND quirewise_icns_test)
endif()
