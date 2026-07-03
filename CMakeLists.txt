cmake_minimum_required(VERSION 3.25)

project(InferX VERSION 0.1.0 LANGUAGES CXX)

option(INFERX_BUILD_TESTS "Build InferX tests" ON)
option(INFERX_BUILD_BENCHMARKS "Build InferX benchmarks" ON)
option(INFERX_BUILD_APPS "Build InferX command-line applications" ON)
option(INFERX_ENABLE_FUZZING "Build Clang/libFuzzer targets" OFF)
set(INFERX_SANITIZER "none" CACHE STRING "Sanitizer: none, address, undefined, thread")
set_property(CACHE INFERX_SANITIZER PROPERTY STRINGS none address undefined thread)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerOptions)

find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)

add_library(inferx_core
    src/tensor/shape.cpp
    src/tensor/buffer.cpp
    src/tensor/tensor.cpp
    src/tensor/memory_arena.cpp
    src/operators/kernels.cpp
    src/graph/graph.cpp
    src/graph/executor.cpp
    src/model/model_loader.cpp
    src/model/model_registry.cpp
    src/security/crypto.cpp
    src/security/api_key_store.cpp
    src/security/rate_limiter.cpp
    src/service/inference_service.cpp
    src/observability/metrics.cpp
    src/observability/audit_logger.cpp)

add_library(InferX::Core ALIAS inferx_core)

target_compile_features(inferx_core PUBLIC cxx_std_23)
target_include_directories(inferx_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)
target_link_libraries(inferx_core PUBLIC OpenSSL::Crypto)
set_target_properties(inferx_core PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
inferx_set_project_warnings(inferx_core)
inferx_enable_sanitizer(inferx_core "${INFERX_SANITIZER}")


if(INFERX_ENABLE_FUZZING)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "INFERX_ENABLE_FUZZING requires Clang")
    endif()
    target_compile_options(inferx_core PRIVATE
        -fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
    target_link_options(inferx_core PRIVATE -fsanitize=address,undefined)
    add_executable(inferx-model-loader-fuzzer fuzz/model_loader_fuzzer.cpp)
    target_link_libraries(inferx-model-loader-fuzzer PRIVATE InferX::Core)
    target_compile_options(inferx-model-loader-fuzzer PRIVATE
        -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
    target_link_options(inferx-model-loader-fuzzer PRIVATE
        -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
endif()

if(INFERX_BUILD_APPS)
    add_executable(inferx-cli apps/cli/main.cpp)
    target_link_libraries(inferx-cli PRIVATE InferX::Core)
    inferx_set_project_warnings(inferx-cli)
    inferx_enable_sanitizer(inferx-cli "${INFERX_SANITIZER}")

    add_executable(inferx-model-inspector apps/model-inspector/main.cpp)
    target_link_libraries(inferx-model-inspector PRIVATE InferX::Core)
    inferx_set_project_warnings(inferx-model-inspector)
    inferx_enable_sanitizer(inferx-model-inspector "${INFERX_SANITIZER}")

    add_executable(inferx-server apps/server/main.cpp)
    target_link_libraries(inferx-server PRIVATE InferX::Core)
    inferx_set_project_warnings(inferx-server)
    inferx_enable_sanitizer(inferx-server "${INFERX_SANITIZER}")
endif()

if(INFERX_BUILD_BENCHMARKS)
    add_executable(inferx-matmul-benchmark benchmarks/matmul_benchmark.cpp)
    target_link_libraries(inferx-matmul-benchmark PRIVATE InferX::Core)
    inferx_set_project_warnings(inferx-matmul-benchmark)
    inferx_enable_sanitizer(inferx-matmul-benchmark "${INFERX_SANITIZER}")
endif()

include(CTest)
if(BUILD_TESTING AND INFERX_BUILD_TESTS)
    add_executable(inferx-tests tests/test_main.cpp)
    target_link_libraries(inferx-tests PRIVATE InferX::Core)
    target_compile_definitions(inferx-tests PRIVATE INFERX_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    inferx_set_project_warnings(inferx-tests)
    inferx_enable_sanitizer(inferx-tests "${INFERX_SANITIZER}")
    add_test(NAME inferx-unit-and-integration-tests COMMAND inferx-tests)
endif()

set(INFERX_INSTALL_TARGETS inferx_core)
if(INFERX_BUILD_APPS)
    list(APPEND INFERX_INSTALL_TARGETS inferx-cli inferx-model-inspector inferx-server)
endif()
install(TARGETS ${INFERX_INSTALL_TARGETS}
        EXPORT InferXTargets
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY models/ DESTINATION share/inferx/models)
