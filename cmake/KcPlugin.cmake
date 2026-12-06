# kc_add_plugin(<target>
#     PRODUCT_NAME "Display Name"
#     PLUGIN_CODE  Abcd            # 4 chars, unique per plugin
#     SOURCES      a.cpp b.cpp ...)
#
# One call per plugin. Everything shared (company info, formats, JUCE modules,
# compile flags, the kc_core module) lives here so each plugin stays tiny.
function(kc_add_plugin target)
    cmake_parse_arguments(ARG "" "PRODUCT_NAME;PLUGIN_CODE" "SOURCES" ${ARGN})

    if(NOT ARG_PRODUCT_NAME OR NOT ARG_PLUGIN_CODE)
        message(FATAL_ERROR "kc_add_plugin(${target}) needs PRODUCT_NAME and PLUGIN_CODE")
    endif()

    string(TOLOWER "${target}" _bundle_suffix)

    juce_add_plugin(${target}
        COMPANY_NAME             "${KC_COMPANY_NAME}"
        BUNDLE_ID                "${KC_BUNDLE_PREFIX}.${_bundle_suffix}"
        PLUGIN_MANUFACTURER_CODE ${KC_MANUFACTURER_CODE}
        PLUGIN_CODE              ${ARG_PLUGIN_CODE}
        PRODUCT_NAME             "${ARG_PRODUCT_NAME}"
        FORMATS                  ${KC_FORMATS}
        IS_SYNTH                 FALSE
        NEEDS_MIDI_INPUT         FALSE
        NEEDS_MIDI_OUTPUT        FALSE
        IS_MIDI_EFFECT           FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD  ${KC_COPY_PLUGINS}
        VST3_CATEGORIES          Fx
    )

    target_sources(${target} PRIVATE ${ARG_SOURCES})

    target_compile_definitions(${target}
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
    )

    target_link_libraries(${target}
        PRIVATE
            kc_core
            kc_assets
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endfunction()
