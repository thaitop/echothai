add_executable(ReadAloudPcmTest
  ReadAloudPcmTest.cpp
  ${REPO_ROOT}/src/readaloud/PcmRing.cpp
  ${REPO_ROOT}/src/readaloud/Resampler.cpp
)
target_link_libraries(ReadAloudPcmTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(ReadAloudPcmTest)
