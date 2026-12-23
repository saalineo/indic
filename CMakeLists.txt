cmake_minimum_required(VERSION 3.15)

project(indic VERSION 0.1.0 LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

add_library(indic STATIC src/indic.c)
add_library(indic::indic ALIAS indic)

target_compile_features(indic PUBLIC c_std_99)
target_include_directories(indic
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

add_library(indic_header_only INTERFACE)
add_library(indic::header_only ALIAS indic_header_only)
set_target_properties(indic_header_only PROPERTIES EXPORT_NAME header_only)
target_include_directories(indic_header_only
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

install(
    TARGETS indic indic_header_only
    EXPORT indicTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES indic.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/indic.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/indic.pc
    @ONLY
)
install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/indic.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/indicConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/indicConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/indic
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/indicConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/indicConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/indicConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/indic
)
install(
    EXPORT indicTargets
    FILE indicTargets.cmake
    NAMESPACE indic::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/indic
)

if(BUILD_TESTING)
    find_package(Threads REQUIRED)

    function(indic_add_c_test name)
        add_executable(${name} ${ARGN})
        target_link_libraries(${name} PRIVATE indic::header_only)
        set_target_properties(${name} PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    indic_add_c_test(indic_test tests/test.c)
    indic_add_c_test(indic_multifile tests/multifile_main.c tests/multifile_worker.c)
    indic_add_c_test(indic_terminal_config tests/terminal_config.c)
    indic_add_c_test(indic_force_tty tests/force_tty.c)
    indic_add_c_test(indic_force_color tests/force_color.c)
    indic_add_c_test(indic_progress_update tests/progress_update.c)
    indic_add_c_test(indic_runtime_flags tests/runtime_flags.c)
    indic_add_c_test(indic_signal_cleanup tests/signal_cleanup.c)
    indic_add_c_test(indic_styles tests/styles.c)
    indic_add_c_test(indic_spinner tests/spinner.c)
    indic_add_c_test(indic_cli_ui tests/cli_ui.c)

    add_executable(indic_context tests/context.c)
    target_link_libraries(indic_context PRIVATE indic::header_only Threads::Threads)
    set_target_properties(indic_context PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
    add_test(NAME indic_context COMMAND indic_context)

    add_executable(indic_multi tests/multi.c)
    target_link_libraries(indic_multi PRIVATE indic::header_only Threads::Threads)
    set_target_properties(indic_multi PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
    add_test(NAME indic_multi COMMAND indic_multi)

    add_executable(indic_cpp_raii tests/cpp_raii.cpp)
    target_link_libraries(indic_cpp_raii PRIVATE indic::header_only)
    add_test(NAME indic_cpp_raii COMMAND indic_cpp_raii)

    if(UNIX)
        indic_add_c_test(indic_pty tests/pty.c)
        find_library(INDIC_UTIL_LIB util)
        if(INDIC_UTIL_LIB)
            target_link_libraries(indic_pty PRIVATE ${INDIC_UTIL_LIB})
        endif()
    endif()
endif()
