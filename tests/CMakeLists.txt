# One smoke-test executable per plugin.
#
# Each test links the plugin's shared-code library and borrows its exact include
# paths and compile definitions, so the JUCE modules are compiled once (inside the
# plugin library) and the test sees the same configuration the plugin was built with.
foreach(plugin KcGain KcEq KcComp KcJuice)
    set(test_target ${plugin}_SmokeTest)
    add_executable(${test_target} PluginSmokeTest.cpp)
    target_include_directories(${test_target} PRIVATE $<TARGET_PROPERTY:${plugin},INCLUDE_DIRECTORIES>)
    target_compile_definitions(${test_target} PRIVATE $<TARGET_PROPERTY:${plugin},COMPILE_DEFINITIONS>)
    target_compile_options(${test_target} PRIVATE $<TARGET_PROPERTY:${plugin},COMPILE_OPTIONS>)
    target_link_libraries(${test_target} PRIVATE ${plugin})
    set_target_properties(${test_target} PROPERTIES FOLDER Tests)
    add_test(NAME ${test_target} COMMAND ${test_target})
endforeach()
