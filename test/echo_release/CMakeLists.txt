add_executable(EchoReleaseTest EchoReleaseTest.cpp)

target_include_directories(EchoReleaseTest PRIVATE ../../src)

target_link_libraries(EchoReleaseTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(EchoReleaseTest)
