# MSVC reads BOM-less sources in the ANSI code page and encodes u8"" literals
# from that, so source and execution charsets must be pinned to UTF-8.
if(MSVC)
  add_compile_options(/utf-8)
endif()
add_library(trainman_foundation INTERFACE)
target_include_directories(trainman_foundation INTERFACE include)
target_compile_features(trainman_foundation INTERFACE cxx_std_17)
add_executable(fftrainman src/main.cpp src/checkpoint_demo.cpp)
target_link_libraries(fftrainman PRIVATE trainman_foundation)
option(TRAINMAN_WITH_SDL2 "Build SDL2 presentation, local field prototype, and MFi preview playback" OFF)
if(TRAINMAN_WITH_SDL2)
  find_package(SDL2 CONFIG REQUIRED)
  target_sources(fftrainman PRIVATE src/mfi_playback_sdl.cpp)
  target_compile_definitions(fftrainman PRIVATE TRAINMAN_HAS_SDL_AUDIO=1)
  target_link_libraries(fftrainman PRIVATE SDL2::SDL2)
  if(WIN32)
    add_custom_command(TARGET fftrainman POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:fftrainman>)
  endif()
  add_executable(fftrainman_sdl src/sdl_probe.cpp)
  target_link_libraries(fftrainman_sdl PRIVATE trainman_foundation SDL2::SDL2)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(fftrainman_sdl PRIVATE SDL2::SDL2main)
  endif()
  add_executable(fftrainman_field src/field_sdl.cpp src/menu_sdl.cpp)
  target_link_libraries(fftrainman_field PRIVATE trainman_field trainman_menu trainman_native_field SDL2::SDL2)
  target_compile_definitions(fftrainman_field PRIVATE
    "TRAINMAN_SOURCE_FONT=\"${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf\"")
  add_custom_command(TARGET fftrainman_field POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:fftrainman_field>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf
      ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/LICENSE_E
      $<TARGET_FILE_DIR:fftrainman_field>)
  add_executable(fftrainman_game src/game_sdl.cpp src/launch.cpp)
  target_link_libraries(fftrainman_game PRIVATE trainman_mobile_menu trainman_mobile_field trainman_mobile_battle_runtime trainman_save trainman_mobile_audio SDL2::SDL2)
  target_compile_definitions(fftrainman_game PRIVATE
    "TRAINMAN_SOURCE_FONT=\"${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf\"")
  add_custom_command(TARGET fftrainman_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:fftrainman_game>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf
      ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/LICENSE_E
      $<TARGET_FILE_DIR:fftrainman_game>)
  add_executable(fftrainman_survey src/survey_sdl.cpp)
  target_link_libraries(fftrainman_survey PRIVATE trainman_survey SDL2::SDL2)
  add_custom_command(TARGET fftrainman_survey POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:fftrainman_survey>)
