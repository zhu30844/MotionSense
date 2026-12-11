# Writes OUT with the version scripts/version.sh prints; leaves it alone when
# nothing changed, so nothing is rebuilt. Run with: cmake -DSCRIPT= -DOUT= -P
execute_process(COMMAND bash "${SCRIPT}"
    OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE)
if(version STREQUAL "")
    set(version "dev")
endif()
set(text "#define MS_VERSION \"${version}\"\n")
set(old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT old STREQUAL text)
    file(WRITE "${OUT}" "${text}")
endif()
