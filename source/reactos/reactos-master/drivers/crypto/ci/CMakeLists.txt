# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(ci.sys ci.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    ci.c
    ci.h)

add_library(ci MODULE
    ${SOURCE}
    ci.rc
    ${CMAKE_CURRENT_BINARY_DIR}/ci.def)

set_module_type(ci kernelmodedriver)
add_importlibs(ci ntoskrnl hal)
add_cd_file(TARGET ci DESTINATION reactos/system32/drivers NO_CAB FOR all)
