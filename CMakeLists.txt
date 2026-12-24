cmake_minimum_required(VERSION 3.24)
project(GodotFootball LANGUAGES C CXX)

# Every worktree rebuilds the same ~4,800 translated TUs; ccache (with base_dir set to the worktrees' parent and
# hash_dir=false in the user's ccache.conf) shares their objects across worktrees and merges. An explicit launcher wins.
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

find_package(ZLIB REQUIRED)

add_library(pesfmt STATIC
  src/pes/strcode.cpp src/pes/cpk.cpp src/pes/fpk.cpp src/pes/vfs.cpp src/pes/usm.cpp src/pes/ask.cpp src/pes/skl.cpp
  src/pes/ftex.cpp src/pes/fmdl.cpp src/pes/pack_rules.cpp src/pes/mtar.cpp src/pes/gani.cpp src/pes/clips.cpp
  src/pes/formation.cpp src/pes/fdc.cpp src/pes/fixdemo_table.cpp src/pes/fixdemo_select.cpp src/pes/fixdemo_camera_rig.cpp src/pes/cutscene_timeline.cpp
  src/pes/anim_names.cpp src/pes/uniform.cpp src/pes/editsave.cpp src/pes/playerdb.cpp src/pes/condition.cpp src/pes/exe.cpp src/pes/handseq.cpp src/pes/marking.cpp src/pes/locomotion.cpp src/pes/animetable.cpp src/pes/mbinfo.cpp src/pes/camera.cpp src/pes/fox2.cpp src/pes/stadium.cpp src/pes/lighting.cpp src/pes/movestep.cpp src/pes/movestep_common.cpp src/pes/movestep_bundle.cpp src/pes/movestep_run.cpp src/pes/movestep_group_a.cpp src/pes/movestep_step.cpp src/pes/movestep_turn.cpp src/pes/movestep_turn_entry.cpp src/pes/movestep_issue.cpp src/pes/effects.cpp src/pes/derivation.cpp src/pes/physique.cpp src/pes/afp.cpp src/pes/audience.cpp src/pes/sound_bank.cpp src/pes/sound_rules.cpp)
target_include_directories(pesfmt PUBLIC src)
# fdc.cpp takes the cut offset's sine from the translated 0x140A92C80 (the static library pulls in only that object).
target_link_libraries(pesfmt PUBLIC ZLIB::ZLIB pestranslated)

# The dispatcher port's cross-group seams and the shared helpers the full dispatcher links. The
# per-group test targets deliberately keep their probe stubs, so this library is not folded into
# pesfmt; the dispatcher test and the sim adapter link it.
add_library(pesmovestepcore STATIC src/pes/movestep_dispatch.cpp src/pes/movestep_dispatch_seams.cpp
             src/pes/movestep_style.cpp src/pes/movestep_ramps.cpp)
target_link_libraries(pesmovestepcore PUBLIC pesfmt)
add_library(pesrig STATIC src/rig/rig.cpp src/rig/clip_pose.cpp src/rig/joint_pose.cpp)
target_link_libraries(pesrig PUBLIC pesfmt)

