file(GLOB VOICE_VTTS_C_SOURCES ${REPO_ROOT}/lib/Vtts/src/*.c)
add_executable(ReadAloudVoiceTest
  ReadAloudVoiceTest.cpp
  ${REPO_ROOT}/src/readaloud/VoiceFile.cpp
  ${VOICE_VTTS_C_SOURCES}
)
set_source_files_properties(${VOICE_VTTS_C_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
target_compile_definitions(ReadAloudVoiceTest PRIVATE CROSSPOINT_READ_ALOUD=1)
target_include_directories(ReadAloudVoiceTest PRIVATE ${REPO_ROOT}/lib/Vtts/src)
target_link_libraries(ReadAloudVoiceTest PRIVATE crosspoint_test_common GTest::gtest_main m)
gtest_discover_tests(ReadAloudVoiceTest)
