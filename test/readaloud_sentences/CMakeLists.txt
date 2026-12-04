add_executable(ReadAloudSentencesTest
  ReadAloudSentencesTest.cpp
  ${REPO_ROOT}/src/readaloud/SentenceSplitter.cpp
)
target_link_libraries(ReadAloudSentencesTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(ReadAloudSentencesTest)
