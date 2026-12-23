# The GameplayFootball match engine as a headless, deterministic library.
find_package(SQLite3 REQUIRED)
find_package(Boost REQUIRED CONFIG)

file(GLOB_RECURSE GFSIM_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/*.c)

add_library(gfsim STATIC ${GFSIM_SOURCES})
target_include_directories(gfsim PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(gfsim PUBLIC pesrig pesmovestepcore pestranslated SQLite3::SQLite3 Boost::headers)

# Release-only link-time optimization for the headless sim: same IEEE FP
# semantics (no fast-math), only cross-TU inlining and codegen. gfsim_run is
# batch CPU-bound, so the whole-program view pays off; the Godot plugin links
# the same archive and inherits it.
include(CheckIPOSupported)
check_ipo_supported(RESULT gfsim_ipo_supported OUTPUT gfsim_ipo_error)
# Fat objects hold the ordinary code beside it: tests/ links that (-fno-lto), or each of its 100 programs optimises the whole sim anew
# (about 6,000 s of a full build, 23-12-26). Same results bit for bit; gfsim_run takes 12% less CPU with it.
if(gfsim_ipo_supported)
  target_compile_options(gfsim PRIVATE $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU>>:-ffat-lto-objects>)
  set_property(TARGET gfsim PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()
