# Native test-only plugin; never shipped in the application payload.
juce_add_plugin(ShaderixFrameTestGain
    COMPANY_NAME "ShaderixFrame Tests" PLUGIN_MANUFACTURER_CODE ShFr PLUGIN_CODE SfTg
    FORMATS VST3 PRODUCT_NAME "ShaderixFrame Test Gain" IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(ShaderixFrameTestGain PRIVATE Gain.cpp)
target_compile_definitions(ShaderixFrameTestGain PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ShaderixFrameTestGain PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
