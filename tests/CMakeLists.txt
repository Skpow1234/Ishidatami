# Unit tests (label "unit"): the real widgets and real Irodori, driven by tests/fakes/chakai_fake.c
# (a scripted stand-in for Chakai's loop; message types come from the real Chakai headers).
# Integration test (label "integration", Linux): the settings_screen demo inside a pty.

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
ishidatami_add_unit_test(test_golden)

# POSIX pseudo-terminal integration test. Linux only; there is no automated Windows console test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND TARGET settings_screen)
  add_executable(test_settings_pty test_settings_pty.c)
  ishidatami_configure_target(test_settings_pty)
  find_library(ISHIDATAMI_UTIL_LIBRARY util) # openpty(): separate libutil on glibc < 2.34
  if(ISHIDATAMI_UTIL_LIBRARY)
    target_link_libraries(test_settings_pty PRIVATE ${ISHIDATAMI_UTIL_LIBRARY})
  endif()
  add_dependencies(test_settings_pty settings_screen)
  foreach(_scenario pick_yes pick_no quit_esc quit_ctrl_c not_a_tty)
    add_test(NAME test_settings_pty.${_scenario}
             COMMAND test_settings_pty $<TARGET_FILE:settings_screen> ${_scenario})
    set_tests_properties(test_settings_pty.${_scenario} PROPERTIES LABELS integration TIMEOUT 60)
  endforeach()
endif()
