add_test(NAME repo_pii_scan
  COMMAND bash ${CMAKE_SOURCE_DIR}/tools/check_pii.sh
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

include(GoogleTest)
add_executable(pes_strcode_test pes_strcode_test.cpp)
target_link_libraries(pes_strcode_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_strcode_test)
# The sim's ordinary code, not a link-time optimisation of it in every test program (src/sim/CMakeLists.txt).
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  add_link_options(-fno-lto)
endif()

add_executable(pes_rig_test pes_rig_test.cpp)
target_link_libraries(pes_rig_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_rig_test)

add_executable(pes_usm_test pes_usm_test.cpp)
target_link_libraries(pes_usm_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_usm_test)

add_executable(pes_joint_pose_test pes_joint_pose_test.cpp)
target_link_libraries(pes_joint_pose_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_joint_pose_test)

add_executable(pes_clock_test pes_clock_test.cpp)
target_link_libraries(pes_clock_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_clock_test)

add_executable(pes_turf_test pes_turf_test.cpp)
target_link_libraries(pes_turf_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_turf_test)

add_executable(pes_formats_test pes_formats_test.cpp)
target_link_libraries(pes_formats_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_formats_test)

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
add_executable(pes_afp_font_test pes_afp_font_test.cpp)
target_link_libraries(pes_afp_font_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_afp_font_test)
add_executable(pes_match_popups_test pes_match_popups_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_popups.cpp)
target_include_directories(pes_match_popups_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_options(pes_match_popups_test PRIVATE LINKER:--wrap=_Z16pes_fn_140E5A870R8PesState LINKER:--wrap=_Z16pes_fn_140E8FAF0R8PesState
                    LINKER:--wrap=_Z16pes_fn_140E508C0R8PesState LINKER:--wrap=_Z16pes_fn_140E534E0R8PesState LINKER:--wrap=_Z16pes_fn_140E8E920R8PesState)
target_link_libraries(pes_match_popups_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_popups_test)

add_executable(pes_match_sound_test pes_match_sound_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_sound.cpp)
target_include_directories(pes_match_sound_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_libraries(pes_match_sound_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_match_sound_test)

add_executable(pes_match_coach_test pes_match_coach_test.cpp ${CMAKE_SOURCE_DIR}/apps/pes_match_coach.cpp)
target_include_directories(pes_match_coach_test PRIVATE ${CMAKE_SOURCE_DIR}/apps ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/pes/translated)
target_link_options(pes_match_coach_test PRIVATE LINKER:--wrap=_Z16pes_fn_1404F6C30R8PesState)
target_link_libraries(pes_match_coach_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_match_coach_test)

add_executable(pes_animetable_test pes_animetable_test.cpp)
target_link_libraries(pes_animetable_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_animetable_test)

add_executable(pes_fdc_test pes_fdc_test.cpp)
target_link_libraries(pes_fdc_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fdc_test)

add_executable(pes_mbinfo_test pes_mbinfo_test.cpp)
target_link_libraries(pes_mbinfo_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_mbinfo_test)

add_executable(pes_clip_readers_test pes_clip_readers_test.cpp)
target_link_libraries(pes_clip_readers_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_clip_readers_test)

add_executable(pes_player_object_test pes_player_object_test.cpp)
target_link_libraries(pes_player_object_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_player_object_test)

add_executable(pes_dodge_test pes_dodge_test.cpp)
target_link_libraries(pes_dodge_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_dodge_test)

add_executable(pes_tackle_test pes_tackle_test.cpp)
target_link_libraries(pes_tackle_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_tackle_test)

add_executable(pes_anim_test pes_anim_test.cpp)
target_link_libraries(pes_anim_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_anim_test)

add_executable(pes_clip_pose_test pes_clip_pose_test.cpp)
target_link_libraries(pes_clip_pose_test PRIVATE pesrig GTest::gtest_main)
gtest_discover_tests(pes_clip_pose_test)

add_executable(pes_angle_oracle_test pes_angle_oracle_test.cpp)
target_link_libraries(pes_angle_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_angle_oracle_test)

add_executable(pes_trap_oracle_test pes_trap_oracle_test.cpp)
target_link_libraries(pes_trap_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_trap_oracle_test)

add_executable(pes_kick_chooser_oracle_test pes_kick_chooser_oracle_test.cpp)
target_link_libraries(pes_kick_chooser_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_kick_chooser_oracle_test)

add_executable(pes_kick_root_test pes_kick_root_test.cpp)
target_link_libraries(pes_kick_root_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_kick_root_test)

add_executable(pes_ball_list_test pes_ball_list_test.cpp)
target_link_libraries(pes_ball_list_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_ball_list_test)

add_executable(pes_roster_entry_test pes_roster_entry_test.cpp)
target_link_libraries(pes_roster_entry_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_roster_entry_test)

add_executable(pes_vsprintf_model_test pes_vsprintf_model_test.cpp)
target_link_libraries(pes_vsprintf_model_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_vsprintf_model_test)

add_executable(pes_joint_block_test pes_joint_block_test.cpp)
target_link_libraries(pes_joint_block_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_joint_block_test)

add_executable(pes_fox_world_test pes_fox_world_test.cpp)
target_link_libraries(pes_fox_world_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_fox_world_test)

add_executable(pes_anime_engine_test pes_anime_engine_test.cpp)
target_link_libraries(pes_anime_engine_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_anime_engine_test)

add_executable(pes_adjuster_tick_test pes_adjuster_tick_test.cpp)
target_link_libraries(pes_adjuster_tick_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_adjuster_tick_test)

add_executable(pes_fox_template_test pes_fox_template_test.cpp)
target_link_libraries(pes_fox_template_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_fox_template_test)

add_executable(pes_kick_header_oracle_test pes_kick_header_oracle_test.cpp)
target_link_libraries(pes_kick_header_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_kick_header_oracle_test)

add_executable(pes_trap_data_test pes_trap_data_test.cpp)
target_link_libraries(pes_trap_data_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_trap_data_test)

add_executable(pes_engine_fixture_test pes_engine_fixture_test.cpp)
target_link_libraries(pes_engine_fixture_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_engine_fixture_test)
add_executable(pes_press_object_test pes_press_object_test.cpp)
target_link_libraries(pes_press_object_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_press_object_test)

add_executable(pes_physique_test pes_physique_test.cpp)
target_link_libraries(pes_physique_test PRIVATE pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_physique_test)

add_executable(pes_stamina_cells_test pes_stamina_cells_test.cpp)
target_link_libraries(pes_stamina_cells_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_stamina_cells_test)

add_executable(pes_danger_oracle_test pes_danger_oracle_test.cpp)
target_link_libraries(pes_danger_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_danger_oracle_test)

add_executable(pes_walk_oracle_test pes_walk_oracle_test.cpp)
target_link_libraries(pes_walk_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_walk_oracle_test)

add_executable(pes_teampass_oracle_test pes_teampass_oracle_test.cpp)
target_link_libraries(pes_teampass_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_teampass_oracle_test)

add_executable(pes_passget_oracle_test pes_passget_oracle_test.cpp)
target_include_directories(pes_passget_oracle_test PRIVATE ${CMAKE_SOURCE_DIR}/tests/sim)
target_link_libraries(pes_passget_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_passget_oracle_test)

add_executable(pes_dribble_oracle_test pes_dribble_oracle_test.cpp)
target_link_libraries(pes_dribble_oracle_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_dribble_oracle_test)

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
add_test(NAME godot_match_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_match.gd)
set_tests_properties(godot_match_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
add_test(NAME godot_match_scene_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot res://tests/test_match_scene.tscn)
set_tests_properties(godot_match_scene_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
add_test(NAME godot_pes_coach_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_coach.gd)
set_tests_properties(godot_pes_coach_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_pes_next_match_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --script res://tests/test_pes_next_match.gd)
set_tests_properties(godot_pes_next_match_test PROPERTIES TIMEOUT 120)
add_test(NAME godot_motion_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_motion.gd)
set_tests_properties(godot_motion_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_pes_loop_kickoff_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot res://tests/test_pes_loop_kickoff.tscn)
set_tests_properties(godot_pes_loop_kickoff_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 900)
add_test(NAME godot_camera_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_camera.gd)
set_tests_properties(godot_camera_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
add_test(NAME godot_cutscene_camera_test
  COMMAND ${CMAKE_SOURCE_DIR}/tools/godot.sh --headless --path ${CMAKE_SOURCE_DIR}/godot -s res://tests/test_cutscene_camera.gd)
set_tests_properties(godot_cutscene_camera_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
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
add_subdirectory(sim)
add_subdirectory(diff)
add_subdirectory(pilot)

add_executable(pes_uniform_test pes_uniform_test.cpp)
target_link_libraries(pes_uniform_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_uniform_test)

add_executable(pes_editsave_test pes_editsave_test.cpp)
target_link_libraries(pes_editsave_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_editsave_test)

add_executable(pes_playerdb_test pes_playerdb_test.cpp)
target_link_libraries(pes_playerdb_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_playerdb_test)

add_executable(pes_formation_test pes_formation_test.cpp)
target_link_libraries(pes_formation_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_formation_test)

add_executable(pes_exe_test pes_exe_test.cpp)
target_link_libraries(pes_exe_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_exe_test)

add_executable(pes_derivation_test pes_derivation_test.cpp)
target_link_libraries(pes_derivation_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_derivation_test)

add_executable(pes_handseq_test pes_handseq_test.cpp)
target_link_libraries(pes_handseq_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_handseq_test)

add_executable(pes_marking_test pes_marking_test.cpp)
target_link_libraries(pes_marking_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_marking_test)

add_executable(pes_locomotion_test pes_locomotion_test.cpp)
target_link_libraries(pes_locomotion_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_locomotion_test)

add_executable(pes_movestep_test pes_movestep_test.cpp)
target_link_libraries(pes_movestep_test PRIVATE pesfmt pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_test)

add_executable(pes_movestep_turn_entry_test pes_movestep_turn_entry_test.cpp)
target_link_libraries(pes_movestep_turn_entry_test PRIVATE pesfmt pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_turn_entry_test)

add_executable(pes_movestep_goto_entry_test pes_movestep_goto_entry_test.cpp)
target_link_libraries(pes_movestep_goto_entry_test PRIVATE gfsim pesfmt pestranslated pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_goto_entry_test)

add_executable(pes_movestep_turnstop_entry_test pes_movestep_turnstop_entry_test.cpp)
target_link_libraries(pes_movestep_turnstop_entry_test PRIVATE gfsim pesfmt pestranslated pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_turnstop_entry_test)

add_executable(pes_movestep_stepchange_entry_test pes_movestep_stepchange_entry_test.cpp)
target_link_libraries(pes_movestep_stepchange_entry_test PRIVATE gfsim pesfmt pestranslated pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_stepchange_entry_test)

add_executable(pes_movestep_idleturn_entry_test pes_movestep_idleturn_entry_test.cpp)
target_link_libraries(pes_movestep_idleturn_entry_test PRIVATE gfsim pesfmt pestranslated pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_idleturn_entry_test)

add_executable(pes_movestep_gotorun_test pes_movestep_gotorun_test.cpp)
target_link_libraries(pes_movestep_gotorun_test PRIVATE gfsim pesfmt pestranslated pesmovestepcore GTest::gtest_main)
gtest_discover_tests(pes_movestep_gotorun_test)

add_executable(pes_movestep_run_test pes_movestep_run_test.cpp movestep_probe_stubs.cpp)
target_link_libraries(pes_movestep_run_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_movestep_run_test)
add_executable(pes_movestep_turn_test pes_movestep_turn_test.cpp)
target_link_libraries(pes_movestep_turn_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_movestep_turn_test)

add_executable(pes_playstate_test pes_playstate_test.cpp)
target_link_libraries(pes_playstate_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_playstate_test)

add_executable(pes_movestep_step_test pes_movestep_step_test.cpp)
target_link_libraries(pes_movestep_step_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_movestep_step_test)

add_executable(pes_camera_test pes_camera_test.cpp)
target_link_libraries(pes_camera_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_camera_test)

add_executable(pes_fixdemo_table_test pes_fixdemo_table_test.cpp)
target_link_libraries(pes_fixdemo_table_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fixdemo_table_test)

add_executable(pes_fixdemo_select_test pes_fixdemo_select_test.cpp)
target_link_libraries(pes_fixdemo_select_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fixdemo_select_test)

# The timeline is pure: the test compiles it directly instead of linking pesfmt (and the whole translated layer).
add_executable(pes_cutscene_timeline_test pes_cutscene_timeline_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/cutscene_timeline.cpp)
target_include_directories(pes_cutscene_timeline_test PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(pes_cutscene_timeline_test PRIVATE GTest::gtest_main)
gtest_discover_tests(pes_cutscene_timeline_test)

add_executable(pes_goal_anchor_test pes_goal_anchor_test.cpp)
target_link_libraries(pes_goal_anchor_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_goal_anchor_test)

add_executable(pes_proc_camera_test pes_proc_camera_test.cpp)
target_link_libraries(pes_proc_camera_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_proc_camera_test)

add_executable(pes_fox2_test pes_fox2_test.cpp)
target_link_libraries(pes_fox2_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fox2_test)

add_executable(pes_stadium_test pes_stadium_test.cpp)
target_link_libraries(pes_stadium_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_stadium_test)
add_executable(pes_lighting_test pes_lighting_test.cpp)
target_link_libraries(pes_lighting_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_lighting_test)

add_executable(pes_fmdl_uv_test pes_fmdl_uv_test.cpp)
target_link_libraries(pes_fmdl_uv_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_fmdl_uv_test)

add_executable(pes_effects_test pes_effects_test.cpp)
target_link_libraries(pes_effects_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_effects_test)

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

add_executable(pes_events_test pes_events_test.cpp)
target_link_libraries(pes_events_test PRIVATE gfsim pesfmt pestranslated GTest::gtest_main)
gtest_discover_tests(pes_events_test)

add_executable(pes_possession_test pes_possession_test.cpp)
target_link_libraries(pes_possession_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_possession_test)

add_executable(pes_outside_test pes_outside_test.cpp)
target_link_libraries(pes_outside_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_outside_test)

add_executable(pes_condition_loader_test pes_condition_test.cpp)
target_link_libraries(pes_condition_loader_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_condition_loader_test)
add_test(NAME parity_metrics_test
  COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/parity_metrics_test.py)

# Recorded-call emulator entry (frame_trace.run_recorded): synthetic snapshots, emulated with unicorn in the
# harness Python. Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_recorded_call_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_recorded_call.py'")
set_tests_properties(translate_recorded_call_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# Closure walk (xlate.capstone_decode bound, pdata.is_boundary, snapdiff's nothing-compiled exit): synthetic image,
# harness Python (capstone). Without GF_DIFF_PYTHON the test skips (77).
add_test(NAME translate_closure_walk_test
  COMMAND bash -c "[ -n \"$GF_DIFF_PYTHON\" ] || exit 77; \
\"$GF_DIFF_PYTHON\" '${CMAKE_SOURCE_DIR}/tools/dev/translate/test_closure_walk.py'")
set_tests_properties(translate_closure_walk_test PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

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

# Fast-gate selector: a mutated closure callee selects its recorded caller, an unrelated change selects nothing.
# Plain python3 (no harness Python), so it always runs.
add_test(NAME translate_select_recorded_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_select_recorded.py)
set_tests_properties(translate_select_recorded_test PROPERTIES TIMEOUT 120)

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

# readset.py's --windows classification: imports unicorn, so it runs under the harness Python (GF_DIFF_PYTHON) only.
if(DEFINED ENV{GF_DIFF_PYTHON})
  add_test(NAME readset_windows_test
    COMMAND $ENV{GF_DIFF_PYTHON} ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_readset_windows.py)
  set_tests_properties(readset_windows_test PROPERTIES TIMEOUT 120)
endif()

# The list of the functions the PES frame's library holds (layer_list.py), tools/build_pes_layer.sh's refusal of another image, and its units.
add_test(NAME translate_layer_list_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_layer_list.py)
add_test(NAME translate_build_layer_image_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_build_layer_image.py)
add_test(NAME translate_build_layer_units_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_build_layer_units.py)
# The callee closure of a new address (grow_layer.py), from the user's image.
if(DEFINED ENV{GF_DIFF_PYTHON} AND DEFINED ENV{PES_EXE})
  add_test(NAME translate_grow_layer_test
    COMMAND $ENV{GF_DIFF_PYTHON} ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_grow_layer.py)
  set_tests_properties(translate_grow_layer_test PROPERTIES TIMEOUT 120)
  add_test(NAME translate_segment_move_test
    COMMAND $ENV{GF_DIFF_PYTHON} ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_segment_move.py)
  set_tests_properties(translate_segment_move_test PROPERTIES TIMEOUT 60)
endif()
set_tests_properties(translate_layer_list_test translate_build_layer_image_test translate_build_layer_units_test PROPERTIES TIMEOUT 60)

# Adding one translated function must not recompile the layer: no pes_fn TU includes translated.hpp or the dispatch
# table, and one added member changes only its TU, translated.hpp and pes_dispatch_gen.cpp. Plain python3.
add_test(NAME translate_layer_headers_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_layer_headers.py)
set_tests_properties(translate_layer_headers_test PROPERTIES TIMEOUT 300)

# The sim-slot queue (tools/dev/simslot.sh) on a scratch lock: priority and arrival order, the slot count, the memory check
# and an old script's plain flock holder. Plain python3; never takes the real gf-sim.lock.
add_test(NAME simslot_queue_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/test_simslot.py ${CMAKE_SOURCE_DIR}/tools/dev/simslot.sh ${CMAKE_BINARY_DIR}/simslot_scratch)
set_tests_properties(simslot_queue_test PROPERTIES TIMEOUT 300)

# The GATE_TIER=branch selector on sample diffs, against this build's ninja graph (tools/dev/branch_select.py).
add_test(NAME branch_select_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/test_branch_select.py ${CMAKE_BINARY_DIR} ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR}/branch_select_scratch)
set_tests_properties(branch_select_test PROPERTIES TIMEOUT 900)

# GF_PES_SURVEY at pes_dispatch_missing: unset aborts as before; set lists every hit and exits nonzero, with or without
# a recovery. Builds the generated dispatch TU and pes_survey.hpp with a probe. Needs a C++ compiler.
add_test(NAME translate_pes_survey_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_pes_survey.py)
set_tests_properties(translate_pes_survey_test PROPERTIES TIMEOUT 300)

# untranslated_callees.py: the calls reached from a root, their call sites, and the hook plan's refusals. Plain python3
# (capstone, for the window check).
add_test(NAME translate_untranslated_callees_test
  COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/dev/translate/test_untranslated_callees.py)
set_tests_properties(translate_untranslated_callees_test PROPERTIES TIMEOUT 120)

# FixDemo camera record list (pes::BuildCameraList and the scene generators); pesrandom lives in gfsim, so the module's source is built in.
add_executable(pes_camera_list_test pes_camera_list_test.cpp ${CMAKE_SOURCE_DIR}/src/pes/fixdemo_camera_list.cpp)
target_link_libraries(pes_camera_list_test PRIVATE gfsim pesfmt GTest::gtest_main)
gtest_discover_tests(pes_camera_list_test)

add_executable(pes_registry_test pes_registry_test.cpp)
target_link_libraries(pes_registry_test PRIVATE pesfmt GTest::gtest_main)
gtest_discover_tests(pes_registry_test)
