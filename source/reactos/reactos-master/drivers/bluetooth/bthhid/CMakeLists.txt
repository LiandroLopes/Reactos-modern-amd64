# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    bthhid.c
    bthhid.h)

add_library(bthhid MODULE
    ${SOURCE}
    bthhid.rc)

set_module_type(bthhid kernelmodedriver)
add_importlibs(bthhid ntoskrnl hal)
add_pch(bthhid bthhid.h SOURCE)
add_cd_file(TARGET bthhid DESTINATION reactos/system32/drivers NO_CAB FOR all)
