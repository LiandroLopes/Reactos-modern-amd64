# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    bthport.c
    bthport.h)

add_library(bthport MODULE
    ${SOURCE}
    bthport.rc)

set_module_type(bthport kernelmodedriver)
add_importlibs(bthport ntoskrnl hal)
add_pch(bthport bthport.h SOURCE)
add_cd_file(TARGET bthport DESTINATION reactos/system32/drivers NO_CAB FOR all)
