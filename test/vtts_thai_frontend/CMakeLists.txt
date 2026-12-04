file(GLOB VTTS_C_SOURCES ${REPO_ROOT}/lib/Vtts/src/*.c)
add_executable(VttsThaiFrontendTest
  VttsThaiFrontendTest.cpp
  ${VTTS_C_SOURCES}
)
target_include_directories(VttsThaiFrontendTest PRIVATE ${REPO_ROOT}/lib/Vtts/src)
target_compile_definitions(VttsThaiFrontendTest PRIVATE
  VTTS_GOLDEN_PATH="${CMAKE_CURRENT_SOURCE_DIR}/golden.tsv"
  VTTS_TH_EN_PATH="${CMAKE_CURRENT_SOURCE_DIR}/th_en.bin")
target_link_libraries(VttsThaiFrontendTest PRIVATE GTest::gtest_main m)
gtest_discover_tests(VttsThaiFrontendTest)
