file(GLOB VTTS_SYNTH_C_SOURCES ${REPO_ROOT}/lib/Vtts/src/*.c)
add_executable(VttsSynthTest
  VttsSynthTest.cpp
  ${VTTS_SYNTH_C_SOURCES}
)
target_include_directories(VttsSynthTest PRIVATE ${REPO_ROOT}/lib/Vtts/src)
target_compile_definitions(VttsSynthTest PRIVATE
  VTTS_REF_PCM_PATH="${CMAKE_CURRENT_SOURCE_DIR}/ref_nam_sai.f32")
target_link_libraries(VttsSynthTest PRIVATE GTest::gtest_main m)
gtest_discover_tests(VttsSynthTest)
