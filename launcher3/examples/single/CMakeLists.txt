# A TRG Launcher 3.0 project, built from launcher3/examples/single/project.cpp. A project of its own does the same
# in its CMakeLists.txt:
#
#   set(TRG_LAUNCHER_STANDALONE ON CACHE BOOL "" FORCE)
#   set(TRG_LAUNCHER_2 ON CACHE BOOL "" FORCE)
#   set(TRG_LAUNCHER_3 ON CACHE BOOL "" FORCE)
#   add_subdirectory(third_party/trg-launcher)
#   add_executable(my_launcher WIN32 src/project.cpp src/launcher.rc)
#   target_link_libraries(my_launcher PRIVATE trg::launcher3)
#
# plus the version definitions and MSVC options below.

set(LAUNCHER3_EXAMPLE_VERSION 3.0.0)
string(REPLACE "." "," _commas "${LAUNCHER3_EXAMPLE_VERSION}")

function(trg_launcher3_example name)
  add_executable(${name} WIN32 project.cpp launcher.rc)
  target_link_libraries(${name} PRIVATE trg::launcher3)
  target_compile_definitions(${name} PRIVATE PROJECT_VERSION="${LAUNCHER3_EXAMPLE_VERSION}"
    PROJECT_VERSION_COMMAS=${_commas},0)
  if(MSVC)
    target_compile_options(${name} PRIVATE /W4 /utf-8 /permissive-)
    target_link_options(${name} PRIVATE /ENTRY:mainCRTStartup)
  endif()
endfunction()

# The example as a project would ship it.
trg_launcher3_example(sneak_king_launcher)
# The same with the sample title update, DLC and shader preparation, for trying every 3.0 screen with the test
# packages (launcher3/tests) and the stand-in game (launcher3/tools/fake_game.cpp).
trg_launcher3_example(trg_launcher3_test)
target_compile_definitions(trg_launcher3_test PRIVATE TRG_LAUNCHER3_SAMPLE_ADDONS)
