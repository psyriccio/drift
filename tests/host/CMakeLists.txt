cmake_minimum_required(VERSION 3.16)
project(drift_host_tests LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(DRIFT_FIRMWARE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware")
set(DRIFT_AUDIO_DIR "${DRIFT_FIRMWARE_DIR}/src/audio")
set(DRIFT_CONTROL_DIR "${DRIFT_FIRMWARE_DIR}/src/control")

add_library(drift_audio STATIC
    "${DRIFT_AUDIO_DIR}/audio_clock.c"
    "${DRIFT_AUDIO_DIR}/beat_clock.c"
    "${DRIFT_AUDIO_DIR}/delay.c"
    "${DRIFT_AUDIO_DIR}/event_queue.c"
    "${DRIFT_AUDIO_DIR}/factory_scenes.c"
    "${DRIFT_AUDIO_DIR}/generative.c"
    "${DRIFT_AUDIO_DIR}/harmonic_field.c"
    "${DRIFT_AUDIO_DIR}/harmonic_performer.c"
    "${DRIFT_AUDIO_DIR}/harmonic_voice.c"
    "${DRIFT_AUDIO_DIR}/metronome.c"
    "${DRIFT_AUDIO_DIR}/modulation.c"
    "${DRIFT_AUDIO_DIR}/oscillator.c"
    "${DRIFT_AUDIO_DIR}/pattern_variation.c"
    "${DRIFT_AUDIO_DIR}/performance_macros.c"
    "${DRIFT_AUDIO_DIR}/percussion.c"
    "${DRIFT_AUDIO_DIR}/quality_profile.c"
    "${DRIFT_AUDIO_DIR}/scene.c"
    "${DRIFT_AUDIO_DIR}/scene_transfer.c"
    "${DRIFT_AUDIO_DIR}/reverb.c"
    "${DRIFT_AUDIO_DIR}/master.c"
    "${DRIFT_AUDIO_DIR}/sequencer.c"
    "${DRIFT_AUDIO_DIR}/svf.c"
    "${DRIFT_AUDIO_DIR}/texture.c"
    "${DRIFT_AUDIO_DIR}/tone.c"
    "${DRIFT_AUDIO_DIR}/transport.c")
target_include_directories(drift_audio PUBLIC "${DRIFT_FIRMWARE_DIR}/src")

if(MSVC)
    target_compile_options(drift_audio PRIVATE /W4 /WX)
else()
    target_compile_options(drift_audio PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_tone_tests test_tone.c)
target_link_libraries(drift_tone_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_tone_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_tone_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_tone_render render_tone.c)
target_link_libraries(drift_tone_render PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_tone_render PRIVATE /W4 /WX)
else()
    target_compile_options(drift_tone_render PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_scheduler_tests test_scheduler.c)
target_link_libraries(drift_scheduler_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_scheduler_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scheduler_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_sequencer_tests test_sequencer.c)
target_link_libraries(drift_sequencer_tests PRIVATE drift_audio)

add_executable(drift_generative_tests test_generative.c)
target_link_libraries(drift_generative_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_generative_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_generative_tests PRIVATE -Wall -Wextra -Werror)
endif()
if(MSVC)
    target_compile_options(drift_sequencer_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_sequencer_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_harmonic_tests test_harmonic.c)
target_link_libraries(drift_harmonic_tests PRIVATE drift_audio)

add_executable(drift_field_tests test_field.c)
target_link_libraries(drift_field_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_field_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_field_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_performer_tests test_performer.c)
target_link_libraries(drift_performer_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_performer_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_performer_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_filter_tests test_filter.c)
target_link_libraries(drift_filter_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_filter_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_filter_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_texture_tests test_texture.c)
target_link_libraries(drift_texture_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_texture_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_texture_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_delay_tests test_delay.c)
target_link_libraries(drift_delay_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_delay_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_delay_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_reverb_tests test_reverb.c)
target_link_libraries(drift_reverb_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_reverb_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_reverb_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_master_tests test_master.c)
target_link_libraries(drift_master_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_master_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_master_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_variation_tests test_variation.c)
target_link_libraries(drift_variation_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_variation_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_variation_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_modulation_tests test_modulation.c)
target_link_libraries(drift_modulation_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_modulation_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_modulation_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_quality_tests test_quality_profile.c)
target_link_libraries(drift_quality_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_quality_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_quality_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_scene_tests test_scene.c)
target_link_libraries(drift_scene_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_scene_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scene_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_scene_transfer_tests test_scene_transfer.c)
target_link_libraries(drift_scene_transfer_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_scene_transfer_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scene_transfer_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_scene_render render_scene.c)
target_link_libraries(drift_scene_render PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_scene_render PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scene_render PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_performance_tests test_performance_macros.c)
target_link_libraries(drift_performance_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_performance_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_performance_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_percussion_tests test_percussion.c)
target_link_libraries(drift_percussion_tests PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_percussion_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_percussion_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_percussion_render render_percussion.c)
target_link_libraries(drift_percussion_render PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_percussion_render PRIVATE /W4 /WX)
else()
    target_compile_options(drift_percussion_render PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_texture_render render_texture.c)
target_link_libraries(drift_texture_render PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_texture_render PRIVATE /W4 /WX)
else()
    target_compile_options(drift_texture_render PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_drone_render render_drone.c)
target_link_libraries(drift_drone_render PRIVATE drift_audio)
if(MSVC)
    target_compile_options(drift_drone_render PRIVATE /W4 /WX)
else()
    target_compile_options(drift_drone_render PRIVATE -Wall -Wextra -Werror)
endif()
if(MSVC)
    target_compile_options(drift_harmonic_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_harmonic_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_library(drift_scene_store STATIC "${DRIFT_CONTROL_DIR}/scene_store.c")
target_link_libraries(drift_scene_store PUBLIC drift_audio)
if(MSVC)
    target_compile_options(drift_scene_store PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scene_store PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_scene_store_tests test_scene_store.c)
target_link_libraries(drift_scene_store_tests PRIVATE drift_scene_store)
if(MSVC)
    target_compile_options(drift_scene_store_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_scene_store_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_factory_scene_tests test_factory_scenes.c)
target_link_libraries(drift_factory_scene_tests PRIVATE drift_scene_store)
if(MSVC)
    target_compile_options(drift_factory_scene_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_factory_scene_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_library(drift_midi STATIC "${DRIFT_CONTROL_DIR}/ble_midi.c")
target_include_directories(drift_midi PUBLIC "${DRIFT_FIRMWARE_DIR}/src")
if(MSVC)
    target_compile_options(drift_midi PRIVATE /W4 /WX)
else()
    target_compile_options(drift_midi PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_midi_tests test_ble_midi.c)
target_link_libraries(drift_midi_tests PRIVATE drift_midi)
if(MSVC)
    target_compile_options(drift_midi_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_midi_tests PRIVATE -Wall -Wextra -Werror)
endif()

add_library(drift_protocol STATIC
    "${DRIFT_CONTROL_DIR}/drift_protocol.c"
    "${DRIFT_AUDIO_DIR}/quality_profile.c")
target_include_directories(drift_protocol PUBLIC "${DRIFT_FIRMWARE_DIR}/src")
if(MSVC)
    target_compile_options(drift_protocol PRIVATE /W4 /WX)
else()
    target_compile_options(drift_protocol PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(drift_protocol_tests test_protocol.c)
target_link_libraries(drift_protocol_tests PRIVATE drift_protocol)
if(MSVC)
    target_compile_options(drift_protocol_tests PRIVATE /W4 /WX)
else()
    target_compile_options(drift_protocol_tests PRIVATE -Wall -Wextra -Werror)
endif()

enable_testing()
add_test(NAME tone_and_clock COMMAND drift_tone_tests)
add_test(NAME scheduler_and_transport COMMAND drift_scheduler_tests)
add_test(NAME control_protocol COMMAND drift_protocol_tests)
add_test(NAME harmonic_voice COMMAND drift_harmonic_tests)
add_test(NAME sequencer_lane COMMAND drift_sequencer_tests)
add_test(NAME harmonic_field COMMAND drift_field_tests)
add_test(NAME harmonic_performer COMMAND drift_performer_tests)
add_test(NAME resonant_filter COMMAND drift_filter_tests)
add_test(NAME ble_midi COMMAND drift_midi_tests)
add_test(NAME texture_engine COMMAND drift_texture_tests)
add_test(NAME percussion_engine COMMAND drift_percussion_tests)
add_test(NAME pattern_variations COMMAND drift_variation_tests)
add_test(NAME generative_variation COMMAND drift_generative_tests)
add_test(NAME delay_engine COMMAND drift_delay_tests)
add_test(NAME reverb_engine COMMAND drift_reverb_tests)
add_test(NAME master_engine COMMAND drift_master_tests)
add_test(NAME modulation_matrix COMMAND drift_modulation_tests)
add_test(NAME performance_macros COMMAND drift_performance_tests)
add_test(NAME quality_profiles COMMAND drift_quality_tests)
add_test(NAME scene_snapshot COMMAND drift_scene_tests)
add_test(NAME scene_transfer COMMAND drift_scene_transfer_tests)
add_test(NAME scene_store COMMAND drift_scene_store_tests)
add_test(NAME factory_scenes COMMAND drift_factory_scene_tests)
