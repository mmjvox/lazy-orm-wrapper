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
