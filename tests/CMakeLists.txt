add_executable(unit_tests
  billing_calculator_tests.cpp
)

target_compile_features(unit_tests PRIVATE cxx_std_20)

target_link_libraries(unit_tests PRIVATE engine)

find_package(Catch2  CONFIG REQUIRED)

target_link_libraries(unit_tests PRIVATE Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(unit_tests)
