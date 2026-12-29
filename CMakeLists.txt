cmake_minimum_required(VERSION 3.20)

project(SmartFinder VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Main application
add_executable(smartfinder
    src/main.c
    src/common/data_structures/dynamic_array.c
    src/common/data_structures/hash_table.c
    src/common/metadata/directory_catalogue.c
    src/common/metadata/file_catalogue.c
)

target_include_directories(smartfinder PRIVATE include)

target_compile_options(smartfinder PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Unit tests
enable_testing()

# Test for dynamic array
add_executable(test_dynamic_array
    tests/test_dynamic_array.c
    src/common/data_structures/dynamic_array.c
)

target_include_directories(test_dynamic_array PRIVATE include)

target_compile_options(test_dynamic_array PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -UNDEBUG
)

add_test(NAME dynamic_array COMMAND test_dynamic_array)

# Test for hash table
add_executable(test_hash_table
    tests/test_hash_table.c
    src/common/data_structures/hash_table.c
)

target_include_directories(test_hash_table PRIVATE include)

target_compile_options(test_hash_table PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -UNDEBUG
)

add_test(NAME hash_table COMMAND test_hash_table)

# Test for directory catalogue
add_executable(test_directory_catalogue
    tests/test_directory_catalogue.c
    src/common/metadata/directory_catalogue.c
    src/common/data_structures/dynamic_array.c
    src/common/data_structures/hash_table.c
)

target_include_directories(test_directory_catalogue PRIVATE include)

target_compile_options(test_directory_catalogue PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -UNDEBUG
)

add_test(NAME directory_catalogue COMMAND test_directory_catalogue)

# Test for file catalogue
add_executable(test_file_catalogue
    tests/test_file_catalogue.c
    src/common/metadata/file_catalogue.c
    src/common/data_structures/dynamic_array.c
    src/common/data_structures/hash_table.c
)

target_include_directories(test_file_catalogue PRIVATE include)

target_compile_options(test_file_catalogue PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -UNDEBUG
)

add_test(NAME file_catalogue COMMAND test_file_catalogue)

# Benchmarks

# Benchmark for dynamic array
add_executable(benchmark_dynamic_array
    benchmarks/benchmark_dynamic_array.c
    src/common/data_structures/dynamic_array.c
)

target_include_directories(benchmark_dynamic_array PRIVATE include)

target_compile_options(benchmark_dynamic_array PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)


# Benchmark for hash table
add_executable(benchmark_hash_table
    benchmarks/benchmark_hash_table.c
    src/common/data_structures/hash_table.c
)

target_include_directories(benchmark_hash_table PRIVATE include)

target_compile_options(benchmark_hash_table PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Benchmark for directory catalogue
add_executable(benchmark_directory_catalogue
    benchmarks/benchmark_directory_catalogue.c
    src/common/metadata/directory_catalogue.c
    src/common/data_structures/dynamic_array.c
    src/common/data_structures/hash_table.c
)

target_include_directories(benchmark_directory_catalogue PRIVATE include)

target_compile_options(benchmark_directory_catalogue PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Benchmark for file catalogue
add_executable(benchmark_file_catalogue
    benchmarks/benchmark_file_catalogue.c
    src/common/metadata/file_catalogue.c
    src/common/data_structures/dynamic_array.c
    src/common/data_structures/hash_table.c
)

target_include_directories(benchmark_file_catalogue PRIVATE include)

target_compile_options(benchmark_file_catalogue PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)