# =============================================================================
# tests/check_bake_font.cmake: the font bake gives the same bytes every time
#
# tools/bake_font.c turns a font file into C data (the real font's atlas,
# render/sdffont.h). A build must not depend on when or how often it ran:
# this bakes one face again and compares the result, byte for byte, with the
# file the build compiled. Run by ctest as engine.bake_font, in script mode:
#     cmake -DTOOL=<perdia_bake_font> -DFONT=<a .ttf> -DNAME=<its C name>
#           -DBUILT=<the build's baked .c> -DWORK=<a folder to write in>
#           -P check_bake_font.cmake
# =============================================================================
cmake_minimum_required(VERSION 3.26)   # the same policies as the build (CMakeLists.txt)

if(NOT DEFINED TOOL OR NOT DEFINED FONT OR NOT DEFINED NAME OR NOT DEFINED BUILT OR NOT DEFINED WORK)
    message(FATAL_ERROR "check_bake_font.cmake needs -DTOOL=, -DFONT=, -DNAME=, -DBUILT= and -DWORK=")
endif()
file(MAKE_DIRECTORY ${WORK})
set(again ${WORK}/again.c)
execute_process(COMMAND ${TOOL} ${FONT} ${again} ${NAME} RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "baking ${FONT} failed (${result})")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${again} ${BUILT} RESULT_VARIABLE differs)
if(NOT differs EQUAL 0)
    message(FATAL_ERROR "a second bake of ${FONT} differs from ${BUILT}: the bake is not deterministic")
endif()

# A file that is not a font is refused, not baked into nonsense.
file(WRITE ${WORK}/not_a_font.ttf "this is not a font\n")
execute_process(COMMAND ${TOOL} ${WORK}/not_a_font.ttf ${WORK}/bad.c bad RESULT_VARIABLE result ERROR_QUIET)
if(result EQUAL 0)
    message(FATAL_ERROR "a file that is not a font was baked")
endif()
