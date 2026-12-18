add_executable(test_c_consumer test_c_consumer.c)
set_target_properties(test_c_consumer PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
target_link_libraries(test_c_consumer PRIVATE lazy-orm-wrapper::lazy-orm-wrapper)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_c_consumer PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME test_c_consumer COMMAND test_c_consumer)

add_executable(test_cpp_api test_cpp_api.cpp)
set_target_properties(test_cpp_api PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_link_libraries(test_cpp_api PRIVATE lazy-orm-wrapper::lazy-orm-wrapper)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_cpp_api PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME test_cpp_api COMMAND test_cpp_api)

add_executable(test_memory_audit
    test_memory_audit.cpp
    ../src/core.cpp
    ../src/variant.cpp
    ../src/result.cpp
    ../src/filter.cpp
    ../src/query.cpp
    ../src/raw_query.cpp
    ../src/join.cpp
    ../src/transaction.cpp
)
set_target_properties(test_memory_audit PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_compile_definitions(test_memory_audit PRIVATE
    LAZYORM_WRAPPER_BUILDING
    WRAPPER_VERSION="${PROJECT_VERSION}"
)
target_include_directories(test_memory_audit PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/src"
)
target_link_libraries(test_memory_audit PRIVATE lazyorm::lazyorm)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_memory_audit PRIVATE -Wall -Wextra -Wpedantic)
    set_source_files_properties(test_memory_audit.cpp PROPERTIES COMPILE_OPTIONS "-Werror")
endif()
add_test(NAME test_memory_audit COMMAND test_memory_audit)
