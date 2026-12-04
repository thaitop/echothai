add_executable(ReadAloudListeningTest
  ReadAloudListeningTest.cpp
  ${REPO_ROOT}/src/readaloud/ListeningScreen.cpp
)
target_link_libraries(ReadAloudListeningTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(ReadAloudListeningTest)
