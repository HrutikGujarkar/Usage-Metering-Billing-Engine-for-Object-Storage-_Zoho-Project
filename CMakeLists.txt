cmake_minimum_required(VERSION 3.24)

project(usage_metering_billing_engine
  VERSION 0.1.0
  DESCRIPTION "Usage Metering & Billing Engine for Object Storage"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(UMB_ENGINE_BUILD_TESTS "Build unit tests" ON)

add_subdirectory(src)

if(UMB_ENGINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
