# file-format: 1.0.0
if(CMAKE_BUILD_TYPE STREQUAL "release_GCC_STM32C552CET6")
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE main.c main.h)
endif()
