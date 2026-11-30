# The panel as a picture, headless (Linux):  cmake -S tools/render -B build-render -DFB_JUCE_DIR=/path/to/JUCE
cmake_minimum_required(VERSION 3.22)
project(FBRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(FB_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(FB_JUCE_DIR)
    add_subdirectory(${FB_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(FB_SOURCES ${R}/swtd-remote/SwtdRemote.cpp ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/Art.cpp
    ${R}/dsp/franzbaer.c ${R}/dsp/params.c ${R}/dsp/params_data.c ${R}/dsp/presets.c)
juce_add_binary_data(FBRenderData SOURCES ${R}/fonts/DejaVuSansMono.ttf ${R}/fonts/DejaVuSansMono-Bold.ttf)
set(FB_DEFS
    JucePlugin_Name="MF FRANZBAER" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

juce_add_console_app(fb_render PRODUCT_NAME "fb_render")
target_sources(fb_render PRIVATE render.cpp ${FB_SOURCES})
target_include_directories(fb_render PRIVATE ${R}/dsp ${R}/src ${R}/swtd-remote ${R}/swtd-drag)
target_compile_definitions(fb_render PRIVATE ${FB_DEFS})
target_link_libraries(fb_render PRIVATE FBRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the window's size kept, the step buttons, the state (tools/render/ui_test.cpp)
juce_add_console_app(fb_ui_test PRODUCT_NAME "fb_ui_test")
target_sources(fb_ui_test PRIVATE ui_test.cpp ${FB_SOURCES})
target_include_directories(fb_ui_test PRIVATE ${R}/dsp ${R}/src ${R}/swtd-remote ${R}/swtd-drag)
target_compile_definitions(fb_ui_test PRIVATE ${FB_DEFS})
target_link_libraries(fb_ui_test PRIVATE FBRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the sound demo as a film (tools/render/demo.cpp): fb_demo out-dir, then mux frames.mp4 and audio.wav with ffmpeg
juce_add_console_app(fb_demo PRODUCT_NAME "fb_demo")
target_sources(fb_demo PRIVATE demo.cpp ${FB_SOURCES})
target_include_directories(fb_demo PRIVATE ${R}/dsp ${R}/src ${R}/swtd-remote ${R}/swtd-drag)
target_compile_definitions(fb_demo PRIVATE ${FB_DEFS})
target_link_libraries(fb_demo PRIVATE FBRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the sound demo as a reel (tools/render/reel.cpp): fb_reel out-dir [v|h]
juce_add_console_app(fb_reel PRODUCT_NAME "fb_reel")
target_sources(fb_reel PRIVATE reel.cpp ${FB_SOURCES})
target_include_directories(fb_reel PRIVATE ${R}/dsp ${R}/src ${R}/swtd-remote ${R}/swtd-drag)
target_compile_definitions(fb_reel PRIVATE ${FB_DEFS})
target_link_libraries(fb_reel PRIVATE FBRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)