# The committed translated layer (src/pes/translated; regenerated and drift-checked by
# tools/dev/translate/gen_translated.py). Built unconditionally and linked into gfsim.
# pes_dispatch_gen.cpp is the one TU naming every function (the indirect-call table): adding a function recompiles
# the new TU and that one, nothing else.
file(GLOB_RECURSE PES_TRANSLATED_SRCS CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/src/pes/translated/*/pes_fn_*.cpp")
# pes_native.cpp: the GF-native services the dispatch table routes to (the heap behind PES's allocator tables).
add_library(pestranslated STATIC ${PES_TRANSLATED_SRCS} ${CMAKE_SOURCE_DIR}/src/pes/translated/pes_dispatch_gen.cpp
            ${CMAKE_SOURCE_DIR}/src/pes/translated/pes_native.cpp)
target_include_directories(pestranslated PUBLIC ${CMAKE_SOURCE_DIR}/src/pes/translated)
# Each generated function is a file of its own that spends most of its compile time on the shared headers: grouped, the layer costs
# about an eighth of the CPU (64 functions: 41 s one by one, 5.3 s as one unit, -O2). -O3 gains nothing on this code.
set_target_properties(pestranslated PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
set_source_files_properties(${CMAKE_SOURCE_DIR}/src/pes/translated/pes_dispatch_gen.cpp ${CMAKE_SOURCE_DIR}/src/pes/translated/pes_native.cpp
                            PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
target_compile_options(pestranslated PRIVATE $<$<CONFIG:Release>:-O2>)

add_executable(pesfmt_dump apps/pesfmt_dump.cpp)
target_link_libraries(pesfmt_dump PRIVATE pesrig)
set_target_properties(pesfmt_dump PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

add_library(godotfootball SHARED
  src/gdext/register_types.cpp src/gdext/pes_library.cpp src/gdext/pes_texture.cpp src/gdext/pes_character.cpp
  src/gdext/pes_animation.cpp src/gdext/pes_marking.cpp src/gdext/gf_match.cpp src/gdext/pes_match.cpp src/gdext/pes_movie.cpp src/gdext/pes_hud.cpp src/gdext/pes_motion.cpp src/gdext/pes_broadcast_camera.cpp src/gdext/pes_cutscene_camera.cpp src/pes/fixdemo_camera_list.cpp src/gdext/pes_mesh.cpp src/gdext/pes_model.cpp src/gdext/pes_lighting.cpp src/gdext/pes_effects.cpp src/gdext/pes_turf.cpp src/gdext/pes_audience.cpp src/gdext/pes_audio.cpp src/gdext/pes_sound_stream.cpp src/gdext/pes_turf.cpp)
# pesfmt's movestep_run.cpp calls LocomotionStyle from pesmovestepcore (see gfsim_run below). The
# shared library links without complaint when that symbol is missing, and Godot then refuses to
# load the extension, so name pesmovestepcore after pesfmt here too.
target_include_directories(godotfootball SYSTEM PRIVATE src/third_party)
# The commit the debug overlay names.
add_custom_target(build_commit ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DOUT=${CMAKE_BINARY_DIR}/commit/build_commit.h
                  -P ${CMAKE_SOURCE_DIR}/cmake/build_commit.cmake BYPRODUCTS ${CMAKE_BINARY_DIR}/commit/build_commit.h)
target_include_directories(godotfootball PRIVATE ${CMAKE_BINARY_DIR}/commit)
add_dependencies(godotfootball build_commit)
target_link_libraries(godotfootball PRIVATE gfsim pesrig godot-cpp pesfmt pesmovestepcore)
set_target_properties(godotfootball PROPERTIES
  PREFIX lib
  OUTPUT_NAME godotfootball
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/godot/bin)

add_subdirectory(src/sim)

add_executable(gfsim_run apps/gfsim_run.cpp)
target_link_libraries(gfsim_run PRIVATE gfsim)
# pesfmt's movestep_run.cpp calls LocomotionStyle, defined in pesmovestepcore (a static cycle):
# name pesmovestepcore again after pesfmt so the linker pulls it in.
target_link_libraries(gfsim_run PRIVATE pesfmt pesmovestepcore)
set_target_properties(gfsim_run PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

# PES's own match in a process of its own (src/gdext/pes_match.hpp reads it). It needs the translated layer of the whole frame, which is made
# from the user's own image (PES_EXE) by tools/build_pes_layer.sh: `cmake --build build --target pes_match` runs that first (the first time
# takes long, so neither is part of a plain build). GF_PES_FRAME_LAYER names a library that is already made instead.
# Static and position-independent: its addresses must stay clear of the match's.
set(GF_PES_FRAME_LAYER "" CACHE FILEPATH "libpestranslated.a holding every function of a PES frame (empty: pes_layer builds it from PES_EXE)")
set(PES_EXE "$ENV{PES_EXE}" CACHE FILEPATH "the dump of the running game (tools/pes21_import/README.md)")
set(_pes_frame_layer "${GF_PES_FRAME_LAYER}")
if(NOT _pes_frame_layer AND PES_EXE)
  set(_pes_frame_layer ${CMAKE_BINARY_DIR}/pes_layer/libpestranslated.a)
  add_custom_target(pes_layer COMMAND ${CMAKE_SOURCE_DIR}/tools/build_pes_layer.sh --exe ${PES_EXE} --out ${CMAKE_BINARY_DIR}/pes_layer
                    BYPRODUCTS ${_pes_frame_layer} USES_TERMINAL VERBATIM)
endif()
if(_pes_frame_layer)
  # What stands in the place of translated functions, written by hand (src/pes/pes_replace.hpp). Bit for bit PES's arithmetic: no fused steps.
  set(_pes_by_hand src/pes/ball_flight/flight.cpp src/pes/ball_flight/ground.cpp src/pes/ball_flight/track.cpp src/pes/ball_flight/pes_adapter.cpp
      src/pes/guarded/constants.cpp src/pes/guarded/guarded.cpp src/pes/guarded/match_env.cpp src/pes/guarded/match_objects.cpp src/pes/guarded/physics.cpp src/pes/guarded/sound.cpp src/pes/guarded/registry.cpp src/pes/guarded/scene_settings.cpp src/pes/guarded/stadium.cpp)
  set_source_files_properties(${_pes_by_hand} PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
  add_executable(pes_match apps/pes_match.cpp apps/pes_match_coach.cpp apps/pes_match_debug.cpp apps/pes_match_drawing.cpp apps/pes_match_objects.cpp apps/pes_match_nets.cpp apps/pes_match_popups.cpp apps/pes_match_sound.cpp apps/pes_match_teams.cpp src/pes/vfs.cpp src/pes/cpk.cpp src/pes/sound_bank.cpp
                 ${_pes_by_hand})
  if(TARGET pes_layer)
    set_target_properties(pes_match PROPERTIES EXCLUDE_FROM_ALL ON)
    add_dependencies(pes_match pes_layer)
  endif()
  target_include_directories(pes_match PRIVATE src src/pes/translated ${CMAKE_BINARY_DIR}/commit)
  add_dependencies(pes_match build_commit)
  target_link_libraries(pes_match PRIVATE ${_pes_frame_layer})
  target_link_options(pes_match PRIVATE -static-pie LINKER:--wrap=_Z19pes_dispatch_lookupm LINKER:--wrap=_Z20pes_dispatch_missingm LINKER:--wrap=_Z21pes_native_heap_allocR8PesState
                      LINKER:--wrap=_Z20pes_native_heap_freeR8PesState LINKER:--wrap=_Z16pes_fn_14195D010R8PesState
                      LINKER:--wrap=_Z16pes_fn_141EAE180R8PesState LINKER:--wrap=_Z16pes_fn_141EAE080R8PesState LINKER:--wrap=_Z16pes_fn_14195D080R8PesState LINKER:--wrap=_Z16pes_fn_140A3DC40R8PesState
                      LINKER:--wrap=_Z16pes_fn_1404F6C30R8PesState
                      LINKER:--wrap=_Z16pes_fn_140E5A870R8PesState LINKER:--wrap=_Z16pes_fn_140E8FAF0R8PesState LINKER:--wrap=_Z16pes_fn_140E508C0R8PesState LINKER:--wrap=_Z16pes_fn_140E534E0R8PesState LINKER:--wrap=_Z16pes_fn_140E8E920R8PesState
                      LINKER:--wrap=_Z16pes_fn_1414A8790R8PesState LINKER:--wrap=_Z16pes_fn_14038E6F0R8PesState
                      LINKER:--wrap=_Z24pes_service_fs_op_createR8PesState LINKER:--wrap=_Z25pes_service_fs_op_destroyR8PesState
                      LINKER:--wrap=_Z27pes_service_anime_singletonR8PesState)
  set_target_properties(pes_match PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)
endif()
# Two development builds of it.
# pes_match_emulate: what the layer lacks runs in a CPU emulator, and PES_FOUND names the file its addresses go to. Needs unicorn (pip install
# unicorn for GF_DIFF_PYTHON, or the system's package); without it there is no such target.
# pes_match_check: every function written by hand runs beside PES's on the same state, and what they leave is compared.
if(TARGET pes_layer)
  get_target_property(_sources pes_match SOURCES)
  get_target_property(_link_options pes_match LINK_OPTIONS)
  add_executable(pes_match_check EXCLUDE_FROM_ALL ${_sources} src/pes/pes_check.cpp)
  target_compile_definitions(pes_match_check PRIVATE PES_CHECK)
  target_link_options(pes_match_check PRIVATE ${_link_options})
  if(DEFINED ENV{GF_DIFF_PYTHON})
    execute_process(COMMAND $ENV{GF_DIFF_PYTHON} -c "import os, unicorn; print(os.path.dirname(unicorn.__file__))"
                    OUTPUT_VARIABLE _unicorn OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  endif()
  find_path(UNICORN_INCLUDE_DIR unicorn/unicorn.h HINTS ${_unicorn}/include)
  find_library(UNICORN_LIBRARY NAMES libunicorn.a unicorn HINTS ${_unicorn}/lib)
  if(UNICORN_INCLUDE_DIR AND UNICORN_LIBRARY)
    add_executable(pes_match_emulate EXCLUDE_FROM_ALL ${_sources} apps/pes_match_emulate.cpp)
    target_compile_definitions(pes_match_emulate PRIVATE PES_EMULATE)
    target_include_directories(pes_match_emulate PRIVATE ${UNICORN_INCLUDE_DIR})
    target_link_options(pes_match_emulate PRIVATE ${_link_options})
    target_link_libraries(pes_match_emulate PRIVATE ${UNICORN_LIBRARY})
    set(_pes_match_emulate pes_match_emulate)
  endif()
  # The same check on random balls, without a match: pes_ball_flight_check "$PES_EXE".
  add_executable(pes_ball_flight_check EXCLUDE_FROM_ALL tests/pes_ball_flight_check.cpp ${_pes_by_hand} src/pes/pes_check.cpp)
  target_compile_definitions(pes_ball_flight_check PRIVATE PES_CHECK)
  foreach(_program pes_match_check ${_pes_match_emulate} pes_ball_flight_check)
    target_include_directories(${_program} PRIVATE src src/pes/translated ${CMAKE_BINARY_DIR}/commit)
    add_dependencies(${_program} build_commit pes_layer)
    target_link_libraries(${_program} PRIVATE ${_pes_frame_layer})
    set_target_properties(${_program} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)
  endforeach()
endif()

enable_testing()
add_subdirectory(tests)
