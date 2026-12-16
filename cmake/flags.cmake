# file-format: 1.0.0
if(CMAKE_BUILD_TYPE STREQUAL "release_GCC_STM32C552CET6")
  set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES SUFFIX ".elf")
  target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC ${CPU_FLAGS})
  target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC "SHELL:-Os -fdata-sections -ffunction-sections -std=gnu11 -Wall -ftls-model=local-exec -fstack-usage --specs=nano.specs --specs=nosys.specs -g -Werror=implicit-function-declaration ${CC_SECURE}")
  target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC . generated/hal user_modifiable/_release_GCC_STM32C552CET6 ../../stm32cube/packs/STMicroelectronics/CMSIS/6.4.0/CMSIS/Core/Include ../../stm32cube/packs/STMicroelectronics/stm32c5xx_dfp/2.2.0/Include ../../stm32cube/packs/STMicroelectronics/stm32c5xx_hal_drivers/2.2.0/hal ../../stm32cube/packs/STMicroelectronics/stm32c5xx_hal_drivers/2.2.0/ll ../../stm32cube/packs/STMicroelectronics/stm32c5xx_hal_drivers/2.2.0/timebases)
  target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC STM32C552xx _RTE_)
  target_link_options(${CMAKE_PROJECT_NAME} PUBLIC -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections -Wl,--start-group -lc -lm -Wl,--end-group -static --specs=nano.specs --specs=nosys.specs ${CC_SECURE})
  target_link_options(${CMAKE_PROJECT_NAME} PUBLIC ${CPU_FLAGS})
endif()

# Clean .map and .elf file
set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_CLEAN_FILES "${CMAKE_SOURCE_DIR}/build/${CMAKE_BUILD_TYPE}/${CMAKE_PROJECT_NAME}.map")
set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_CLEAN_FILES "${CMAKE_SOURCE_DIR}/build/${CMAKE_BUILD_TYPE}/${CMAKE_PROJECT_NAME}.elf")