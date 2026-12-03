# TRG Launcher 3.0: the launcher for a project with one game (trg::launcher3). It is the 2.0 dashboard
# (launcher2, trg::launcher2) in its single game layout, so this target only adds the 3.0 header.
# A project links trg::launcher3, fills in a trg::launcher3::ProjectConfig and calls trg::launcher3::Run.
# See README.md.

if(NOT TARGET trg::launcher2)
  message(FATAL_ERROR "TRG Launcher 3.0 needs TRG Launcher 2.0 (TRG_LAUNCHER_2 ON).")
endif()

add_library(trg_launcher3 INTERFACE)
add_library(trg::launcher3 ALIAS trg_launcher3)
target_include_directories(trg_launcher3 INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(trg_launcher3 INTERFACE trg::launcher2)

if(TRG_LAUNCHER3_BUILD_EXAMPLE)
  add_subdirectory(examples/single)

  # A stand-in for a recompiled game: prepares "shaders" (writing the progress file the launcher reads) and
  # otherwise waits a moment and closes. For testing the shader screen and Play without a real port.
  add_executable(trg_fake_game WIN32 tools/fake_game.cpp)
  target_compile_features(trg_fake_game PRIVATE cxx_std_17)
  if(MSVC)
    target_link_options(trg_fake_game PRIVATE /ENTRY:mainCRTStartup)
  endif()

  # Title update and DLC tests: package reading, the journaled overlay and its recovery, DLC installs, the list for
  # the game. `addons_test --make-samples <folder>` writes sample packages for trying the setup screen.
  add_executable(trg_addons_test tests/addons_test.cpp)
  target_link_libraries(trg_addons_test PRIVATE trg::launcher2)
  target_include_directories(trg_addons_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../launcher2/src)
  if(MSVC)
    target_compile_options(trg_addons_test PRIVATE /utf-8)
    target_compile_definitions(trg_addons_test PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
  endif()
  add_test(NAME addons COMMAND trg_addons_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif()
