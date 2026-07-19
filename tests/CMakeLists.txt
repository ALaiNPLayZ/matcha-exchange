add_executable(matcha_tests test_walking_skeleton.cpp)
target_link_libraries(matcha_tests PRIVATE matcha_core Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(matcha_tests)
