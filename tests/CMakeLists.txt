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
endif()