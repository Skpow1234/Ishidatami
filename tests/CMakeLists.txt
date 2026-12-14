# Unit tests (label "unit"): the real widgets and real Irodori, driven by tests/fakes/chakai_fake.c
# (a scripted stand-in for Chakai's loop; message types come from the real Chakai headers).
# Integration tests (label "integration", Linux): the settings_screen and notes_screen demos inside a pty.

# Registers every TEST(name) of tests/<suite>.c as its own CTest test "<suite>.<name>".
function(ishidatami_add_unit_test suite)
  add_executable(${suite} ${suite}.c fakes/chakai_fake.c)
  target_link_libraries(${suite} PRIVATE ishidatami)
  target_include_directories(${suite} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/fakes)
  target_compile_definitions(${suite} PRIVATE
    ISHIDATAMI_EXPECT_MAJOR=${PROJECT_VERSION_MAJOR}
    ISHIDATAMI_EXPECT_MINOR=${PROJECT_VERSION_MINOR}
    ISHIDATAMI_EXPECT_PATCH=${PROJECT_VERSION_PATCH})
  ishidatami_configure_target(${suite})

  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/${suite}.c)
  file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/${suite}.c _cases REGEX "^TEST\\(")
  foreach(_line IN LISTS _cases)
    string(REGEX REPLACE "^TEST\\(([A-Za-z0-9_]+)\\).*$" "\\1" _case "${_line}")
    add_test(NAME ${suite}.${_case} COMMAND ${suite} ${_case})
    set_tests_properties(${suite}.${_case} PROPERTIES LABELS unit TIMEOUT 30)
  endforeach()
endfunction()

ishidatami_add_unit_test(test_version)
ishidatami_add_unit_test(test_list_update)
ishidatami_add_unit_test(test_list_view)
ishidatami_add_unit_test(test_confirm_update)
ishidatami_add_unit_test(test_confirm_view)
ishidatami_add_unit_test(test_input_update)
ishidatami_add_unit_test(test_input_view)
ishidatami_add_unit_test(test_viewport_update)
ishidatami_add_unit_test(test_viewport_view)
ishidatami_add_unit_test(test_clip)
ishidatami_add_unit_test(test_fit)
ishidatami_add_unit_test(test_degrade)
ishidatami_add_unit_test(test_golden)
ishidatami_add_unit_test(test_progress_state)
ishidatami_add_unit_test(test_progress_view)
ishidatami_add_unit_test(test_spinner_update)
ishidatami_add_unit_test(test_spinner_view)
ishidatami_add_unit_test(test_compose)

# M2 exit criterion: the settings_all example has zero raw VT (escape literals) in its source. The check is a
# CMake script, so it runs wherever the unit tests run (also on Windows). The `detects_*` cases prove the
# script is not vacuous: each feeds it a generated file with one escape spelling and must fail.
if(ISHIDATAMI_BUILD_EXAMPLES)
  add_test(NAME example_settings_all.no_raw_vt
           COMMAND ${CMAKE_COMMAND} -DFILES=${PROJECT_SOURCE_DIR}/examples/settings_all.c
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_raw_vt.cmake)
  set_tests_properties(example_settings_all.no_raw_vt PROPERTIES LABELS unit TIMEOUT 30)
endif()

string(ASCII 27 _ishi_esc)
function(ishidatami_add_vt_sample name body)
  set(_file "${CMAKE_CURRENT_BINARY_DIR}/vt_sample_${name}.c")
  file(WRITE "${_file}" "char *s = \"${body}\"\n")
  add_test(NAME check_no_raw_vt.detects_${name}
           COMMAND ${CMAKE_COMMAND} -DFILES=${_file} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_raw_vt.cmake)
  set_tests_properties(check_no_raw_vt.detects_${name} PROPERTIES LABELS unit TIMEOUT 30 WILL_FAIL TRUE)
endfunction()
ishidatami_add_vt_sample(hex_lower  "\\x1b[2J")
ishidatami_add_vt_sample(hex_upper  "\\x1B[H")
ishidatami_add_vt_sample(hex_padded "\\x001b[0m")
ishidatami_add_vt_sample(octal      "\\033[K")
ishidatami_add_vt_sample(gnu_e      "\\e[31m")
ishidatami_add_vt_sample(ucn        "\\u001b[1m")
ishidatami_add_vt_sample(c1_csi     "\\x9b2J")
ishidatami_add_vt_sample(raw_byte   "${_ishi_esc}[2J")
# POSIX pseudo-terminal integration tests. Linux only; there is no automated Windows console test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND TARGET settings_screen)
  find_library(ISHIDATAMI_UTIL_LIBRARY util) # openpty(): separate libutil on glibc < 2.34

  # ishidatami_add_pty_test(<test target> <demo target> <scenario>...)
  function(ishidatami_add_pty_test test demo)
    add_executable(${test} ${test}.c pty_harness.h)
    ishidatami_configure_target(${test})
    if(ISHIDATAMI_UTIL_LIBRARY)
      target_link_libraries(${test} PRIVATE ${ISHIDATAMI_UTIL_LIBRARY})
    endif()
    add_dependencies(${test} ${demo})
    foreach(_scenario IN LISTS ARGN)
      add_test(NAME ${test}.${_scenario}
               COMMAND ${test} $<TARGET_FILE:${demo}> ${_scenario})
      set_tests_properties(${test}.${_scenario} PROPERTIES LABELS integration TIMEOUT 60)
    endforeach()
  endfunction()

  ishidatami_add_pty_test(test_settings_pty settings_screen
    pick_yes pick_no quit_esc quit_ctrl_c not_a_tty)
  ishidatami_add_pty_test(test_notes_pty notes_screen
    utf8_note edit_keys scroll_notes quit_ctrl_c not_a_tty)
  ishidatami_add_pty_test(test_settings_all_pty settings_all
    apply_yes progress_advances spinner_animates apply_no cancel_esc edit_name edit_cancel read_notes
    quit_esc quit_q quit_ctrl_c quit_ctrl_c_while_applying quit_q_while_applying not_a_tty)
endif()
