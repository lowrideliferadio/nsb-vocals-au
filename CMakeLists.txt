cmake_minimum_required(VERSION 3.22)

project(NSBVocals VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(NSBVocalsAssets
    SOURCES
        Assets/nsbz_logo.png
        Assets/chassis_bg.png
        Assets/knob_steel_strip_65.png
        Assets/knob_gold_strip_65.png
        Assets/vu_bezel_gr.png
        Assets/vu_bezel_out.png
        Assets/vu_glass_overlay.png
        Assets/led_housing.png
        Assets/btn_auto_on.png
        Assets/btn_auto_off.png
        Assets/btn_bypass_on.png
        Assets/btn_bypass_off.png
        Assets/jewel_off.png
        Assets/jewel_green.png
        Assets/jewel_amber.png
        Assets/jewel_cyan.png
        Assets/rack_bolt.png
)

juce_add_plugin(NSBVocals
    COMPANY_NAME               "N.S.B Audio"
    BUNDLE_ID                  "com.nsbaudio.nsbvocals"
    IS_SYNTH                   FALSE
    NEEDS_MIDI_INPUT           FALSE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD    FALSE
    PLUGIN_MANUFACTURER_CODE   NSBv
    PLUGIN_CODE                NSBV
    FORMATS                    AU
    PRODUCT_NAME               "N.S.B Vocals"
    AU_MAIN_TYPE               kAudioUnitType_Effect
)

target_sources(NSBVocals
    PRIVATE
        Source/NSBVocalsDSP.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(NSBVocals
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(NSBVocals
    PRIVATE
        NSBVocalsAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
