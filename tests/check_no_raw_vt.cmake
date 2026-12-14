# Static check for the M2 exit criterion "zero raw VT in app code".
#
# usage: cmake -DFILES="<a.c>;<b.c>" -P check_no_raw_vt.cmake
#
# Fails (exit status 1) if any of the given source files contains an escape-character literal
# in any common spelling: \x1b / \x1B (also with leading zeros), \033, \e, \u001b / \U0000001b,
# the C1 CSI \x9b, or the raw ESC byte (0x1B) itself.
if(NOT FILES)
  message(FATAL_ERROR "check_no_raw_vt: pass -DFILES=<semicolon separated list of files>")
endif()

string(ASCII 27 _esc)
set(_bad 0)
foreach(_file IN LISTS FILES)
  if(NOT EXISTS "${_file}")
    message(SEND_ERROR "check_no_raw_vt: no such file: ${_file}")
    set(_bad 1)
    continue()
  endif()
  file(READ "${_file}" _content)
  string(TOLOWER "${_content}" _lower)
  set(_hits "")
  # \x1b, \x01b, \x0001b ... and the C1 CSI \x9b
  if(_lower MATCHES "\\\\x0*1b" OR _lower MATCHES "\\\\x0*9b")
    list(APPEND _hits "hex escape for ESC / CSI")
  endif()
  # \033 (octal), also \0033-style over-long forms are not valid C, so only the 3-digit form
  if(_lower MATCHES "\\\\033")
    list(APPEND _hits "octal escape \\033")
  endif()
  # \e (GNU extension)
  if(_lower MATCHES "\\\\e")
    list(APPEND _hits "\\e escape")
  endif()
  # universal character names for U+001B / U+009B
  if(_lower MATCHES "\\\\u0*1b" OR _lower MATCHES "\\\\u0*9b")
    list(APPEND _hits "universal character name for ESC / CSI")
  endif()
  string(FIND "${_content}" "${_esc}" _pos)
  if(NOT _pos EQUAL -1)
    list(APPEND _hits "raw ESC byte")
  endif()
  if(_hits)
    message(SEND_ERROR "check_no_raw_vt: ${_file} contains a raw terminal control string (${_hits})")
    set(_bad 1)
  else()
    message(STATUS "check_no_raw_vt: ${_file}: ok")
  endif()
endforeach()
if(_bad)
  message(FATAL_ERROR "check_no_raw_vt: failed")
endif()