endif()
add_executable(trainman_foundation_tests tests/contracts.cpp)
target_link_libraries(trainman_foundation_tests PRIVATE trainman_foundation)
add_test(NAME trainman_foundation_contracts COMMAND trainman_foundation_tests)
add_executable(trainman_rng_probe src/rng_probe.cpp)
target_link_libraries(trainman_rng_probe PRIVATE trainman_foundation)
add_executable(trainman_mobile_rng_tests tests/mobile_rng_tests.cpp)
target_link_libraries(trainman_mobile_rng_tests PRIVATE trainman_foundation)
add_test(NAME trainman_mobile_rng_contracts COMMAND trainman_mobile_rng_tests)
add_library(trainman_mobile_import src/mobile_import.cpp src/mobile_inflate.cpp)
target_link_libraries(trainman_mobile_import PUBLIC trainman_foundation)
add_library(trainman_mobile_assets src/mobile_assets.cpp src/mobile_image.cpp src/mobile_indexed.cpp)
target_link_libraries(trainman_mobile_assets PUBLIC trainman_mobile_import)
add_library(trainman_mobile_data src/mobile_data.cpp)
target_link_libraries(trainman_mobile_data PUBLIC trainman_mobile_assets)
add_library(trainman_mobile_party src/mobile_party.cpp src/mobile_saves.cpp src/mobile_shelf.cpp)
target_link_libraries(trainman_mobile_party PUBLIC trainman_mobile_data trainman_field_events)
add_executable(trainman_party_probe src/party_probe.cpp)
target_link_libraries(trainman_party_probe PRIVATE trainman_mobile_party)
add_library(trainman_mobile_palette src/mobile_palette.cpp)
target_link_libraries(trainman_mobile_palette PUBLIC trainman_foundation)
add_executable(trainman_mobile_palette_tests tests/mobile_palette_tests.cpp)
target_link_libraries(trainman_mobile_palette_tests PRIVATE trainman_mobile_palette)
target_compile_definitions(trainman_mobile_palette_tests PRIVATE
  TRAINMAN_PALETTE_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/mobile_palette_vectors.txt")
add_test(NAME trainman_mobile_palette_contracts COMMAND trainman_mobile_palette_tests)
add_library(trainman_mobile_battle src/mobile_battle_math.cpp)
target_link_libraries(trainman_mobile_battle PUBLIC trainman_mobile_party)
add_executable(trainman_battle_math_tests tests/battle_math_tests.cpp)
target_link_libraries(trainman_battle_math_tests PRIVATE trainman_mobile_battle)
target_compile_definitions(trainman_battle_math_tests PRIVATE
  TRAINMAN_BATTLE_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/mobile_battle_vectors.txt")
add_test(NAME trainman_battle_math_contracts COMMAND trainman_battle_math_tests)
add_executable(trainman_asset_probe src/asset_probe.cpp)
target_link_libraries(trainman_asset_probe PRIVATE trainman_mobile_data)
add_library(trainman_field_events src/field_events.cpp)
target_link_libraries(trainman_field_events PUBLIC trainman_mobile_import)
add_executable(trainman_field_event_probe src/field_event_probe.cpp)
target_link_libraries(trainman_field_event_probe PRIVATE trainman_field_events)
add_executable(trainman_field_event_tests tests/field_event_tests.cpp)
target_link_libraries(trainman_field_event_tests PRIVATE trainman_field_events)
add_test(NAME trainman_field_event_contracts COMMAND trainman_field_event_tests)
add_library(trainman_field src/field.cpp)
target_link_libraries(trainman_field PUBLIC trainman_field_events)
add_library(trainman_native_field src/native_scene.cpp src/field_reference.cpp src/text_raster.cpp)
target_link_libraries(trainman_native_field PUBLIC trainman_field trainman_mobile_assets)
add_executable(trainman_native_asset_tests tests/native_asset_tests.cpp)
target_link_libraries(trainman_native_asset_tests PRIVATE trainman_native_field)
target_compile_definitions(trainman_native_asset_tests PRIVATE
  "TRAINMAN_SOURCE_FONT=\"${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf\"")
add_test(NAME trainman_native_asset_contracts COMMAND trainman_native_asset_tests)
add_library(trainman_save src/save.cpp)
target_link_libraries(trainman_save PUBLIC trainman_field_events trainman_mobile_party)
add_executable(trainman_mobile_saves_tests tests/mobile_saves_tests.cpp)
target_link_libraries(trainman_mobile_saves_tests PRIVATE trainman_save)
add_test(NAME trainman_mobile_saves_contracts COMMAND trainman_mobile_saves_tests)
add_executable(trainman_shelf_tests tests/shelf_tests.cpp src/launch.cpp)
target_link_libraries(trainman_shelf_tests PRIVATE trainman_mobile_party)
target_compile_definitions(trainman_shelf_tests PRIVATE "TRAINMAN_CMAKE=\"${CMAKE_COMMAND}\"")
add_test(NAME trainman_shelf_contracts COMMAND trainman_shelf_tests)
add_library(trainman_mobile_effects src/mobile_effects.cpp)
target_link_libraries(trainman_mobile_effects PUBLIC trainman_mobile_assets)
add_executable(trainman_mobile_effects_tests tests/mobile_effects_tests.cpp)
target_link_libraries(trainman_mobile_effects_tests PRIVATE trainman_mobile_effects)
add_test(NAME trainman_mobile_effects_contracts COMMAND trainman_mobile_effects_tests)
add_executable(trainman_effects_probe src/effects_probe.cpp)
target_link_libraries(trainman_effects_probe PRIVATE trainman_mobile_effects trainman_mobile_data)
add_library(trainman_mobile_ui src/mobile_ui.cpp src/mobile_screen_change.cpp src/mobile_logo.cpp src/soft_keys.cpp)
target_link_libraries(trainman_mobile_ui PUBLIC trainman_mobile_effects trainman_native_field)
add_library(trainman_mobile_battle_runtime src/mobile_battle.cpp src/mobile_battle_vm.cpp src/mobile_battle_action.cpp src/mobile_battle_command.cpp src/mobile_battle_magic.cpp src/mobile_battle_end.cpp src/mobile_battle_list.cpp src/mobile_battle_script.cpp)
target_link_libraries(trainman_mobile_battle_runtime PUBLIC trainman_mobile_battle trainman_mobile_ui trainman_mobile_party trainman_mobile_palette)
add_executable(trainman_mobile_battle_tests tests/mobile_battle_tests.cpp)
target_link_libraries(trainman_mobile_battle_tests PRIVATE trainman_mobile_battle_runtime)
target_compile_definitions(trainman_mobile_battle_tests PRIVATE
  "TRAINMAN_SOURCE_FONT=\"${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf\"")
add_test(NAME trainman_mobile_battle_contracts COMMAND trainman_mobile_battle_tests)
add_executable(trainman_battle_probe src/battle_probe.cpp)
target_link_libraries(trainman_battle_probe PRIVATE trainman_mobile_battle_runtime trainman_mobile_audio)
target_compile_definitions(trainman_battle_probe PRIVATE
  "TRAINMAN_SOURCE_FONT=\"${CMAKE_CURRENT_SOURCE_DIR}/../third_party/pixelmplus/PixelMplus12-Regular.ttf\"")
add_library(trainman_mobile_field src/mobile_field.cpp src/mobile_field_modes.cpp src/mobile_field_draw.cpp)
target_link_libraries(trainman_mobile_field PUBLIC trainman_mobile_ui trainman_mobile_party trainman_field_events trainman_mobile_palette)
add_library(trainman_mobile_menu src/mobile_menu.cpp src/mobile_menu_draw.cpp)
target_link_libraries(trainman_mobile_menu PUBLIC trainman_mobile_field)
add_executable(trainman_mobile_field_tests tests/mobile_field_tests.cpp)
target_link_libraries(trainman_mobile_field_tests PRIVATE trainman_mobile_field trainman_save)
add_test(NAME trainman_mobile_field_contracts COMMAND trainman_mobile_field_tests)
add_executable(trainman_story_probe src/story_probe.cpp)
target_link_libraries(trainman_story_probe PRIVATE trainman_mobile_menu trainman_mobile_battle_runtime)
add_executable(trainman_screen_change_probe src/screen_change_probe.cpp)
target_link_libraries(trainman_screen_change_probe PRIVATE trainman_mobile_ui)
add_executable(trainman_logo_probe src/logo_probe.cpp)
target_link_libraries(trainman_logo_probe PRIVATE trainman_mobile_ui trainman_mobile_import)
add_executable(trainman_mobile_screen_change_tests tests/mobile_screen_change_tests.cpp)
target_link_libraries(trainman_mobile_screen_change_tests PRIVATE trainman_mobile_ui)
add_test(NAME trainman_mobile_screen_change_contracts COMMAND trainman_mobile_screen_change_tests)
add_executable(trainman_mobile_menu_tests tests/mobile_menu_tests.cpp)
target_link_libraries(trainman_mobile_menu_tests PRIVATE trainman_mobile_menu)
add_test(NAME trainman_mobile_menu_contracts COMMAND trainman_mobile_menu_tests)
add_executable(trainman_mobile_field_probe src/mobile_field_probe.cpp)
target_link_libraries(trainman_mobile_field_probe PRIVATE trainman_mobile_menu)
add_library(trainman_menu src/menu.cpp)
target_link_libraries(trainman_menu PUBLIC trainman_field)
add_executable(trainman_menu_tests tests/menu_tests.cpp)
target_link_libraries(trainman_menu_tests PRIVATE trainman_menu)
add_test(NAME trainman_menu_contracts COMMAND trainman_menu_tests)
add_executable(trainman_field_tests tests/field_tests.cpp)
target_link_libraries(trainman_field_tests PRIVATE trainman_field)
add_test(NAME trainman_field_contracts COMMAND trainman_field_tests)
add_executable(trainman_import_probe src/import_probe.cpp)
target_link_libraries(trainman_import_probe PRIVATE trainman_mobile_import)
add_library(trainman_checkpoint src/checkpoint.cpp)
target_link_libraries(trainman_checkpoint PUBLIC trainman_mobile_import)
add_library(trainman_survey src/survey.cpp)
target_link_libraries(trainman_survey PUBLIC trainman_checkpoint)
target_link_libraries(fftrainman PRIVATE trainman_survey)
add_executable(trainman_survey_tests tests/survey_tests.cpp)
target_link_libraries(trainman_survey_tests PRIVATE trainman_survey)
add_test(NAME trainman_survey_contracts COMMAND trainman_survey_tests)
add_library(trainman_mobile_audio src/mobile_audio.cpp src/mfi_events.cpp src/mfi_dispatch.cpp src/mfi_preview.cpp
    src/mobile_sound.cpp src/mobile_synth.cpp)
target_link_libraries(trainman_mobile_audio PUBLIC trainman_mobile_import)
target_link_libraries(fftrainman PRIVATE trainman_mobile_audio)
add_executable(trainman_audio_probe src/audio_probe.cpp)
target_link_libraries(trainman_audio_probe PRIVATE trainman_mobile_audio)
add_executable(trainman_mfi_event_probe src/mfi_event_probe.cpp)
target_link_libraries(trainman_mfi_event_probe PRIVATE trainman_mobile_audio)
add_executable(trainman_mfi_dispatch_probe src/mfi_dispatch_probe.cpp)
target_link_libraries(trainman_mfi_dispatch_probe PRIVATE trainman_mobile_audio)
add_executable(trainman_note_gate_tests tests/note_gate_tests.cpp)
target_link_libraries(trainman_note_gate_tests PRIVATE trainman_mobile_audio)
add_test(NAME trainman_note_gate_contracts COMMAND trainman_note_gate_tests)
add_executable(trainman_mobile_sound_tests tests/mobile_sound_tests.cpp)
target_link_libraries(trainman_mobile_sound_tests PRIVATE trainman_mobile_audio)
add_test(NAME trainman_mobile_sound_contracts COMMAND trainman_mobile_sound_tests)
find_package(Python3 3.8 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME trainman_mfi_preview_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_APP=$<TARGET_FILE:fftrainman>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_mfi_preview.py)
  add_test(NAME trainman_checkpoint_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_APP=$<TARGET_FILE:fftrainman>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_checkpoint.py)
  if(TRAINMAN_WITH_SDL2)
    add_test(NAME trainman_mfi_playback_contracts COMMAND ${CMAKE_COMMAND} -E env
      "TRAINMAN_APP=$<TARGET_FILE:fftrainman>"
      ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_mfi_playback.py)
    add_test(NAME trainman_field_sdl_contracts COMMAND ${CMAKE_COMMAND} -E env
      "TRAINMAN_FIELD_APP=$<TARGET_FILE:fftrainman_field>"
      ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_field_sdl.py)
  endif()
  add_test(NAME trainman_mobile_import_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_IMPORT_PROBE=$<TARGET_FILE:trainman_import_probe>"
    "TRAINMAN_APP=$<TARGET_FILE:fftrainman>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_import_containers.py)
  add_test(NAME trainman_mobile_audio_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_AUDIO_PROBE=$<TARGET_FILE:trainman_audio_probe>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_mobile_audio.py)
  add_test(NAME trainman_mfi_event_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_MFI_EVENT_PROBE=$<TARGET_FILE:trainman_mfi_event_probe>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_mfi_events.py)
  add_test(NAME trainman_mfi_dispatch_contracts COMMAND ${CMAKE_COMMAND} -E env
    "TRAINMAN_MFI_DISPATCH_PROBE=$<TARGET_FILE:trainman_mfi_dispatch_probe>"
    ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/../tools/trainman/test_mfi_dispatch.py)
endif()
