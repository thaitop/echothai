add_executable(ReadAloudBarTest
  ReadAloudBarTest.cpp
  ${REPO_ROOT}/src/readaloud/ReadAloudBar.cpp
)
target_link_libraries(ReadAloudBarTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(ReadAloudBarTest)
