add_executable(SoundVariantTest
    SoundVariantTest.cpp
    ${CMAKE_SOURCE_DIR}/src/Scripts/SoundVariant.cpp
)
target_include_directories(SoundVariantTest PRIVATE ${CMAKE_SOURCE_DIR}/src/Scripts)
add_test(NAME SoundVariantTest COMMAND SoundVariantTest)
