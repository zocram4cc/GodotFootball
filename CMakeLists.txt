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
  src/pes/strcode.cpp src/pes/cpk.cpp src/pes/fpk.cpp src/pes/vfs.cpp src/pes/vfs_sider.cpp src/pes/usm.cpp src/pes/ask.cpp src/pes/skl.cpp
  src/pes/ftex.cpp src/pes/fmdl.cpp src/pes/pack_rules.cpp src/pes/mtar.cpp src/pes/gani.cpp src/pes/clips.cpp
  src/pes/fdc.cpp
  src/pes/dds.cpp src/pes/uniform_old.cpp
  src/pes/anim_names.cpp src/pes/uniform.cpp src/pes/uniform_parts.cpp src/pes/uniform_shader.cpp src/pes/editsave.cpp src/pes/edit_face.cpp src/pes/exe.cpp src/pes/handseq.cpp src/pes/locators.cpp src/pes/marking.cpp src/pes/fox2.cpp src/pes/staff.cpp src/pes/banner.cpp src/pes/stadium.cpp src/pes/stadium_light.cpp src/pes/lighting.cpp src/pes/rpd.cpp src/pes/atsh.cpp src/pes/sun_sky.cpp src/pes/sky_tables.cpp src/pes/effects.cpp src/pes/afp.cpp src/pes/afp_movie.cpp src/pes/afp_player.cpp src/pes/afp_font.cpp src/pes/audience.cpp src/pes/sound_bank.cpp src/pes/hca.cpp src/pes/sound_mix.cpp src/pes/sound_places.cpp src/pes/match_lists.cpp src/pes/match_report.cpp src/pes/officials/draw.cpp)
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
      src/pes/second_line_search/across.cpp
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
      src/pes/second_line_search/set_up.cpp
      src/pes/second_line_search/wide.cpp
      src/pes/second_line_search/pes_adapter.cpp
      src/pes/goal_get/pes_adapter.cpp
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
  list(APPEND _pes_by_hand src/pes/packed_makers/pes_adapter.cpp src/pes/packed_makers/not_in_the_exe.cpp src/pes/dice/pes_adapter.cpp src/pes/trap_error/error.cpp src/pes/trap_error/pes_adapter.cpp
       src/pes/trap_target/target.cpp src/pes/trap_target/pes_adapter.cpp
       src/pes/ball_owner/owner.cpp src/pes/ball_owner/pes_adapter.cpp
       src/pes/trap_permission/permission.cpp src/pes/trap_permission/pes_adapter.cpp)
  set_source_files_properties(${_pes_by_hand} ${_pes_by_hand_unproven} PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
  add_executable(pes_match apps/pes_match.cpp apps/pes_match_answers.cpp apps/pes_match_builds.cpp apps/pes_match_camera.cpp apps/pes_match_crt.cpp apps/pes_match_dispatch.cpp apps/pes_match_files.cpp apps/pes_match_flow.cpp apps/pes_match_frame.cpp apps/pes_match_heap.cpp apps/pes_match_hud.cpp apps/pes_match_men.cpp apps/pes_match_overrides.cpp apps/pes_match_pads.cpp apps/pes_match_people.cpp apps/pes_match_process.cpp apps/pes_match_state.cpp apps/pes_match_streams.cpp apps/pes_match_coach.cpp apps/pes_match_debug.cpp apps/pes_match_drawing.cpp apps/pes_match_jobs.cpp apps/pes_match_objects.cpp apps/pes_match_nets.cpp apps/pes_match_light.cpp apps/pes_match_popups.cpp apps/pes_match_sound.cpp apps/pes_match_abilities.cpp apps/pes_match_team_file.cpp apps/pes_match_teams.cpp apps/pes_match_record.cpp src/pes/saves/match_file.cpp src/pes/editsave.cpp src/pes/saves/save.cpp src/pes/saves/team_file.cpp src/pes/saves/format.cpp src/pes/saves/edit_folder.cpp src/pes/saves/system_file.cpp src/pes/vfs.cpp src/pes/vfs_sider.cpp src/pes/cpk.cpp src/pes/lighting.cpp src/pes/atsh.cpp src/pes/sun_sky.cpp src/pes/fox2.cpp src/pes/fpk.cpp src/pes/strcode.cpp src/pes/exe.cpp src/pes/mtar.cpp src/pes/sound_bank.cpp src/pes/hca.cpp src/pes/sound_mix.cpp src/pes/match_report.cpp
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
  add_executable(pes_match_check EXCLUDE_FROM_ALL ${_sources} ${_pes_by_hand_unproven} src/pes/pes_check.cpp)
  target_compile_definitions(pes_match_check PRIVATE PES_CHECK)
  target_link_options(pes_match_check PRIVATE ${_link_options})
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
