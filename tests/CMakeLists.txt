include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(
    processing-lib-tests
    tests.cpp
    ${PROJECT_SOURCE_DIR}/lib/scheduler.h
    ${PROJECT_SOURCE_DIR}/lib/future_result.h
)

target_link_libraries(
    processing-lib-tests
    GTest::gtest_main
)


target_include_directories(processing-lib-tests
    PRIVATE 
    ${PROJECT_SOURCE_DIR}/lib
)

include(GoogleTest)

gtest_discover_tests(processing-lib-tests)