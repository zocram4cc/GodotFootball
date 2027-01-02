cmake_minimum_required(VERSION 3.24)
project(GodotFootball LANGUAGES C CXX)
if(WIN32)
  enable_language(RC)
endif()

# ccache (with base_dir set to the worktrees' parent and hash_dir=false in the user's ccache.conf) shares objects across worktrees.
# An explicit launcher wins.
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
  set(CMAKE_C_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
  set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(GODOTCPP_API_VERSION 4.8 CACHE STRING "")
set(GODOTCPP_TARGET template_debug CACHE STRING "")
add_subdirectory(extern/godot-cpp)

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

if(WIN32)  # no system copy there
  FetchContent_Declare(zlib URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
                       URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23 EXCLUDE_FROM_ALL)
  set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(zlib)
  target_include_directories(zlibstatic PUBLIC $<BUILD_INTERFACE:${zlib_SOURCE_DIR}> $<BUILD_INTERFACE:${zlib_BINARY_DIR}>)
  add_library(ZLIB::ZLIB ALIAS zlibstatic)
else()
  find_package(ZLIB REQUIRED)
endif()

# What differs between Linux and Windows; each file is empty on the other one.
set(GF_OS src/os/file.cpp src/os/child_posix.cpp src/os/child_windows.cpp)
set(GF_OS_MATCH src/os/file.cpp src/os/fixed_memory_posix.cpp src/os/fixed_memory_windows.cpp src/os/program_posix.cpp src/os/program_windows.cpp)
add_library(pesfmt STATIC
  ${GF_OS}
  src/pes/strcode.cpp src/pes/cpk.cpp src/pes/fpk.cpp src/pes/vfs.cpp src/pes/vfs_sider.cpp src/pes/stadium_find.cpp src/pes/stadium_pack.cpp src/pes/usm.cpp src/pes/ask.cpp src/pes/skl.cpp
  src/pes/ftex.cpp src/pes/fmdl.cpp src/pes/pack_rules.cpp src/pes/mtar.cpp src/pes/gani.cpp src/pes/clips.cpp
  src/pes/fdc.cpp
  src/pes/dds.cpp src/pes/uniform_old.cpp
  src/pes/anim_names.cpp src/pes/uniform.cpp src/pes/uniform_parts.cpp src/pes/uniform_shader.cpp src/pes/editsave.cpp src/pes/edit_face.cpp src/pes/exe.cpp src/pes/handseq.cpp src/pes/locators.cpp src/pes/marking.cpp src/pes/fox2.cpp src/pes/staff.cpp src/pes/banner.cpp src/pes/stadium.cpp src/pes/old_stadium.cpp src/pes/stadium_light.cpp src/pes/lighting.cpp src/pes/rpd.cpp src/pes/atsh.cpp src/pes/sun_sky.cpp src/pes/sky_tables.cpp src/pes/effects.cpp src/pes/afp.cpp src/pes/afp_movie.cpp src/pes/afp_player.cpp src/pes/afp_font.cpp src/pes/audience.cpp src/pes/sound_bank.cpp src/pes/hca.cpp src/pes/sound_mix.cpp src/pes/sound_places.cpp src/pes/match_lists.cpp src/pes/match_report.cpp src/pes/officials/draw.cpp)
target_include_directories(pesfmt PUBLIC src)
target_link_libraries(pesfmt PUBLIC ZLIB::ZLIB)

# Teams of PES 17 to 21, from their EDIT saves and from team files (docs/edit.md).
target_sources(pesfmt PRIVATE src/pes/saves/save.cpp src/pes/saves/team_file.cpp src/pes/saves/format.cpp src/pes/saves/edit_folder.cpp src/pes/saves/system_file.cpp src/pes/saves/pes_system.cpp src/pes/saves/match_file.cpp)
add_executable(pes_teams apps/pes_teams.cpp)
target_link_libraries(pes_teams PRIVATE pesfmt)
set_target_properties(pes_teams PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

add_library(pesrig STATIC src/rig/rig.cpp src/rig/clip_pose.cpp src/rig/joint_pose.cpp)
target_link_libraries(pesrig PUBLIC pesfmt)

# Models of PES 14 to 17 (docs/re/pes-old-model.md).
add_library(pesoldmodel STATIC src/pes/old_model/model_file.cpp src/pes/old_model/mtl.cpp src/pes/old_model/old_model.cpp)
target_link_libraries(pesoldmodel PUBLIC pesrig)
add_executable(pes_old_model_check apps/pes_old_model_check.cpp)
target_link_libraries(pes_old_model_check PRIVATE pesoldmodel)
set_target_properties(pes_old_model_check PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

add_executable(pesfmt_dump apps/pesfmt_dump.cpp)
target_link_libraries(pesfmt_dump PRIVATE pesrig)
set_target_properties(pesfmt_dump PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

add_library(godotfootball SHARED
  src/gdext/register_types.cpp src/gdext/pes_library.cpp src/gdext/pes_texture.cpp src/gdext/pes_character.cpp
  src/gdext/pes_animation.cpp src/gdext/pes_marking.cpp src/gdext/pes_match.cpp src/gdext/pes_build.cpp src/gdext/pes_shadow_body.cpp src/gdext/pes_movie.cpp src/gdext/pes_hud.cpp src/gdext/pes_menu.cpp src/gdext/pes_match_lists.cpp src/gdext/pes_mesh.cpp src/gdext/pes_model.cpp src/gdext/pes_lighting.cpp src/gdext/pes_effects.cpp src/gdext/pes_turf.cpp src/gdext/pes_audience.cpp src/gdext/pes_audio.cpp src/gdext/pes_sound_stream.cpp src/gdext/pes_turf.cpp src/gdext/pes_skin.cpp src/gdext/pes_staff.cpp src/gdext/pes_system_file.cpp)
target_include_directories(godotfootball SYSTEM PRIVATE src/third_party)
# The commit the debug overlay names.
add_custom_target(build_commit ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DOUT=${CMAKE_BINARY_DIR}/commit/build_commit.h
                  -P ${CMAKE_SOURCE_DIR}/cmake/build_commit.cmake BYPRODUCTS ${CMAKE_BINARY_DIR}/commit/build_commit.h)
target_include_directories(godotfootball PRIVATE ${CMAKE_BINARY_DIR}/commit)
add_dependencies(godotfootball build_commit)
target_link_libraries(godotfootball PRIVATE pesrig godot-cpp pesfmt)
target_link_libraries(godotfootball PRIVATE pesoldmodel)
set_target_properties(godotfootball PROPERTIES
  PREFIX lib
  OUTPUT_NAME godotfootball
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/godot/bin
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/godot/bin)  # where Windows' .dll counts

# PES's own match in a process of its own (src/gdext/pes_match.hpp reads it). It needs the translated layer of the whole frame, which is made
# from the user's own PES2021.exe (PES_EXE) by tools/build_pes_layer.sh: `cmake --build build --target pes_match` runs that first (the first time
# takes long, so neither is part of a plain build). GF_PES_FRAME_LAYER names a library that is already made instead.
# Static and position-independent: its addresses must stay clear of the match's.
# A library made for another layout of PesState ends the link at "pes_layer_layout_N": build the library again (pes_state.hpp).
set(GF_PES_FRAME_LAYER "" CACHE FILEPATH "libpestranslated.a holding every function of a PES frame (empty: pes_layer builds it from PES_EXE)")
set(PES_EXE "$ENV{PES_EXE}" CACHE FILEPATH "your PES2021.exe")
set(_pes_frame_layer "${GF_PES_FRAME_LAYER}")
if(NOT _pes_frame_layer AND PES_EXE)
  set(_pes_frame_layer ${CMAKE_BINARY_DIR}/pes_layer/libpestranslated.a)
  # GF_PES_FAST_LAYER: the layer trained by a counted match and, where lld is there to link it, with ThinLTO (docs/ports/pes-port-SimSpeed.md); that
  # link takes some two minutes and 2.4 GB of memory the first time. It is what players get. It was off for a day, blamed for a hang of PES's own
  # start whose cause was unicorn 2.1.4 in pes_match_emulate (below). Not tried for Windows.
  option(GF_PES_FAST_LAYER "build the trained layer, with ThinLTO where lld is installed" ON)
  if(WIN32)
    set(_pes_layer_form --windows)
  elseif(GF_PES_FAST_LAYER)
    set(_pes_layer_form --profile ${CMAKE_SOURCE_DIR}/tools/dev/translate/layer_profile.txt.xz)
    find_program(PES_LLD ld.lld)
    if(PES_LLD)
      list(APPEND _pes_layer_form --cxxflags=-flto=thin)
      set(_pes_layer_link -fuse-ld=lld LINKER:--thinlto-cache-dir=${CMAKE_BINARY_DIR}/pes_layer/thinlto)
    endif()
  endif()
  add_custom_target(pes_layer COMMAND ${CMAKE_SOURCE_DIR}/tools/build_pes_layer.sh --exe ${PES_EXE} --out ${CMAKE_BINARY_DIR}/pes_layer ${_pes_layer_form}
                    BYPRODUCTS ${_pes_frame_layer} USES_TERMINAL VERBATIM COMMAND_EXPAND_LISTS)
endif()
# The check builds compare what is read and written, which only the slower form of the layer records (build_layer.py --by-lookup).
# GF_PES_CHECK_LAYER names such a library that is already made; else pes_layer_check builds one when a check build asks for it.
set(GF_PES_CHECK_LAYER "" CACHE FILEPATH "libpestranslated.a built with --by-lookup, for pes_match_check and the like")
set(_pes_check_layer "${GF_PES_CHECK_LAYER}")
if(NOT _pes_check_layer AND PES_EXE)
  set(_pes_check_layer ${CMAKE_BINARY_DIR}/pes_layer_check/libpestranslated.a)
  add_custom_target(pes_layer_check COMMAND ${CMAKE_SOURCE_DIR}/tools/build_pes_layer.sh --exe ${PES_EXE} --out ${CMAKE_BINARY_DIR}/pes_layer_check --by-lookup $<$<BOOL:${WIN32}>:--windows>
                    BYPRODUCTS ${_pes_check_layer} USES_TERMINAL VERBATIM COMMAND_EXPAND_LISTS)
elseif(NOT _pes_check_layer)
  set(_pes_check_layer "${_pes_frame_layer}")  # does not link if it is of the plain form
endif()
if(_pes_frame_layer)
  # What stands in the place of translated functions, written by hand (src/pes/pes_replace.hpp). Bit for bit PES's arithmetic: no fused steps.
  # No check run has proven these: PES's own stay in pes_match.
  set(_pes_by_hand_unproven)
  set(_pes_by_hand
      src/pes/stamina/stamina.cpp
      src/pes/stamina/pes_adapter.cpp
      src/pes/footwork/style.cpp
      src/pes/player_skills/pes_adapter.cpp
      src/pes/cutscenes/pes_adapter.cpp
      src/pes/player_skills/skills.cpp
      src/pes/running/pace.cpp
      src/pes/running/curve.cpp
      src/pes/running/pes_adapter.cpp
      src/pes/avoidance/avoidance.cpp
      src/pes/avoidance/pes_adapter.cpp
      src/pes/ball_flight/flight.cpp
      src/pes/ball_flight/ground.cpp
      src/pes/ball_flight/track.cpp
      src/pes/ball_flight/pes_adapter.cpp
      src/pes/dive/dive.cpp
      src/pes/dive/pes_adapter.cpp
      src/pes/foul/foul.cpp
      src/pes/foul/pes_adapter.cpp
      src/pes/carrier_choice/choice.cpp
      src/pes/carrier_choice/pes_adapter.cpp
      src/pes/keeper_think/pes_adapter.cpp
      src/pes/carrier_keeper_clear/pes_adapter.cpp
      src/pes/carrier_keeper_short/pes_adapter.cpp
      src/pes/carrier_keeper_pass/pes_adapter.cpp
      src/pes/carrier_keeper_carry/pes_adapter.cpp
      src/pes/carrier_cross/pes_adapter.cpp
      src/pes/carrier_high_ball/pes_adapter.cpp
      src/pes/carrier_restart_kick/pes_adapter.cpp
      src/pes/carrier_dribble/pes_adapter.cpp
      src/pes/carrier_kick/pes_adapter.cpp
      src/pes/carrier_safe_pass/pes_adapter.cpp
      src/pes/carrier_to_target/pes_adapter.cpp
      src/pes/carrier_asked_for/pes_adapter.cpp
      src/pes/carrier_long_ball/pes_adapter.cpp
      src/pes/carrier_early_cross/pes_adapter.cpp
      src/pes/carrier_change_sides/pes_adapter.cpp
      src/pes/carrier_one_two_pass/pes_adapter.cpp
      src/pes/carrier_clear/pes_adapter.cpp
      src/pes/carrier_feint/pes_adapter.cpp
      src/pes/carrier_passes/passes.cpp
      src/pes/carrier_passes/pes_adapter.cpp
      src/pes/carrier_list/list.cpp
      src/pes/carrier_list/pes_adapter.cpp
      src/pes/carrier_space/space.cpp
      src/pes/carrier_space/pes_adapter.cpp
      src/pes/carrier_forward/forward.cpp
      src/pes/carrier_forward/pes_adapter.cpp
      src/pes/carrier_plan/plan.cpp
      src/pes/carrier_plan/pes_adapter.cpp
      src/pes/carrier_shot/shot.cpp
      src/pes/carrier_shot/pes_adapter.cpp
      src/pes/goal/goal.cpp
      src/pes/goal/pes_adapter.cpp
      src/pes/offside/line.cpp
      src/pes/offside/offside.cpp
      src/pes/offside/pes_adapter.cpp
      src/pes/referee/advantage.cpp
      src/pes/referee/chance.cpp
      src/pes/referee/pes_adapter.cpp
      src/pes/restart/restart.cpp
      src/pes/restart/pes_adapter.cpp
      src/pes/guarded/constants.cpp
      src/pes/guarded/guarded.cpp
      src/pes/guarded/match_env.cpp
      src/pes/guarded/match_objects.cpp
      src/pes/guarded/physics.cpp
      src/pes/guarded/sound.cpp
      src/pes/guarded/registry.cpp
      src/pes/guarded/scene_settings.cpp
      src/pes/guarded/stadium.cpp
      src/pes/line_places/heights.cpp
      src/pes/line_places/pes_adapter.cpp
      src/pes/line_places/places.cpp
      src/pes/line_width/pes_adapter.cpp
      src/pes/line_width/width.cpp
      src/pes/men_by_lines/pes_adapter.cpp
      src/pes/chance_run/pes_adapter.cpp
      src/pes/chance_who/pes_adapter.cpp
      src/pes/counter_named/pes_adapter.cpp
      src/pes/counter_run/pes_adapter.cpp
      src/pes/second_line_run/pes_adapter.cpp
      src/pes/goal_get/pes_adapter.cpp
      src/pes/overlap_run/pes_adapter.cpp
      src/pes/overlap_run/overlap.cpp
      src/pes/centering_get_stop/pes_adapter.cpp
      src/pes/centering_get_choose/pes_adapter.cpp
      src/pes/run_choice/pes_adapter.cpp
      src/pes/run_stop/away.cpp
      src/pes/run_stop/pass.cpp
      src/pes/run_stop/pes_adapter.cpp
      src/pes/run_stop/reasons.cpp
      src/pes/run_stop/when.cpp
      src/pes/stop_list/ahead.cpp
      src/pes/stop_list/another.cpp
      src/pes/stop_list/cross.cpp
      src/pes/stop_list/end.cpp
      src/pes/stop_list/for_a_cross.cpp
      src/pes/stop_list/out_wide.cpp
      src/pes/stop_list/pes_adapter.cpp
      src/pes/stop_list/shut.cpp
      src/pes/stop_list/spent.cpp
      src/pes/stop_list/too_late.cpp
      src/pes/stop_list/towards_goal.cpp
      src/pes/stop_list/wide.cpp
      src/pes/runs/pes_adapter.cpp
      src/pes/side_has_ball/pes_adapter.cpp
      src/pes/team_lines/corrections.cpp
      src/pes/team_lines/pes_adapter.cpp
      src/pes/team_lines/with_the_ball.cpp
      src/pes/team_lines/without_the_ball.cpp
      src/pes/support/pes_adapter.cpp
      src/pes/support/support.cpp
      src/pes/defender_tackle/tackle.cpp
      src/pes/defender_tackle/pes_adapter.cpp
      src/pes/keeper_save/save.cpp
      src/pes/keeper_save/pes_adapter.cpp
      src/pes/keeper_rush/rush.cpp
      src/pes/keeper_rush/pes_adapter.cpp
      src/pes/defender_press/press.cpp
      src/pes/defender_press/pes_adapter.cpp
      src/pes/marking/orders.cpp
      src/pes/marking/handover.cpp
      src/pes/marking/needs.cpp
      src/pes/marking/continuity.cpp
      src/pes/marking/pairing.cpp
      src/pes/marking/may_mark.cpp
      src/pes/marking/plan.cpp
      src/pes/marking/set_pieces.cpp
      src/pes/mark_place/place.cpp
      src/pes/mark_place/choose.cpp
      src/pes/mark_place/pes_adapter.cpp
      src/pes/marking/pes_adapter.cpp
      src/pes/defender_cover/when.cpp
      src/pes/defender_cover/places.cpp
      src/pes/defender_cover/men.cpp
      src/pes/defender_cover/pes_adapter.cpp
      src/pes/match_up/match_up.cpp
      src/pes/match_up/pes_adapter.cpp
      src/pes/footwork/direction.cpp
      src/pes/footwork/pes_adapter.cpp
      src/pes/carrier_in_front/pes_adapter.cpp
      src/pes/carrier_one_two/pes_adapter.cpp
      src/pes/kick_skill/skill.cpp
      src/pes/kick_skill/pes_adapter.cpp
      src/pes/kick_contact/contact.cpp
      src/pes/kick_contact/pes_adapter.cpp
      src/pes/kick_error/by_clip.cpp
      src/pes/kick_error/error.cpp
      src/pes/kick_error/placing.cpp
      src/pes/kick_error/quality.cpp
      src/pes/kick_error/sides.cpp
      src/pes/kick_error/pes_adapter.cpp
      src/pes/kick_pressure/pressure.cpp
      src/pes/kick_pressure/pes_adapter.cpp
      src/pes/kick_speed/speed.cpp
      src/pes/kick_speed/pes_adapter.cpp
      src/pes/set_pieces/takers.cpp
      src/pes/set_pieces/wall.cpp
      src/pes/set_pieces/pes_adapter.cpp
      src/pes/computer_coach/style.cpp
      src/pes/computer_coach/substitutions.cpp
      src/pes/computer_coach/pes_adapter.cpp
      src/pes/match_periods/periods.cpp
      src/pes/match_periods/clock.cpp
      src/pes/match_periods/final_whistle.cpp
      src/pes/match_periods/pes_adapter.cpp
      src/pes/match_steps/stoppages.cpp
      src/pes/match_steps/pes_adapter.cpp
      src/pes/ai_brain/pes_adapter.cpp
      src/pes/carrier_think/pes_adapter.cpp
      src/pes/think/pes_adapter.cpp
      src/pes/think_cadence/pes_adapter.cpp
      src/pes/without_ball/pes_adapter.cpp)
  list(APPEND _pes_by_hand src/pes/packed_makers/pes_adapter.cpp src/pes/packed_makers/not_in_the_exe.cpp src/pes/packed_makers/own_kits_adapter.cpp src/pes/dice/pes_adapter.cpp src/pes/trap_error/error.cpp src/pes/trap_error/pes_adapter.cpp
       src/pes/trap_target/target.cpp src/pes/trap_target/pes_adapter.cpp
       src/pes/ball_owner/owner.cpp src/pes/ball_owner/pes_adapter.cpp
       src/pes/trap_permission/permission.cpp src/pes/trap_permission/pes_adapter.cpp)
  # What PES's rules ask most: bearings, men, orders, records (src/pes/asked and the like).
  list(APPEND _pes_by_hand src/pes/asked/pes_adapter.cpp
       src/pes/asked_more/pes_adapter.cpp
       src/pes/asked_of_men/pes_adapter.cpp
       src/pes/asked_rest/pes_adapter.cpp
       src/pes/bearings/bearings.cpp
       src/pes/bearings/pes_adapter.cpp
       src/pes/dribble_target/pes_adapter.cpp
       src/pes/event_records/pes_adapter.cpp
       src/pes/kept_thoughts/pes_adapter.cpp
       src/pes/match_registry/pes_adapter.cpp
       src/pes/order_traits/pes_adapter.cpp
       src/pes/side_orders/pes_adapter.cpp
       src/pes/small_records/pes_adapter.cpp)
  list(APPEND _pes_by_hand src/pes/square_root/thunk.cpp
       src/pes/restart_kicks/pes_adapter.cpp
       src/pes/small_fields/pes_adapter.cpp
       src/pes/short_answers/pes_adapter.cpp
       src/pes/coming_short_tally/pes_adapter.cpp
       src/pes/merge_records/pes_adapter.cpp
       src/pes/cover_still_due/pes_adapter.cpp
       src/pes/partner_way/pes_adapter.cpp
       src/pes/command_grade/pes_adapter.cpp
       src/pes/move_pace/pes_adapter.cpp
       src/pes/chance_record/pes_adapter.cpp
       src/pes/point_near_play/pes_adapter.cpp
       src/pes/wide_man_held/pes_adapter.cpp
       src/pes/clock_allowance/pes_adapter.cpp
       src/pes/shot_kind/pes_adapter.cpp
       src/pes/bowed_point/pes_adapter.cpp
       src/pes/run_side_turn/pes_adapter.cpp
       src/pes/feint_first_way/pes_adapter.cpp
       src/pes/run_target/pes_adapter.cpp
       src/pes/far_side_target/pes_adapter.cpp
       src/pes/run_ruled_out/pes_adapter.cpp
       src/pes/pad_on_side/pes_adapter.cpp
       src/pes/their_ball_man/pes_adapter.cpp
       src/pes/crossing_free_kick/pes_adapter.cpp
       src/pes/action_here/pes_adapter.cpp
       src/pes/keeper_may_throw/pes_adapter.cpp
       src/pes/scripted_dead_ball/pes_adapter.cpp
       src/pes/feint_choice/pes_adapter.cpp
       src/pes/room_ahead/pes_adapter.cpp
       src/pes/gauge_light/gauge.cpp
       src/pes/gauge_light/pes_adapter.cpp
       src/pes/player_records/records.cpp
       src/pes/player_records/pes_adapter.cpp
       src/pes/marking_needs/other_marker.cpp
       src/pes/marking_needs/may_leave.cpp
       src/pes/marking_needs/may_swap.cpp
       src/pes/marking_needs/left_alone.cpp
       src/pes/marking_needs/at_restart.cpp
       src/pes/marking_needs/may_mark_there.cpp
       src/pes/marking_needs/among_set_men.cpp
       src/pes/marking_needs/inside_ball.cpp
       src/pes/marking_needs/may_pair.cpp
       src/pes/marking_needs/by_the_spot.cpp
       src/pes/marking_needs/wide_outlet.cpp
       src/pes/marking_needs/pes_adapter.cpp
       src/pes/ball_action/choose.cpp
       src/pes/ball_action/pes_adapter.cpp
       src/pes/run_point/taken.cpp
       src/pes/run_point/pes_adapter.cpp
       src/pes/kick_order/order.cpp
       src/pes/kick_order/pes_adapter.cpp
       src/pes/area_ball/ball.cpp
       src/pes/area_ball/pes_adapter.cpp
       src/pes/match_minute/minute.cpp
       src/pes/match_minute/pes_adapter.cpp
       src/pes/cutback_spot/spot.cpp
       src/pes/cutback_spot/pes_adapter.cpp
       src/pes/renew_action/renew.cpp
       src/pes/renew_action/pes_adapter.cpp
       src/pes/man_flags/flags.cpp
       src/pes/man_flags/pes_adapter.cpp
       src/pes/ball_chaser/chaser.cpp
       src/pes/ball_chaser/pes_adapter.cpp
       src/pes/place_weight/weight.cpp
       src/pes/place_weight/pes_adapter.cpp
       src/pes/ranking_merge/merge.cpp
       src/pes/ranking_merge/pes_adapter.cpp
       src/pes/tagged_spot/record.cpp
       src/pes/tagged_spot/pes_adapter.cpp
       src/pes/defender_search/pes_adapter.cpp
       src/pes/defender_reach/pes_adapter.cpp
       src/pes/pitch_area/pes_adapter.cpp
       src/pes/pitch_zones/pes_adapter.cpp
       src/pes/arrival_slot/pes_adapter.cpp
       src/pes/marked_round/pes_adapter.cpp
       src/pes/kick_allowed/pes_adapter.cpp
       src/pes/choose_receiver/pes_adapter.cpp
       src/pes/run_crosses/pes_adapter.cpp
       src/pes/restart_spot/pes_adapter.cpp
       src/pes/line_step/pes_adapter.cpp
       src/pes/nearest_to_point/pes_adapter.cpp
       src/pes/sort_by_distance/pes_adapter.cpp
       src/pes/copy_record/pes_adapter.cpp
       src/pes/trail_update/pes_adapter.cpp
       src/pes/scene_dispatch/pes_adapter.cpp
       src/pes/merge_halves/pes_adapter.cpp
       src/pes/action_refresh/pes_adapter.cpp
       src/pes/small_lookups/pes_adapter.cpp
       src/pes/man_state_handed/pes_adapter.cpp
       src/pes/command/pes_adapter.cpp
       src/pes/command_base_position/pes_adapter.cpp
       src/pes/dead_ball_hold/pes_adapter.cpp
       src/pes/ground_bearing/pes_adapter.cpp
       src/pes/run_fitness/pes_adapter.cpp
       src/pes/target_before_box/pes_adapter.cpp
       src/pes/task_grade/pes_adapter.cpp
       src/pes/head_height_time/pes_adapter.cpp
       src/pes/target_ahead_empty/pes_adapter.cpp
       src/pes/goal_view_ahead/pes_adapter.cpp
       src/pes/spot_refusal/pes_adapter.cpp
       src/pes/go_with_run/pes_adapter.cpp
       src/pes/course_threat/pes_adapter.cpp
       src/pes/set_piece_near/pes_adapter.cpp
       src/pes/near_the_target/pes_adapter.cpp
       src/pes/coach_attack/pes_adapter.cpp
       src/pes/way_clear/pes_adapter.cpp
       src/pes/mates_in_sector/pes_adapter.cpp
       src/pes/into_the_field/pes_adapter.cpp
       src/pes/coach_keeper_off/pes_adapter.cpp
       src/pes/either_side_of_him/pes_adapter.cpp
       src/pes/turning_path/pes_adapter.cpp
       src/pes/there_in_time/pes_adapter.cpp
       src/pes/buffered_rotate/pes_adapter.cpp
       src/pes/named_by_order/pes_adapter.cpp
       src/pes/wide_place/pes_adapter.cpp
       src/pes/keeper_memory/pes_adapter.cpp
       src/pes/keeper_block_point/point.cpp
       src/pes/keeper_block_point/pes_adapter.cpp
       src/pes/run_through/way.cpp
       src/pes/run_through/pes_adapter.cpp
       src/pes/men_by_distance/men.cpp
       src/pes/men_by_distance/pes_adapter.cpp
       src/pes/keeper_claim/claim.cpp
       src/pes/keeper_claim/pes_adapter.cpp
       src/pes/point_race/race.cpp
       src/pes/point_race/pes_adapter.cpp
       src/pes/action_correction/correct.cpp
       src/pes/action_correction/pes_adapter.cpp
       src/pes/group_code/pes_adapter.cpp
       src/pes/foul_chance/chance.cpp
       src/pes/foul_chance/pes_adapter.cpp
       src/pes/man_record/record.cpp
       src/pes/man_record/pes_adapter.cpp
       src/pes/by_the_ball/near.cpp
       src/pes/by_the_ball/pes_adapter.cpp
       src/pes/time_share/share.cpp
       src/pes/time_share/pes_adapter.cpp
       src/pes/coach_may_change/may.cpp
       src/pes/coach_may_change/pes_adapter.cpp
       src/pes/goal_view/view.cpp
       src/pes/goal_view/pes_adapter.cpp
       src/pes/scene_glue/pes_adapter.cpp
       src/pes/mark_place/depth.cpp
       src/pes/mark_place/rate.cpp
       src/pes/mark_place/blend_x.cpp
       src/pes/mark_place/blend_z.cpp
       src/pes/post_play_run/pes_adapter.cpp
       src/pes/post_play_run/post_play.cpp
       src/pes/pairs_3by3/pes_adapter.cpp
       src/pes/lane_style_lists/pes_adapter.cpp
       src/pes/man_plans_clear/clear.cpp
       src/pes/man_plans_clear/pes_adapter.cpp
       src/pes/reach_time/pes_adapter.cpp
       src/pes/room_grade/pes_adapter.cpp
       src/pes/brain_gate/gate.cpp
       src/pes/brain_gate/pes_adapter.cpp
       src/pes/runs_cross/cross.cpp
       src/pes/runs_cross/pes_adapter.cpp
       src/pes/keeper_hands/hands.cpp
       src/pes/keeper_hands/pes_adapter.cpp
       src/pes/depth_share/pes_adapter.cpp
       src/pes/press_gate/gate.cpp
       src/pes/press_gate/pes_adapter.cpp
       src/pes/zone_lines/lines.cpp
       src/pes/zone_lines/pes_adapter.cpp
       src/pes/curve_best/curve.cpp
       src/pes/curve_best/pes_adapter.cpp
       src/pes/ahead_stop/stop.cpp
       src/pes/ahead_stop/pes_adapter.cpp
       src/pes/shot_aim/aim.cpp
       src/pes/shot_aim/pes_adapter.cpp
       src/pes/mark_whom/points.cpp
       src/pes/mark_whom/pes_adapter.cpp
       src/pes/his_marker/pes_adapter.cpp
       src/pes/way_to_point/pes_adapter.cpp
       src/pes/box_point/pes_adapter.cpp
       src/pes/goal_arc/pes_adapter.cpp
       src/pes/way_through_line/pes_adapter.cpp
       src/pes/opponent_at_point/pes_adapter.cpp
       src/pes/ranked_men/pes_adapter.cpp
       src/pes/side_room/pes_adapter.cpp
       src/pes/candidate_order/pes_adapter.cpp
       src/pes/point_for_man/pes_adapter.cpp
       src/pes/choice_list/pes_adapter.cpp
       src/pes/order_level/pes_adapter.cpp
       src/pes/partner_wait/pes_adapter.cpp
       src/pes/depth_by_count/pes_adapter.cpp
       src/pes/since_mark/pes_adapter.cpp
       src/pes/meet_ball/pes_adapter.cpp
       src/pes/meet_ball/answers_adapter.cpp
       src/pes/mate_around/pes_adapter.cpp
       src/pes/merge_by_key/pes_adapter.cpp
       src/pes/copy_list/pes_adapter.cpp
       src/pes/action_tally/pes_adapter.cpp
       src/pes/man_at_point/pes_adapter.cpp
       src/pes/short_bits/pes_adapter.cpp
       src/pes/move_pace_tackle/pes_adapter.cpp
       src/pes/ball_to_point_markwhom/pes_adapter.cpp
       src/pes/man_ahead_tackle/pes_adapter.cpp)
  list(APPEND _pes_by_hand src/pes/chance_way/pes_adapter.cpp
       src/pes/chance_asked/pes_adapter.cpp
       src/pes/body_heights/pes_adapter.cpp
       src/pes/lead_place/pes_adapter.cpp
       src/pes/run_given_up/pes_adapter.cpp
       src/pes/better_placed/pes_adapter.cpp
       src/pes/place_cost/pes_adapter.cpp
       src/pes/room_across/pes_adapter.cpp
       src/pes/reach_the_ball/pes_adapter.cpp
       src/pes/wide_drift/pes_adapter.cpp
       src/pes/holder_across_path/pes_adapter.cpp
       src/pes/idle_or_asked/pes_adapter.cpp
       src/pes/named_id/pes_adapter.cpp
       src/pes/man_entry/pes_adapter.cpp
       src/pes/wide_ball_way/pes_adapter.cpp
       src/pes/stand_place/pes_adapter.cpp
       src/pes/turn_marks/pes_adapter.cpp
       src/pes/line_depth/pes_adapter.cpp
       src/pes/small_tests/pes_adapter.cpp
       src/pes/listed_id/pes_adapter.cpp
       src/pes/changed_weight/pes_adapter.cpp
       src/pes/runs/priorities_adapter.cpp
       src/pes/run_choice/even_so_adapter.cpp
       src/pes/opponents_near/pes_adapter.cpp
       src/pes/marking_reach/pes_adapter.cpp
       src/pes/side_man/listed_adapter.cpp
       src/pes/side_man/kicking_adapter.cpp
       src/pes/side_man/pes_adapter.cpp
       src/pes/cross_mate/pes_adapter.cpp
       src/pes/spot_worth/pes_adapter.cpp
       src/pes/singled_out/pes_adapter.cpp
       src/pes/runner_served/pes_adapter.cpp
       src/pes/way_cut/pes_adapter.cpp
       src/pes/feint_past/pes_adapter.cpp
       src/pes/spot_contest/pes_adapter.cpp
       src/pes/men_in_sector/pes_adapter.cpp
       src/pes/first_markers/pes_adapter.cpp
       src/pes/marker_goes_along/pes_adapter.cpp
       src/pes/chance_run/loose_ball_adapter.cpp
       src/pes/chance_run/turning_carrier_adapter.cpp
       src/pes/chance_run/plain_place_adapter.cpp
       src/pes/carrier_forward/open_side_adapter.cpp
       src/pes/goal_point/pes_adapter.cpp
       src/pes/goal_get/lurker_adapter.cpp
       src/pes/crossing_restart/pes_adapter.cpp
       src/pes/carrier_think/plain_command_adapter.cpp
       src/pes/restart_part/pes_adapter.cpp
       src/pes/restart_walk/pes_adapter.cpp
       src/pes/restart_walk/facing_adapter.cpp
       src/pes/restart_walk/delay_adapter.cpp
       src/pes/line_joins/pes_adapter.cpp
       src/pes/slot_of_handle/pes_adapter.cpp
       src/pes/ball_into_goal/pes_adapter.cpp
       src/pes/requests/pes_adapter.cpp
       src/pes/two_parts/pes_adapter.cpp
       src/pes/record_table/pes_adapter.cpp
       src/pes/diagonal_run/diagonal.cpp
       src/pes/diagonal_run/search.cpp
       src/pes/diagonal_run/tests.cpp
       src/pes/diagonal_run/where.cpp
       src/pes/diagonal_run/pes_adapter.cpp
       src/pes/chance_worth/pes_adapter.cpp
       src/pes/counter_may/pes_adapter.cpp
       src/pes/receiver_room/pes_adapter.cpp
       src/pes/goal_line_reach/pes_adapter.cpp
       src/pes/box_arrival/pes_adapter.cpp
       src/pes/pass_scores/pes_adapter.cpp
       src/pes/level_lean/pes_adapter.cpp
       src/pes/go_for_ball/pes_adapter.cpp
       src/pes/contest_ball/pes_adapter.cpp
       src/pes/ball_send_on/pes_adapter.cpp
       src/pes/order_value/pes_adapter.cpp
       src/pes/state_break/pes_adapter.cpp
       src/pes/wing_pair/pes_adapter.cpp
       src/pes/run_searches/window.cpp
       src/pes/run_searches/men_wanted.cpp
       src/pes/run_searches/better_placed.cpp
       src/pes/run_searches/stays_back.cpp
       src/pes/run_searches/room.cpp
       src/pes/run_searches/may_go.cpp
       src/pes/run_searches/pes_adapter.cpp
       src/pes/toward_named/pes_adapter.cpp
       src/pes/record_list/pes_adapter.cpp
       src/pes/steered_may/pes_adapter.cpp
       src/pes/kind_tests/pes_adapter.cpp
       src/pes/side_step/pes_adapter.cpp
       src/pes/ball_to_point/pes_adapter.cpp
       src/pes/in_the_way/pes_adapter.cpp
       src/pes/by_their_line/pes_adapter.cpp
       src/pes/goal_men/list.cpp
       src/pes/goal_men/pes_adapter.cpp
       src/pes/position_rating/rating.cpp
       src/pes/position_rating/pes_adapter.cpp
       src/pes/named_men/pes_adapter.cpp
       src/pes/cone_count/pes_adapter.cpp
       src/pes/spot_measure/pes_adapter.cpp
       src/pes/spot_measure/flags_adapter.cpp
       src/pes/spot_measure/lanes.cpp
       src/pes/spot_measure/lanes_adapter.cpp
       src/pes/spot_measure/ruled_out.cpp
       src/pes/spot_measure/ruled_out_adapter.cpp
       src/pes/ball_meeting/meeting.cpp
       src/pes/ball_meeting/pes_adapter.cpp
       src/pes/ball_to_play/to_play.cpp
       src/pes/ball_to_play/pes_adapter.cpp
       src/pes/seen_ahead/pes_adapter.cpp
       src/pes/cross_men/air.cpp
       src/pes/cross_men/going_in.cpp
       src/pes/cross_men/meant_for.cpp
       src/pes/cross_men/target.cpp
       src/pes/cross_men/free_man.cpp
       src/pes/cross_men/pes_adapter.cpp
       src/pes/chance_who_search/bars_adapter.cpp
       src/pes/chance_who_search/pes_adapter.cpp
       src/pes/segment_foot/pes_adapter.cpp
       src/pes/set_off_rest/pes_adapter.cpp
       src/pes/side_ball_man/pes_adapter.cpp
       src/pes/late_block_memo/pes_adapter.cpp
       src/pes/target_lane/pes_adapter.cpp
       src/pes/plan_clock/pes_adapter.cpp
       src/pes/first_to_ball/pes_adapter.cpp
       src/pes/run_spot/pes_adapter.cpp
       src/pes/cross_coming/pes_adapter.cpp
       src/pes/target_close/pes_adapter.cpp
       src/pes/poacher_aim/pes_adapter.cpp
       src/pes/partner_alongside/pes_adapter.cpp
       src/pes/far_side_run/pes_adapter.cpp
       src/pes/thought_command/pes_adapter.cpp
       src/pes/long_ball_loose/pes_adapter.cpp
       src/pes/cover_sides/pes_adapter.cpp
       src/pes/coach_waiting/pes_adapter.cpp
       src/pes/restart_stand/pes_adapter.cpp
       src/pes/bench_place/pes_adapter.cpp
       src/pes/between_him/pes_adapter.cpp
       src/pes/man_fit/pes_adapter.cpp
       src/pes/level_filter/pes_adapter.cpp
       src/pes/unattended_count/pes_adapter.cpp
       src/pes/short_questions/pes_adapter.cpp
       src/pes/chance_main/rules.cpp
       src/pes/chance_main/pes_adapter.cpp
       src/pes/record_frames/pes_adapter.cpp
       src/pes/kind38_asks/pes_adapter.cpp
       src/pes/small_asks/pes_adapter.cpp
       src/pes/merge_sort/pes_adapter.cpp
       src/pes/kind_choice/rules.cpp
       src/pes/kind_choice/pes_adapter.cpp
       src/pes/recent_forward/rules.cpp
       src/pes/recent_forward/pes_adapter.cpp
       src/pes/meet_code/rules.cpp
       src/pes/meet_code/pes_adapter.cpp
       src/pes/ball_meet/rules.cpp
       src/pes/ball_meet/pes_adapter.cpp
       src/pes/side_point/pes_adapter.cpp
       src/pes/eased_step/rules.cpp
       src/pes/eased_step/pes_adapter.cpp
       src/pes/slot_refresh/pes_adapter.cpp
       src/pes/cover_code/rules.cpp
       src/pes/cover_code/pes_adapter.cpp
       src/pes/mate_through/rules.cpp
       src/pes/mate_through/pes_adapter.cpp
       src/pes/man_slot_codes/rules.cpp
       src/pes/man_slot_codes/pes_adapter.cpp
       src/pes/goes_near_ball/rules.cpp
       src/pes/goes_near_ball/pes_adapter.cpp
       src/pes/chance_way_far/pes_adapter.cpp
       src/pes/run_from_deep/pes_adapter.cpp
       src/pes/run_facing/pes_adapter.cpp
       src/pes/run_mate_wide/pes_adapter.cpp
       src/pes/goal_side/pes_adapter.cpp
       src/pes/kick_side/pes_adapter.cpp
       src/pes/back_line_anew/pes_adapter.cpp
       src/pes/restart_asks/pes_adapter.cpp
       src/pes/holding_line/pes_adapter.cpp
       src/pes/near_touch/pes_adapter.cpp
       src/pes/mark_pick/pes_adapter.cpp
       src/pes/stoppage_place/pes_adapter.cpp
       src/pes/merge_chunks/pes_adapter.cpp
       src/pes/packed_time/pes_adapter.cpp
       src/pes/go_for_ball_runsearches/pes_adapter.cpp
       src/pes/go_for_ball_runsearches/go.cpp
       src/pes/sorted_merge_spacebehind/pes_adapter.cpp
       src/pes/spot_worth_chancemain/rules.cpp
       src/pes/spot_worth_chancemain/pes_adapter.cpp)
  list(APPEND _pes_by_hand src/pes/second_line_search/across.cpp
       src/pes/second_line_search/beyond.cpp
       src/pes/second_line_search/third_man.cpp
       src/pes/second_line_search/room.cpp
       src/pes/second_line_search/room_adapter.cpp
       src/pes/second_line_search/gates.cpp
       src/pes/second_line_search/gates_adapter.cpp
       src/pes/second_line_search/may_go.cpp
       src/pes/second_line_search/may_go_adapter.cpp
       src/pes/second_line_search/ready.cpp
       src/pes/second_line_search/ready_adapter.cpp
       src/pes/second_line_search/crossing.cpp
       src/pes/second_line_search/crossing_adapter.cpp
       src/pes/second_line_search/wide_spot.cpp
       src/pes/second_line_search/wide_spot_adapter.cpp
       src/pes/second_line_search/set_up.cpp
       src/pes/second_line_search/wide.cpp
       src/pes/second_line_search/pes_adapter.cpp
       src/pes/feint_at_man/at_man.cpp
       src/pes/feint_at_man/pes_adapter.cpp
       src/pes/way_points/step.cpp
       src/pes/way_points/pes_adapter.cpp
       src/pes/mate_across/mate.cpp
       src/pes/mate_across/pes_adapter.cpp
       src/pes/cross_rating/rating.cpp
       src/pes/cross_rating/pes_adapter.cpp
       src/pes/clash_mark/mark.cpp
       src/pes/clash_mark/pes_adapter.cpp
       src/pes/man_ahead_side/side.cpp
       src/pes/man_ahead_side/pes_adapter.cpp
       src/pes/man_excused/excused.cpp
       src/pes/man_excused/pes_adapter.cpp
       src/pes/match_snapshot/snapshot.cpp
       src/pes/match_snapshot/pes_adapter.cpp
       src/pes/their_man/their.cpp
       src/pes/their_man/pes_adapter.cpp
       src/pes/none_of_theirs/none.cpp
       src/pes/none_of_theirs/pes_adapter.cpp
       src/pes/aim_point/aim.cpp
       src/pes/aim_point/pes_adapter.cpp
       src/pes/order_turnover/turnover.cpp
       src/pes/order_turnover/pes_adapter.cpp
       src/pes/past_line_ball/reach.cpp
       src/pes/past_line_ball/pes_adapter.cpp
       src/pes/team_wish/wish.cpp
       src/pes/team_wish/pes_adapter.cpp
       src/pes/slots_reset/reset.cpp
       src/pes/slots_reset/pes_adapter.cpp
       src/pes/order_kinds/kinds.cpp
       src/pes/order_kinds/pes_adapter.cpp
       src/pes/turn_between/turn.cpp
       src/pes/turn_between/pes_adapter.cpp
       src/pes/emptied_record/empty.cpp
       src/pes/emptied_record/pes_adapter.cpp
       src/pes/offset_by_heading/offset.cpp
       src/pes/offset_by_heading/pes_adapter.cpp
       src/pes/side_forward/forward.cpp
       src/pes/side_forward/pes_adapter.cpp
       src/pes/bounded_copy/copy.cpp
       src/pes/bounded_copy/pes_adapter.cpp
       src/pes/carrier_cross_behind/pes_adapter.cpp
       src/pes/carrier_safe_pass/feet.cpp
       src/pes/carrier_safe_pass/space.cpp
       src/pes/first_to_place/pes_adapter.cpp
       src/pes/goal_side_marker/pes_adapter.cpp
       src/pes/in_front_by_the_ball/pes_adapter.cpp
       src/pes/keeper_ball_frame/pes_adapter.cpp
       src/pes/man_score/pes_adapter.cpp
       src/pes/marking_memory/pes_adapter.cpp
       src/pes/near_the_ball_gate/pes_adapter.cpp
       src/pes/press_choice/pes_adapter.cpp
       src/pes/receiver_freedom/pes_adapter.cpp
       src/pes/side_step_point/pes_adapter.cpp
       src/pes/ball_at_action_end/pes_adapter.cpp
       src/pes/blank_record/pes_adapter.cpp
       src/pes/first_touch_turn/pes_adapter.cpp
       src/pes/box_run/box_run.cpp
       src/pes/box_run/pes_adapter.cpp
       src/pes/move_path/move_clear.cpp
       src/pes/move_path/move_path.cpp
       src/pes/move_path/pes_adapter.cpp
       src/pes/own_man/own_man.cpp
       src/pes/own_man/pes_adapter.cpp
       src/pes/point_run/point_run.cpp
       src/pes/point_run/pes_adapter.cpp
       src/pes/ran_into/pes_adapter.cpp
       src/pes/ran_into/ran_into.cpp
       src/pes/referee_pick/pes_adapter.cpp
       src/pes/heading_now/pes_adapter.cpp
       src/pes/last_shot/pes_adapter.cpp
       src/pes/go_off/pes_adapter.cpp
       src/pes/restart_place/pes_adapter.cpp
       src/pes/among_first/pes_adapter.cpp
       src/pes/stable_sort/pass_adapter.cpp
       src/pes/stable_sort/pes_adapter.cpp
       src/pes/motion_note/pes_adapter.cpp
       src/pes/ai_object/pes_adapter.cpp
       src/pes/shootout_man/pes_adapter.cpp
       src/pes/motion_ticks/pes_adapter.cpp
       src/pes/stop_first/another_runs_that_depth.cpp
       src/pes/stop_first/at_the_goal_area_line.cpp
       src/pes/stop_first/free_near_the_ball.cpp
       src/pes/stop_first/long_pass_not_run_onto.cpp
       src/pes/stop_first/open_before_goal.cpp
       src/pes/stop_first/pass_goes_to_him.cpp
       src/pes/stop_first/pass_stops_short.cpp
       src/pes/stop_first/pass_went_short.cpp
       src/pes/stop_first/pes_adapter.cpp
       src/pes/stop_second/free.cpp
       src/pes/stop_second/behind.cpp
       src/pes/stop_second/beside.cpp
       src/pes/stop_second/cross.cpp
       src/pes/stop_second/cut_out.cpp
       src/pes/stop_second/pes_adapter.cpp
       src/pes/stop_second/turned_bearing.cpp
       src/pes/stop_second/turns_back.cpp
       src/pes/stop_second/ways.cpp
       src/pes/ball_point/pes_adapter.cpp
       src/pes/ball_point/point.cpp
       src/pes/line_point/pes_adapter.cpp
       src/pes/line_point/point.cpp
       src/pes/box_man/choose.cpp
       src/pes/box_man/pes_adapter.cpp
       src/pes/number_set/pes_adapter.cpp
       src/pes/touch_choice/choose.cpp
       src/pes/touch_choice/pes_adapter.cpp
       src/pes/two_deepest/pes_adapter.cpp
       src/pes/two_deepest/two.cpp
       src/pes/object_tick/pes_adapter.cpp
       src/pes/object_tick/tick.cpp
       src/pes/ball_man/ball_man.cpp
       src/pes/ball_man/pes_adapter.cpp
       src/pes/strike_frame/find.cpp
       src/pes/strike_frame/pes_adapter.cpp
       src/pes/take_spot/pes_adapter.cpp
       src/pes/ring_man/nearest.cpp
       src/pes/ring_man/pes_adapter.cpp
       src/pes/head_reach/pes_adapter.cpp
       src/pes/key_frames/pes_adapter.cpp
       src/pes/motion_mark/pes_adapter.cpp
       src/pes/centering_who/who.cpp
       src/pes/centering_who/pes_adapter.cpp
       src/pes/place_free/free.cpp
       src/pes/place_free/pes_adapter.cpp
       src/pes/place_zone/zone.cpp
       src/pes/place_zone/pes_adapter.cpp
       src/pes/run_beside/run.cpp
       src/pes/run_beside/pes_adapter.cpp
       src/pes/run_for_place/run.cpp
       src/pes/run_for_place/pes_adapter.cpp
       src/pes/gap_pass/gap.cpp
       src/pes/gap_pass/pes_adapter.cpp
       src/pes/back_to_goal/support.cpp
       src/pes/back_to_goal/pes_adapter.cpp
       src/pes/forward_at_spot/forward.cpp
       src/pes/forward_at_spot/pes_adapter.cpp
       src/pes/ball_side_wide/pes_adapter.cpp
       src/pes/line_marks/marks.cpp
       src/pes/line_marks/pes_adapter.cpp
       src/pes/just_happened/pes_adapter.cpp
       src/pes/open_ahead/open.cpp
       src/pes/open_ahead/pes_adapter.cpp
       src/pes/nearest_outlet/outlet.cpp
       src/pes/nearest_outlet/pes_adapter.cpp
       src/pes/goal_corner/pes_adapter.cpp
       src/pes/man_order/pes_adapter.cpp
       src/pes/play_goes_on/pes_adapter.cpp
       src/pes/room_on_line/room.cpp
       src/pes/room_on_line/pes_adapter.cpp
       src/pes/send_command/pes_adapter.cpp
       src/pes/grid_line/pes_adapter.cpp
       src/pes/set_play_count/pes_adapter.cpp
       src/pes/line_out/pes_adapter.cpp
       src/pes/clip_length/pes_adapter.cpp
       src/pes/action_checks/pes_adapter.cpp
       src/pes/actor_short/pes_adapter.cpp
       src/pes/support_place/support_place.cpp
       src/pes/support_place/pes_adapter.cpp
       src/pes/offer_spot/pes_adapter.cpp
       src/pes/motion_step/pes_adapter.cpp
       src/pes/restart_stand_supportplace/pes_adapter.cpp
       src/pes/merge_sort_centerwho/pes_adapter.cpp
       src/pes/path_step_centerwho/pes_adapter.cpp
       src/pes/run_target_runenda/pes_adapter.cpp
       src/pes/man_record_runendb/record.cpp
       src/pes/man_record_runendb/pes_adapter.cpp
       src/pes/run_point_supportplace/pes_adapter.cpp)
  list(APPEND _pes_by_hand src/pes/keeper_dive/pes_adapter.cpp
       src/pes/keeper_asks/pes_adapter.cpp
       src/pes/thought_of_kind/pes_adapter.cpp
       src/pes/play_ticks/pes_adapter.cpp
       src/pes/path_length/pes_adapter.cpp
       src/pes/held_by_motion/pes_adapter.cpp
       src/pes/man_velocity/pes_adapter.cpp
       src/pes/zone_ahead_of_man/pes_adapter.cpp
       src/pes/may_go_there/pes_adapter.cpp
       src/pes/open_lanes/pes_adapter.cpp
       src/pes/way_to_target/pes_adapter.cpp
       src/pes/run_into_the_middle/pes_adapter.cpp
       src/pes/free_to_break/pes_adapter.cpp
       src/pes/weigh_the_runner/pes_adapter.cpp
       src/pes/ticks_to_run/pes_adapter.cpp
       src/pes/run_is_over/pes_adapter.cpp
       src/pes/run_across_is_open/pes_adapter.cpp
       src/pes/match_picture/pes_adapter.cpp
       src/pes/spot_at_man/pes_adapter.cpp
       src/pes/empty_ten/pes_adapter.cpp
       src/pes/watch_of_man/pes_adapter.cpp
       src/pes/ball_across_goal/pes_adapter.cpp
       src/pes/set_man_down/pes_adapter.cpp
       src/pes/mate_by_kind/pes_adapter.cpp
       src/pes/ask_the_line/pes_adapter.cpp
       src/pes/spot_records/pes_adapter.cpp
       src/pes/flag_of_entry/pes_adapter.cpp
       src/pes/part_of_index/pes_adapter.cpp
       src/pes/keeper_shot/pes_adapter.cpp
       src/pes/keeper_clear_way/pes_adapter.cpp
       src/pes/keeper_clear_way/clear_adapter.cpp
       src/pes/keeper_give/pes_adapter.cpp
       src/pes/hold_back/pes_adapter.cpp
       src/pes/held_heading/pes_adapter.cpp
       src/pes/level_curve/pes_adapter.cpp
       src/pes/man_events/pes_adapter.cpp
       src/pes/line_spot/pes_adapter.cpp
       src/pes/holder_ahead/pes_adapter.cpp
       src/pes/in_box/pes_adapter.cpp
       src/pes/side_line/pes_adapter.cpp
       src/pes/holder_race/pes_adapter.cpp
       src/pes/take_refused/pes_adapter.cpp
       src/pes/zone_past_line/pes_adapter.cpp
       src/pes/level_with_mate/pes_adapter.cpp
       src/pes/instruction_allows/pes_adapter.cpp
       src/pes/near_restart/pes_adapter.cpp
       src/pes/run_settings/pes_adapter.cpp
       src/pes/way_watched/pes_adapter.cpp
       src/pes/restart_action/pes_adapter.cpp
       src/pes/man_ahead/pes_adapter.cpp
       src/pes/phase_verdict/pes_adapter.cpp
       src/pes/side_in_cone/pes_adapter.cpp
       src/pes/level_with_aim/pes_adapter.cpp
       src/pes/mark_copy/pes_adapter.cpp
       src/pes/opponent_pace/pes_adapter.cpp
       src/pes/pick_place/pes_adapter.cpp
       src/pes/challenger/pes_adapter.cpp
       src/pes/touch_worth/pes_adapter.cpp
       src/pes/ball_goalward/pes_adapter.cpp
       src/pes/ball_nearest/pes_adapter.cpp
       src/pes/brain_restart/pes_adapter.cpp
       src/pes/order_makers/pes_adapter.cpp
       src/pes/path_step/pes_adapter.cpp
       src/pes/small_ones/pes_adapter.cpp
       src/pes/keeper_mate/pes_adapter.cpp
       src/pes/keeper_penalty/pes_adapter.cpp
       src/pes/keeper_penalty/let_go_adapter.cpp
       src/pes/pass_checks/pes_adapter.cpp
       src/pes/line_circle/pes_adapter.cpp
       src/pes/motion_touch/pes_adapter.cpp
       src/pes/thoughts_due/pes_adapter.cpp
       src/pes/men_near/pes_adapter.cpp
       src/pes/good_in_the_air/pes_adapter.cpp
       src/pes/spot_to_run_to/pes_adapter.cpp
       src/pes/get_rid_of_it/pes_adapter.cpp
       src/pes/throw_in_mate/pes_adapter.cpp
       src/pes/cross_run_how/pes_adapter.cpp
       src/pes/in_the_carriers_mind/pes_adapter.cpp
       src/pes/cut_it_out/pes_adapter.cpp
       src/pes/ball_to_deal_with/pes_adapter.cpp
       src/pes/advantage_on/pes_adapter.cpp
       src/pes/may_leave_his_man/pes_adapter.cpp
       src/pes/restart_deep_in_our_end/pes_adapter.cpp
       src/pes/sorted_merge/pes_adapter.cpp
       src/pes/who_takes_it/pes_adapter.cpp
       src/pes/pass_start/pes_adapter.cpp
       src/pes/ball_against_the_lines/pes_adapter.cpp
       src/pes/kit_gets_dirty/pes_adapter.cpp
       src/pes/orders_by_button/pes_adapter.cpp
       src/pes/ways_round/pes_adapter.cpp
       src/pes/blank_save_record/pes_adapter.cpp
       src/pes/number_by_kind/pes_adapter.cpp
       src/pes/dribble_ways/pes_adapter.cpp
       src/pes/carrier_rounds/pes_adapter.cpp
       src/pes/free_near_ball/pes_adapter.cpp
       src/pes/open_entry/pes_adapter.cpp
       src/pes/limb_point/pes_adapter.cpp
       src/pes/director_tick/pes_adapter.cpp
       src/pes/approach_grade/pes_adapter.cpp
       src/pes/tracked_point/pes_adapter.cpp
       src/pes/spread_place/pes_adapter.cpp
       src/pes/small_list/pes_adapter.cpp
       src/pes/man_view/pes_adapter.cpp
       src/pes/record_flags/pes_adapter.cpp
       src/pes/long_mate/pes_adapter.cpp
       src/pes/run_ways/pes_adapter.cpp
       src/pes/own_box/pes_adapter.cpp
       src/pes/lines_cross/pes_adapter.cpp
       src/pes/take_part/pes_adapter.cpp
       src/pes/answer_command/pes_adapter.cpp
       src/pes/box_claim/pes_adapter.cpp
       src/pes/man_danger/pes_adapter.cpp
       src/pes/run_side/pes_adapter.cpp
       src/pes/called_place/pes_adapter.cpp
       src/pes/word_over/pes_adapter.cpp
       src/pes/place_swap/pes_adapter.cpp
       src/pes/restart_motion/pes_adapter.cpp
       src/pes/run_for_carrier/pes_adapter.cpp
       src/pes/two_places/pes_adapter.cpp
       src/pes/may_be_picked/pes_adapter.cpp
       src/pes/near_the_goal/pes_adapter.cpp
       src/pes/injury_change/pes_adapter.cpp
       src/pes/alertness/pes_adapter.cpp
       src/pes/reaction/pes_adapter.cpp
       src/pes/in_time/pes_adapter.cpp
       src/pes/straight_to/pes_adapter.cpp
       src/pes/rotate_list/pes_adapter.cpp
       src/pes/match_part/pes_adapter.cpp
       src/pes/save_plan/plan.cpp
       src/pes/save_plan/pes_adapter.cpp
       src/pes/cross_receiver/receiver.cpp
       src/pes/cross_receiver/pes_adapter.cpp
       src/pes/own_lane/lane.cpp
       src/pes/own_lane/pes_adapter.cpp
       src/pes/line_count/lines.cpp
       src/pes/line_count/pes_adapter.cpp
       src/pes/furthest_line/line.cpp
       src/pes/furthest_line/pes_adapter.cpp
       src/pes/square_ball/square.cpp
       src/pes/square_ball/pes_adapter.cpp
       src/pes/open_spot/spot.cpp
       src/pes/open_spot/pes_adapter.cpp
       src/pes/on_their_line/run.cpp
       src/pes/on_their_line/pes_adapter.cpp
       src/pes/dangerous_middle/middle.cpp
       src/pes/dangerous_middle/pes_adapter.cpp
       src/pes/turn_to_place/turn.cpp
       src/pes/turn_to_place/pes_adapter.cpp
       src/pes/men_around_ball/around.cpp
       src/pes/men_around_ball/pes_adapter.cpp
       src/pes/pass_openness/openness.cpp
       src/pes/pass_openness/pes_adapter.cpp
       src/pes/tackle_moment/moment.cpp
       src/pes/tackle_moment/pes_adapter.cpp
       src/pes/line_limits/limits.cpp
       src/pes/line_limits/pes_adapter.cpp
       src/pes/cover_point/point.cpp
       src/pes/cover_point/pes_adapter.cpp
       src/pes/spot_in_zone/spot.cpp
       src/pes/spot_in_zone/pes_adapter.cpp
       src/pes/forward_weight/weight.cpp
       src/pes/forward_weight/pes_adapter.cpp
       src/pes/always_no/pes_adapter.cpp
       src/pes/angle_entry/entry.cpp
       src/pes/angle_entry/pes_adapter.cpp
       src/pes/motion_follow/follow.cpp
       src/pes/motion_follow/pes_adapter.cpp
       src/pes/motion_share/share.cpp
       src/pes/motion_share/pes_adapter.cpp
       src/pes/next_motion/pes_adapter.cpp
       src/pes/man_before_ball/pes_adapter.cpp
       src/pes/between_the_edges/edges.cpp
       src/pes/between_the_edges/pes_adapter.cpp
       src/pes/sort_pass/pes_adapter.cpp
       src/pes/motion_timing/pes_adapter.cpp
       src/pes/motion_setup/pes_adapter.cpp
       src/pes/motion_flag/pes_adapter.cpp
       src/pes/save_long/pes_adapter.cpp
       src/pes/kind_gate/pes_adapter.cpp
       src/pes/man_and_place/pes_adapter.cpp
       src/pes/wide_ball/pes_adapter.cpp
       src/pes/tangent_points/pes_adapter.cpp
       src/pes/ball_reaches_place/pes_adapter.cpp
       src/pes/across_from_ball/pes_adapter.cpp
       src/pes/curve_points/pes_adapter.cpp
       src/pes/slide_loose_ball/pes_adapter.cpp
       src/pes/com_tactics/pes_adapter.cpp
       src/pes/turn_too_far/pes_adapter.cpp
       src/pes/wide_way/pes_adapter.cpp
       src/pes/forced_change/pes_adapter.cpp
       src/pes/fill_record/pes_adapter.cpp
       src/pes/man_thinks/pes_adapter.cpp
       src/pes/keeper_takes_it/pes_adapter.cpp
       src/pes/position_by_side/pes_adapter.cpp
       src/pes/dead_ball_man/pes_adapter.cpp
       src/pes/path_of_points/pes_adapter.cpp
       src/pes/mind_rest/pes_adapter.cpp
       src/pes/motion_frames/pes_adapter.cpp
       src/pes/goes_back/pes_adapter.cpp
       src/pes/slow_ball/pes_adapter.cpp
       src/pes/box_ahead/pes_adapter.cpp
       src/pes/place_taker/pes_adapter.cpp
       src/pes/keep_inside/pes_adapter.cpp
       src/pes/restart_facing/pes_adapter.cpp
       src/pes/three_picks/pes_adapter.cpp
       src/pes/save_reach/reach.cpp
       src/pes/save_reach/pes_adapter.cpp
       src/pes/front_target/pes_adapter.cpp
       src/pes/mate_runs/pes_adapter.cpp
       src/pes/run_across/pes_adapter.cpp
       src/pes/far_side/pes_adapter.cpp
       src/pes/carrier_away/pes_adapter.cpp
       src/pes/press_pick/pes_adapter.cpp
       src/pes/offered_places/pes_adapter.cpp
       src/pes/lanes/pes_adapter.cpp
       src/pes/small_records_savereach/pes_adapter.cpp
       src/pes/man_view_savereach/pes_adapter.cpp
       src/pes/cross_mate_longmate/pes_adapter.cpp
       src/pes/man_record_savelong/pes_adapter.cpp
       src/pes/run_side_saveplan/side.cpp
       src/pes/run_side_saveplan/pes_adapter.cpp
       src/pes/small_records_longmate/pes_adapter.cpp)
  set_source_files_properties(${_pes_by_hand} ${_pes_by_hand_unproven} PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
  add_executable(pes_match apps/pes_match.cpp apps/pes_match_answers.cpp apps/pes_match_builds.cpp apps/pes_match_camera.cpp apps/pes_match_crt.cpp apps/pes_match_dispatch.cpp apps/pes_match_files.cpp apps/pes_match_flow.cpp apps/pes_match_frame.cpp apps/pes_match_heap.cpp apps/pes_match_hud.cpp apps/pes_match_men.cpp apps/pes_match_overrides.cpp apps/pes_match_pads.cpp apps/pes_match_people.cpp apps/pes_match_process.cpp apps/pes_match_real.cpp apps/pes_match_state.cpp apps/pes_match_streams.cpp apps/pes_match_coach.cpp apps/pes_match_debug.cpp apps/pes_match_drawing.cpp apps/pes_match_jobs.cpp apps/pes_match_objects.cpp apps/pes_match_nets.cpp apps/pes_match_light.cpp apps/pes_match_popups.cpp apps/pes_match_sound.cpp apps/pes_match_abilities.cpp apps/pes_match_team_file.cpp apps/pes_match_teams.cpp apps/pes_match_record.cpp src/pes/saves/match_file.cpp src/pes/editsave.cpp src/pes/saves/save.cpp src/pes/saves/team_file.cpp src/pes/saves/format.cpp src/pes/saves/edit_folder.cpp src/pes/saves/system_file.cpp src/pes/vfs.cpp src/pes/vfs_sider.cpp src/pes/cpk.cpp src/pes/lighting.cpp src/pes/atsh.cpp src/pes/sun_sky.cpp src/pes/fox2.cpp src/pes/fpk.cpp src/pes/strcode.cpp src/pes/exe.cpp src/pes/mtar.cpp src/pes/sound_bank.cpp src/pes/hca.cpp src/pes/sound_mix.cpp src/pes/stadium_pack.cpp src/pes/match_report.cpp
                 apps/pes_match_boot.cpp apps/pes_match_boot_folders.cpp apps/pes_match_boot_nets.cpp apps/pes_match_no_graphics.cpp src/pes/fmdl.cpp src/pes/officials/draw.cpp
                 ${GF_OS_MATCH} ${_pes_by_hand})
  if(TARGET pes_layer)
    set_target_properties(pes_match PROPERTIES EXCLUDE_FROM_ALL ON)
    add_dependencies(pes_match pes_layer)
  endif()
  target_include_directories(pes_match PRIVATE src src/pes/translated ${CMAKE_BINARY_DIR}/commit)
  add_dependencies(pes_match build_commit)
  target_link_libraries(pes_match PRIVATE ${_pes_frame_layer})
  if(WIN32)
    set(_address y)  # how the compiler writes an address's type into a name
    # Its own place far from PES's image at 0x140000000, and Windows' choices for the rest low; the stack as deep as Linux gives it.
    set(_place LINKER:--image-base=0x10000000000 LINKER:--disable-dynamicbase LINKER:--disable-high-entropy-va LINKER:--stack=0x4000000
        LINKER:--allow-multiple-definition)  # what is weak in the layer is not in a Windows object: ours come first
    target_sources(pes_match PRIVATE apps/pes_match_windows.rc)
  else()
    set(_address m)
    set(_place -static-pie)
  endif()
  target_link_options(pes_match PRIVATE ${_place} ${_pes_layer_link} LINKER:--wrap=_Z19pes_dispatch_lookup${_address} LINKER:--wrap=_Z20pes_dispatch_missing${_address} LINKER:--wrap=_Z21pes_native_heap_allocR8PesState
                      LINKER:--wrap=_Z20pes_native_heap_freeR8PesState LINKER:--wrap=_Z16pes_fn_14195D010R8PesState LINKER:--wrap=_Z16pes_fn_14167E480R8PesState LINKER:--wrap=_Z16pes_fn_14167E6B0R8PesState
                      LINKER:--wrap=_Z16pes_fn_141EAE180R8PesState LINKER:--wrap=_Z16pes_fn_141EAE080R8PesState LINKER:--wrap=_Z16pes_fn_14195D080R8PesState LINKER:--wrap=_Z16pes_fn_141E9D2F0R8PesState LINKER:--wrap=_Z16pes_fn_1419C9320R8PesState
                      LINKER:--wrap=_Z16pes_fn_141EAD690R8PesState LINKER:--wrap=_Z16pes_fn_141EAD610R8PesState
                      LINKER:--wrap=_Z16pes_fn_1404F6C30R8PesState LINKER:--wrap=_Z16pes_fn_141FC1590R8PesState LINKER:--wrap=_Z16pes_fn_14150EE70R8PesState LINKER:--wrap=_Z16pes_fn_140A40CA0R8PesState LINKER:--wrap=_Z16pes_fn_1408C48C0R8PesState LINKER:--wrap=_Z16pes_fn_141B3BD20R8PesState LINKER:--wrap=_Z16pes_fn_140445E90R8PesState LINKER:--wrap=_Z16pes_fn_1408CB0B0R8PesState LINKER:--wrap=_Z16pes_fn_140A424E0R8PesState LINKER:--wrap=_Z16pes_fn_14092AF10R8PesState
                      LINKER:--wrap=_Z16pes_fn_140E5A870R8PesState LINKER:--wrap=_Z16pes_fn_140E8FAF0R8PesState LINKER:--wrap=_Z16pes_fn_140E508C0R8PesState LINKER:--wrap=_Z16pes_fn_140E534E0R8PesState LINKER:--wrap=_Z16pes_fn_140E8E920R8PesState
                      LINKER:--wrap=_Z16pes_fn_1414A8790R8PesState LINKER:--wrap=_Z16pes_fn_14038E6F0R8PesState
                      LINKER:--wrap=_Z24pes_service_fs_op_createR8PesState LINKER:--wrap=_Z25pes_service_fs_op_destroyR8PesState
                      LINKER:--wrap=_Z27pes_service_anime_singletonR8PesState
                      LINKER:--wrap=_Z16pes_fn_14001DC20R8PesState)
  set_target_properties(pes_match PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)
  # A layer that does not know of a hook may have inlined the function, and the hook would do nothing without a word.
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  add_custom_target(pes_hooks_check COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tools/dev/translate/check_hooks.py ${_pes_frame_layer} VERBATIM)
  if(TARGET pes_layer)
    add_dependencies(pes_hooks_check pes_layer)
  endif()
  add_dependencies(pes_match pes_hooks_check)
endif()
# Two development builds of it.
# pes_match_emulate: what the layer lacks runs in a CPU emulator, and PES_FOUND names the file its addresses go to. Needs unicorn (pip install
# unicorn==2.1.1 for GF_DIFF_PYTHON, or the system's package); without it there is no such target.
# pes_match_check: every function written by hand runs beside PES's on the same state, and what they leave is compared.
if(_pes_frame_layer)
  get_target_property(_sources pes_match SOURCES)
  get_target_property(_link_options pes_match LINK_OPTIONS)
  file(GLOB _made_up CONFIGURE_DEPENDS tests/made_up/*.cpp)  # cases for what no match reaches (made_up.hpp)
  add_executable(pes_match_check EXCLUDE_FROM_ALL ${_sources} ${_pes_by_hand_unproven} ${_made_up} src/pes/pes_check.cpp)
  target_compile_definitions(pes_match_check PRIVATE PES_CHECK)
  target_link_options(pes_match_check PRIVATE ${_link_options})
  set(GF_PES_COUNT_LINES "" CACHE STRING "folders of src/pes whose lines pes_match_check counts for gcov, to see that every one of them has run")
  foreach(_folder ${GF_PES_COUNT_LINES})
    file(GLOB _counted src/pes/${_folder}/*.cpp)
    set_property(SOURCE ${_counted} APPEND PROPERTY COMPILE_OPTIONS --coverage -O1)
    target_link_options(pes_match_check PRIVATE --coverage)
  endforeach()
  if(GF_PES_COUNT_LINES)
    set_property(SOURCE src/pes/pes_check.cpp APPEND PROPERTY COMPILE_DEFINITIONS PES_COUNTS_LINES)
  endif()
  if(WIN32)  # the emulator's own package for Windows, whichever system builds
    FetchContent_Declare(unicorn DOWNLOAD_NAME unicorn.zip URL_HASH SHA256=3ed28682a80af74165e7536dc1407fb4cd21250ccea41c1930f66a91b5b0683c
      URL https://files.pythonhosted.org/packages/27/fa/5c8fc1725ca1c98eaefaf8f9ac27e1e5b4e919bf0862f26f3b8a14b6886e/unicorn-2.1.0-py2.py3-none-win_amd64.whl)
    FetchContent_MakeAvailable(unicorn)
    set(UNICORN_INCLUDE_DIR ${unicorn_SOURCE_DIR}/unicorn/include)
    set(UNICORN_LIBRARY ${unicorn_SOURCE_DIR}/unicorn/lib/unicorn.dll)
  elseif(DEFINED ENV{GF_DIFF_PYTHON})
    execute_process(COMMAND $ENV{GF_DIFF_PYTHON} -c "import os, unicorn; print(os.path.dirname(unicorn.__file__))"
                    OUTPUT_VARIABLE _unicorn OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND $ENV{GF_DIFF_PYTHON} -c "from importlib.metadata import version; print(version('unicorn'))"
                    OUTPUT_VARIABLE _unicorn_version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_unicorn_version VERSION_GREATER 2.1.1)  # 2.1.2 to 2.1.4: PES's own start falls or does not end
      message(FATAL_ERROR "unicorn ${_unicorn_version}: PES's own start fails with it. Run: $ENV{GF_DIFF_PYTHON} -m pip install unicorn==2.1.1")
    endif()
  endif()
  find_path(UNICORN_INCLUDE_DIR unicorn/unicorn.h HINTS ${_unicorn}/include)
  find_library(UNICORN_LIBRARY NAMES libunicorn.a unicorn HINTS ${_unicorn}/lib)
  if(UNICORN_INCLUDE_DIR AND UNICORN_LIBRARY)
    add_executable(pes_match_emulate EXCLUDE_FROM_ALL ${_sources} apps/pes_match_emulate.cpp)
    target_compile_definitions(pes_match_emulate PRIVATE PES_EMULATE)
    target_include_directories(pes_match_emulate PRIVATE ${UNICORN_INCLUDE_DIR})
    target_link_options(pes_match_emulate PRIVATE ${_link_options})
    target_link_libraries(pes_match_emulate PRIVATE ${UNICORN_LIBRARY})
    if(WIN32)  # its .dll goes beside the program
      add_custom_command(TARGET pes_match_emulate POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different ${UNICORN_LIBRARY} $<TARGET_FILE_DIR:pes_match_emulate>)
    endif()
    set(_pes_match_emulate pes_match_emulate)
  endif()
  # pes_match_reads: which words of the state a match reads (apps/pes_match_reads.hpp).
  add_executable(pes_match_reads EXCLUDE_FROM_ALL ${_sources} apps/pes_match_reads.cpp)
  target_compile_definitions(pes_match_reads PRIVATE PES_READS)
  target_link_options(pes_match_reads PRIVATE ${_link_options})
  # The same check on random balls, without a match: pes_ball_flight_check "$PES_EXE".
  add_executable(pes_ball_flight_check EXCLUDE_FROM_ALL tests/pes_ball_flight_check.cpp ${_pes_by_hand} src/pes/pes_check.cpp)
  target_compile_definitions(pes_ball_flight_check PRIVATE PES_CHECK)
  target_link_libraries(pes_ball_flight_check PRIVATE pesfmt)
  foreach(_program pes_match_check ${_pes_match_emulate} pes_match_reads pes_ball_flight_check)
    target_include_directories(${_program} PRIVATE src src/pes/translated ${CMAKE_BINARY_DIR}/commit)
    add_dependencies(${_program} build_commit)
    if(_program STREQUAL "pes_match_emulate")  # it runs the match, so the match's library
      set(_layer "${_pes_frame_layer}")
      set(_layer_target pes_layer)
    else()
      set(_layer "${_pes_check_layer}")
      set(_layer_target pes_layer_check)
    endif()
    if(TARGET ${_layer_target})
      add_dependencies(${_program} ${_layer_target})
    endif()
    target_link_libraries(${_program} PRIVATE ${_layer})
    set_target_properties(${_program} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)
  endforeach()
endif()

if(WIN32)  # the layer is clang's and the rest GCC's: what both make of an inline variable is one thing under two marks there
  add_link_options(LINKER:--allow-multiple-definition)
endif()
enable_testing()
add_subdirectory(tests)
