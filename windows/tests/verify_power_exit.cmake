# Real production initialization, confirmation, close animation and destruction.
# The isolated-root opt-in in runVisible replaces ALL Windows power functions.
if(NOT DEFINED APP OR NOT DEFINED WORK OR NOT ACTION MATCHES "^(shutdown|restart)$")
  message(FATAL_ERROR "Pass APP, WORK and ACTION=shutdown|restart")
endif()
file(MAKE_DIRECTORY "${WORK}")
set(attempts 10)
set(failure 0)
set(marker "Power exit verification passed")
if(FAIL)
  set(attempts 1)
  set(failure 1)
  set(marker "Power failure verification passed")
endif()
foreach(attempt RANGE 1 ${attempts})
  string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef nonce)
  set(root "${WORK}/${ACTION}-${nonce}")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env "ENDFIELDHUD_VERIFY_POWER_EXIT=${ACTION}"
    "ENDFIELDHUD_VERIFY_POWER_FAILURE=${failure}"
    "${APP}" --data-root "${root}" --no-onboarding
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error TIMEOUT 30)
  if(NOT "${result}" STREQUAL "0" OR NOT output MATCHES "${marker}")
    message(FATAL_ERROR "${ACTION} attempt ${attempt}: ${result}\n${output}\n${error}")
  endif()
endforeach()
message(STATUS "${ACTION}: ${attempts} production checks passed (failure=${failure}); fake OS calls only")
