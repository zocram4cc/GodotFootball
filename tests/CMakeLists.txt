add_test(NAME repo_pii_scan
  COMMAND bash ${CMAKE_SOURCE_DIR}/tools/check_pii.sh
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

include(GoogleTest)
add_executable(pes_strcode_test pes_strcode_test.cpp)
target_link_libraries(pes_strcode_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_strcode_test)

add_executable(pes_officials_test pes_officials_test.cpp)
target_link_libraries(pes_officials_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_officials_test)

add_executable(pes_rig_test pes_rig_test.cpp)
target_link_libraries(pes_rig_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_rig_test)

add_executable(pes_usm_test pes_usm_test.cpp)
target_link_libraries(pes_usm_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_usm_test)

add_executable(pes_joint_pose_test pes_joint_pose_test.cpp)
target_link_libraries(pes_joint_pose_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_joint_pose_test)

add_executable(pes_turf_test pes_turf_test.cpp)
target_link_libraries(pes_turf_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_turf_test)

add_executable(pes_formats_test pes_formats_test.cpp)
target_link_libraries(pes_formats_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_formats_test)
add_executable(pes_old_looks_test pes_old_looks_test.cpp)
target_link_libraries(pes_old_looks_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_old_looks_test)

add_executable(pes_audience_test pes_audience_test.cpp)
target_link_libraries(pes_audience_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_audience_test)

add_executable(pes_sound_bank_test pes_sound_bank_test.cpp)
target_link_libraries(pes_sound_bank_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_sound_bank_test)

add_executable(pes_vfs_order_test pes_vfs_order_test.cpp)
target_link_libraries(pes_vfs_order_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_vfs_order_test)
add_executable(pes_shown_clock_test pes_shown_clock_test.cpp)
target_link_libraries(pes_shown_clock_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_shown_clock_test)
add_executable(pes_match_report_test pes_match_report_test.cpp)
target_link_libraries(pes_match_report_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_match_report_test)
add_executable(pes_afp_font_test pes_afp_font_test.cpp)
target_link_libraries(pes_afp_font_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_afp_font_test)
if(NOT WIN32)  # it lays PES's pages down with mmap; so do the two below
  add_executable(pes_match_popups_test pes_match_popups_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_popups.cpp)
  target_include_directories(pes_match_popups_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_link_options(pes_match_popups_test PRIVATE LINKER:--wrap=_Z16pes_fn_140E5A870R8PesState LINKER:--wrap=_Z16pes_fn_140E8FAF0R8PesState
                      LINKER:--wrap=_Z16pes_fn_140E508C0R8PesState LINKER:--wrap=_Z16pes_fn_140E534E0R8PesState LINKER:--wrap=_Z16pes_fn_140E8E920R8PesState)
  target_link_libraries(pes_match_popups_test PRIVATE GTest::gtest_main)
  gtest_discover_tests(pes_match_popups_test)
endif()

if(NOT WIN32)
  add_executable(pes_match_sound_test pes_match_sound_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_sound.cpp)
  target_include_directories(pes_match_sound_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_link_libraries(pes_match_sound_test PRIVATE pesfmt GTest::gtest_main)
  gtest_discover_tests(pes_match_sound_test)
endif()

add_executable(pes_match_lists_test pes_match_lists_test.cpp)
target_link_libraries(pes_match_lists_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_match_lists_test)

add_executable(pes_match_camera_test pes_match_camera_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_camera.cpp)
target_include_directories(pes_match_camera_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(pes_match_camera_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_camera_test)
add_executable(pes_match_qsort_test pes_match_qsort_test.cpp)
target_include_directories(pes_match_qsort_test PRIVATE ${CMAKE_SOURCE_DIR}/apps)
target_link_libraries(pes_match_qsort_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_qsort_test)
add_executable(pes_windows_math_test pes_windows_math_test.cpp)
target_include_directories(pes_windows_math_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_options(pes_windows_math_test PRIVATE -ffp-contract=off)
target_link_libraries(pes_windows_math_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_windows_math_test)
add_executable(pes_own_kits_test pes_own_kits_test.cpp)
target_include_directories(pes_own_kits_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(pes_own_kits_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_own_kits_test)
if(NOT WIN32)
  add_executable(pes_match_coach_test pes_match_coach_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/officials/draw.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_camera.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_coach.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_pads.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_teams.cpp ${CMAKE_SOURCE_DIR}/src/os/program_posix.cpp ${CMAKE_SOURCE_DIR}/src/pes/player_skills/skills.cpp)
  target_include_directories(pes_match_coach_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_link_options(pes_match_coach_test PRIVATE LINKER:--wrap=_Z16pes_fn_1404F6C30R8PesState LINKER:--wrap=_Z16pes_fn_141FC1590R8PesState)
  target_link_libraries(pes_match_coach_test PRIVATE GTest::gtest_main)
  gtest_discover_tests(pes_match_coach_test)
endif()

add_executable(pes_match_objects_test pes_match_objects_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_objects.cpp)
target_include_directories(pes_match_objects_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_libraries(pes_match_objects_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_objects_test)

if(NOT WIN32)
  add_executable(pes_check_test pes_check_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/pes_check.cpp)
  target_include_directories(pes_check_test PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_compile_definitions(pes_check_test PRIVATE PES_CHECK)
  target_link_libraries(pes_check_test PRIVATE GTest::gtest_main)
  gtest_discover_tests(pes_check_test)
endif()

add_executable(pes_fdc_test pes_fdc_test.cpp)
target_link_libraries(pes_fdc_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fdc_test)

add_executable(pes_anim_test pes_anim_test.cpp)
target_link_libraries(pes_anim_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_anim_test)

add_executable(pes_clip_pose_test pes_clip_pose_test.cpp)
target_link_libraries(pes_clip_pose_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_clip_pose_test)

# Started with the stack a Linux shell gives (8 MB).
if(NOT WIN32)
  add_executable(pes_deep_stack_test pes_deep_stack_test.cpp ${CMAKE_SOURCE_DIR}/src/os/fixed_memory_posix.cpp)
  target_include_directories(pes_deep_stack_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
  add_test(NAME pes_deep_stack_test COMMAND bash -c "ulimit -S -s 8192 && exec '$<TARGET_FILE:pes_deep_stack_test>'")
endif()

add_executable(pes_vsprintf_model_test pes_vsprintf_model_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/translated/pes_native.cpp)
target_include_directories(pes_vsprintf_model_test PRIVATE ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_libraries(pes_vsprintf_model_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_vsprintf_model_test)

# Godot-side checks run the real extension headless; 77 = skipped (no PES21_ROOT).
add_test(NAME godot_character_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_character.gd)
set_tests_properties(godot_character_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_player_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_player.gd)
set_tests_properties(godot_player_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_textures_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_textures.gd)
set_tests_properties(godot_textures_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_screens_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_screens.gd)
set_tests_properties(godot_screens_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_pes_help_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_pes_help.gd)
set_tests_properties(godot_pes_help_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_scene_objects_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_scene_objects.gd)
set_tests_properties(godot_scene_objects_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_lighting_prepare_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_lighting_prepare.gd)
set_tests_properties(godot_lighting_prepare_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_thread_build_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_thread_build.gd)
set_tests_properties(godot_thread_build_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300 RUN_SERIAL TRUE)  # it counts pictures while a thread builds
add_test(NAME godot_pes_coach_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_coach.gd)
set_tests_properties(godot_pes_coach_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_replay_pad_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_replay_pad.gd)
set_tests_properties(godot_pes_replay_pad_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_system_file_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_system_file.gd)
set_tests_properties(godot_pes_system_file_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_game_plan_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_game_plan.gd)
set_tests_properties(godot_pes_game_plan_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_match_choice_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_match_choice.gd)
set_tests_properties(godot_pes_match_choice_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_sides_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_sides.gd)
set_tests_properties(godot_pes_sides_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_match_records_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_match_records.gd)
set_tests_properties(godot_pes_match_records_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_menu_music_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_menu_music.gd)
set_tests_properties(godot_pes_menu_music_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_model_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_model.gd)
set_tests_properties(godot_model_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_stadium_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot res://tests/test_stadium.tscn)
set_tests_properties(godot_stadium_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
add_test(NAME godot_animation_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot res://tests/test_animation.tscn)
# A script error in _ready stops before quit(): the timeout turns a hang into a failure.
set_tests_properties(godot_animation_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

add_executable(pes_uniform_test pes_uniform_test.cpp)
target_link_libraries(pes_uniform_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_uniform_test)

add_executable(pes_editsave_test pes_editsave_test.cpp)
target_link_libraries(pes_editsave_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_editsave_test)

add_executable(pes_saves_test pes_saves_test.cpp)
target_link_libraries(pes_saves_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_saves_test)
add_executable(pes_system_file_test pes_system_file_test.cpp)
target_link_libraries(pes_system_file_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_system_file_test)

add_executable(pes_match_file_test pes_match_file_test.cpp)
target_link_libraries(pes_match_file_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_match_file_test)
add_executable(pes_match_abilities_test pes_match_abilities_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_abilities.cpp)
target_include_directories(pes_match_abilities_test PRIVATE ${CMAKE_SOURCE_DIR}/apps)
target_link_libraries(pes_match_abilities_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_match_abilities_test)
add_executable(pes_match_calls_test pes_match_calls_test.cpp)
target_include_directories(pes_match_calls_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_compile_definitions(pes_match_calls_test PRIVATE PES_LAYER_ADDRESSES="${CMAKE_SOURCE_DIR}/tools/dev/translate/layer_addresses.txt")
target_link_libraries(pes_match_calls_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_calls_test)

add_executable(pes_exe_test pes_exe_test.cpp)
target_link_libraries(pes_exe_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_exe_test)

add_executable(pes_handseq_test pes_handseq_test.cpp)
target_link_libraries(pes_handseq_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_handseq_test)

add_executable(pes_marking_test pes_marking_test.cpp)
target_link_libraries(pes_marking_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_marking_test)

add_executable(pes_fox2_test pes_fox2_test.cpp)
target_link_libraries(pes_fox2_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fox2_test)
add_executable(pes_stadium_pack_test pes_stadium_pack_test.cpp)
target_link_libraries(pes_stadium_pack_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_stadium_pack_test)

add_executable(pes_banner_test pes_banner_test.cpp)
target_link_libraries(pes_banner_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_banner_test)
add_executable(pes_staff_test pes_staff_test.cpp)
target_link_libraries(pes_staff_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_staff_test)
add_executable(pes_stadium_test pes_stadium_test.cpp)
target_link_libraries(pes_stadium_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_stadium_test)
add_executable(pes_lighting_test pes_lighting_test.cpp)
target_link_libraries(pes_lighting_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_lighting_test)

add_executable(pes_fmdl_uv_test pes_fmdl_uv_test.cpp)
target_link_libraries(pes_fmdl_uv_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fmdl_uv_test)

add_executable(pes_old_model_test pes_old_model_test.cpp)
target_link_libraries(pes_old_model_test PRIVATE pesoldmodel GTest::gtest_main)
gtest_discover_tests(pes_old_model_test)

add_executable(pes_effects_test pes_effects_test.cpp)
target_link_libraries(pes_effects_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_effects_test)

add_executable(pes_locators_test pes_locators_test.cpp)
target_link_libraries(pes_locators_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_locators_test)

# Godot-side checks run the real extension headless; 77 = skipped (no PES21_ROOT).
add_test(NAME godot_effects_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_effects.gd)
set_tests_properties(godot_effects_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# The compose pass needs a GPU: gamescope, as tools/capture_viewer.sh does. gamescope exits 0 whatever
# the child does, so the verdict is the script's own summary line. Every GPU test holds one machine-wide lock
# (gf-gpu.lock beside the worktrees, like gf-sim.lock): several gates rendering at once beside the live PES rig hung
# the amdgpu driver and rebooted the machine (03-11-26). The timeout covers the wait for the lock.
set(GF_GPU_LOCK ${CMAKE_SOURCE_DIR}/../gf-gpu.lock)
add_test(NAME godot_post_compose_test
  COMMAND flock ${GF_GPU_LOCK} gamescope --backend headless -W 1280 -H 720 -- ${CMAKE_SOURCE_DIR}/tools/godot.sh --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_post_compose.gd)
set_tests_properties(godot_post_compose_test PROPERTIES PASS_REGULAR_EXPRESSION "post compose: 0 failure" FAIL_REGULAR_EXPRESSION "FAIL:;SCRIPT ERROR" TIMEOUT 900)

# The meter passes need a GPU for the same reason: the verdict is the script's summary line.
add_test(NAME godot_post_meter_test
  COMMAND flock ${GF_GPU_LOCK} gamescope --backend headless -W 1280 -H 720 -- ${CMAKE_SOURCE_DIR}/tools/godot.sh --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_post_meter.gd)
set_tests_properties(godot_post_meter_test PROPERTIES PASS_REGULAR_EXPRESSION "post meter: 0 failure" FAIL_REGULAR_EXPRESSION "FAIL:;SCRIPT ERROR" TIMEOUT 900)

add_test(NAME make_state_test COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/pes21_import/test_make_state.py)

# Recorded-call emulator entry (frame_trace.run_recorded): synthetic snapshots, emulated with unicorn in the
# harness Python. Without GF_DIFF_PYTHON (with unicorn), or without the image (PES_EXE), the test skips (77).
add_test(NAME translate_recorded_call_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] && [ -f \"$PES_EXE\" ] && \"$GF_DIFF_PYTHON\" -c 'import unicorn' 2>/dev/null || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_recorded_call.py'")
set_tests_properties(translate_recorded_call_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# Function extent (.pdata range + chained chunks: pdata.Pdata.extent/decode, xlate, closure, classify): a synthetic image,
# plus the real PES image when PES_EXE is set. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_extent_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_extent.py'")
set_tests_properties(translate_extent_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# SETcc to memory stores the condition byte (found by lockstep at 0x14084CE60, trap kind-0 closure): compiles a translated
# synthetic function and runs it. Needs g++. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_setcc_store_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_setcc_store.py'")
set_tests_properties(translate_setcc_store_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# A switch's own byte map and dword table are baked (the GF runtime maps no image, so a live read is 0): synthetic image,
# translated, compiled and run with no image view. Needs g++. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_switch_tables_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_switch_tables.py'")
set_tests_properties(translate_switch_tables_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# A JMP-reg switch whose bounds check is more than 20 instructions above it still resolves (FUN_141B16140's second switch under
# the anime IK stage): synthetic image, compiled and run. Needs g++. Skips (77) without GF_DIFF_PYTHON.
add_test(NAME translate_switch_far_guard_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_switch_far_guard.py'")
set_tests_properties(translate_switch_far_guard_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# The lint behind gen_translated: every live read of a read-only image address is found (reaching definitions) and every
# declared or constant one is baked. Synthetic image, compiled and run with no image view. Needs g++. Skips (77) without
# GF_DIFF_PYTHON.
add_test(NAME translate_image_reads_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_image_reads.py'")
set_tests_properties(translate_image_reads_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# PES2021.exe reads as the program lies in memory, as a dump of the running game does (src/pes/exe.hpp and tools/pes21_import/pes_image.py).
add_test(NAME pes_image_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/pes21_import/test_pes_image.py)

# The translator's form with local registers (xlate.py --locals, pes_regs.hpp) leaves the plain form's registers, flags and memory:
# a synthetic image, translated both ways, compiled with clang++ and run. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_local_registers_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_local_registers.py'")
set_tests_properties(translate_local_registers_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# A listed entry behind a ret of its .pdata range is translated from there: synthetic image. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_entry_behind_ret_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_entry_behind_ret.py'")
set_tests_properties(translate_entry_behind_ret_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# synth.py: one spec on a small fixture writes byte-identical states twice, perturbs only its fields, retargets "as", and refuses
# an unknown key. Plain python3 (the static path needs no harness Python).
add_test(NAME translate_synth_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_synth.py)
set_tests_properties(translate_synth_test PROPERTIES TIMEOUT 120)
# synth.py's __stdio_common_vsprintf_s model (the conversions PES's writers use, e.g. the DemoInfoRef player name PLAYER_A08). Plain python3.
add_test(NAME translate_synth_models_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_synth_models.py)
set_tests_properties(translate_synth_models_test PROPERTIES TIMEOUT 120)

# capz.py (capture pack/unpack): a full capture round-trips byte-identical, a sparse slim one is never packed, and an
# archived slim capture is refused by unpack (slim.py --restore is the restore). Plain python3 + zstd.
add_test(NAME capz_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/rendezvous/test_capz.py)
set_tests_properties(capz_test PROPERTIES TIMEOUT 120)

# rv_watch.sweep_done: finished rendezvous calls (done_<seq>) lose their run files; parked ones keep them. Plain python3.
add_test(NAME rv_sweep_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/rendezvous/test_rv_sweep.py)
set_tests_properties(rv_sweep_test PROPERTIES TIMEOUT 60)

# pes_capd.decide: the live rig's CPU cap rises only while a wanted hook is short of captures; the override wins.
add_test(NAME pes_capd_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/rendezvous/test_pes_capd.py)
set_tests_properties(pes_capd_test PROPERTIES TIMEOUT 60)

# auto_slim.candidates: a capture an agent unpacked (capz's marker) or whose hook a keep file lists is never slimmed.
add_test(NAME auto_slim_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/rendezvous/test_auto_slim.py)
set_tests_properties(auto_slim_test PROPERTIES TIMEOUT 60)

# Capture-set registry: the slim and pack refusal, the broken-link check, the oracle manifests (small fixture trees).
add_test(NAME capsets_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/capsets/test_capsets.py)
set_tests_properties(capsets_test PROPERTIES TIMEOUT 60)

# readset.py's --windows classification: imports unicorn, so it skips (77) without a GF_DIFF_PYTHON that has it.
add_test(NAME readset_windows_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] && \"$GF_DIFF_PYTHON\" -c 'import unicorn' 2>/dev/null || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_readset_windows.py'")
set_tests_properties(readset_windows_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# The list of the functions the PES frame's library holds (layer_list.py), tools/build_pes_layer.sh's refusal of another image, and its units.
add_test(NAME translate_layer_list_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_layer_list.py)
add_test(NAME translate_check_calls_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_check_calls.py)
add_test(NAME translate_build_layer_image_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_build_layer_image.py)
add_test(NAME translate_build_layer_units_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_build_layer_units.py)
# The callee closure of a new address (grow_layer.py), from the user's image.
if(DEFINED ENV{GF_DIFF_PYTHON} AND DEFINED ENV{PES_EXE})
  add_test(NAME translate_grow_layer_test
    COMMAND $ENV{GF_DIFF_PYTHON} ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_grow_layer.py)
  set_tests_properties(translate_grow_layer_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
  add_test(NAME translate_segment_move_test
    COMMAND $ENV{GF_DIFF_PYTHON} ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_segment_move.py)
  set_tests_properties(translate_segment_move_test PROPERTIES TIMEOUT 60)
endif()
set_tests_properties(translate_layer_list_test translate_build_layer_image_test translate_build_layer_units_test PROPERTIES TIMEOUT 60)

# GF_PES_SURVEY at pes_dispatch_missing: unset aborts as before; set lists every hit and exits nonzero, with or without
# a recovery. Builds the generated dispatch TU and pes_survey.hpp with a probe. Needs a C++ compiler.
add_test(NAME translate_pes_survey_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_pes_survey.py)
set_tests_properties(translate_pes_survey_test PROPERTIES TIMEOUT 300)

add_executable(pes_registry_test pes_registry_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/translated/pes_native.cpp)
target_include_directories(pes_registry_test PRIVATE ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_libraries(pes_registry_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_registry_test)

# The stub table's native services and the dispatch table gen_dispatch.py emits for them (stdlib only).
add_test(NAME translate_native_services
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_native_services.py)
# Worker threads read the image through their own Pdata: concurrent reads return each address's bytes (xlate.pdata_of).
add_test(NAME translate_pdata_threads
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_pdata_threads.py)
# A tail jump to an untranslated target is loud, never a silent return (xlate, driver.runnable_extra, the layer check).
add_test(NAME translate_tail_jump_loud
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_tail_jump_loud.py'")
set_tests_properties(translate_tail_jump_loud PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
# A signed guard bounds the index from above only: the bake declines a window from the table base and the read takes the
# declared hull (test_bake_signed.py; mutation: drop SIGNED_JCC's skip, three checks fail).
add_test(NAME translate_bake_signed
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_bake_signed.py'")
set_tests_properties(translate_bake_signed PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
# The logf/powf models against C99 Annex F and (when the capture is there) the snapshot's ucrtbase.
add_test(NAME translate_libm_models
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_libm_models.py'")
set_tests_properties(translate_libm_models PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)

# The ucrtbase sqrtf model (sqrtss) against the correctly rounded single-precision root; needs the harness python with unicorn.
add_test(NAME translate_sqrt_model
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] && \"$GF_DIFF_PYTHON\" -c 'import unicorn' 2>/dev/null || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_sqrt_model.py'")
set_tests_properties(translate_sqrt_model PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# finish_one's coverage record skips an undecodable function (block_coverage's None), never unpacks it (plain python3).
add_test(NAME translate_finish_coverage
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_finish_coverage.py)
set_tests_properties(translate_finish_coverage PROPERTIES TIMEOUT 120)

# What the whole pass takes from a pointer table in data (gen_translated.pointer_run, guard_count): functions only, up to the table's end.
add_test(NAME translate_data_tables
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_data_tables.py'")
set_tests_properties(translate_data_tables PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
# The driver's two caches (buildcache.py): the object and corpus keys, the corpus record's validity and its output fidelity
# (a sys.exit text and a traceback print as a direct run prints them). The record runs run.py's harness, so it needs the
# harness Python (GF_DIFF_PYTHON); without it the test skips (77).
add_test(NAME translate_buildcache
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_buildcache.py'")
set_tests_properties(translate_buildcache PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# Every instruction form of the in-scope code, as xlate translates it, against the CPU running the same instruction from the same state.
add_test(NAME translate_insn_check
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] && [ -n \"$PES_EXE\" ] || exit 77; \"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/insn_check.py' --image \"$PES_EXE\" --out-dir '${CMAKE_BINARY_DIR}/insn-check'")
set_tests_properties(translate_insn_check PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)

# The functions of the layer pes_match is linked with, against the same functions of the user's own image in an emulator, case by case. Skips
# without that library (cmake --build build --target pes_layer_check), PES_EXE and GF_DIFF_PYTHON.
add_test(NAME pes_layer_answers_like_pes
  COMMAND ${CMAKE_SOURCE_DIR}/tools/dev/translate/check_layer.sh "${_pes_check_layer}" ${CMAKE_BINARY_DIR}/layer-check)
set_tests_properties(pes_layer_answers_like_pes PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 14400 LABELS layer)
# The native heap under PES's own allocator, vector growth and FixDemo evaluator. They are in the layer, so this exists once cmake has seen one.
if(_pes_frame_layer AND EXISTS "${_pes_frame_layer}")
  add_executable(pes_native_heap_test pes_native_heap_test.cpp)
  target_include_directories(pes_native_heap_test PRIVATE ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_link_libraries(pes_native_heap_test PRIVATE ${_pes_frame_layer} GTest::gtest_main)
  gtest_discover_tests(pes_native_heap_test PROPERTIES LABELS layer)
  # The conditions of a match, set by hand and read by PES's own functions.
  add_executable(pes_match_env_test pes_match_env_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/guarded/match_env.cpp ${CMAKE_SOURCE_DIR}/src/pes/guarded/guarded.cpp)
  target_include_directories(pes_match_env_test PRIVATE ${CMAKE_SOURCE_DIR}/src/pes/translated)
  target_link_libraries(pes_match_env_test PRIVATE ${_pes_frame_layer} GTest::gtest_main)
  gtest_discover_tests(pes_match_env_test PROPERTIES LABELS layer)
endif()

# A script error ends only the function it happens in: the test goes on and leaves with 0. So the words themselves fail it.
get_property(_tests DIRECTORY PROPERTY TESTS)
list(FILTER _tests INCLUDE REGEX "^godot_")
set_tests_properties(${_tests} PROPERTIES FAIL_REGULAR_EXPRESSION "SCRIPT ERROR")
