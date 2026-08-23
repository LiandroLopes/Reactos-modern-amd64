# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    bthenum.c
    bthenum.h)

add_library(bthenum MODULE
    ${SOURCE}
    bthenum.rc)

set_module_type(bthenum kernelmodedriver)
add_importlibs(bthenum ntoskrnl hal)
add_pch(bthenum bthenum.h SOURCE)
add_cd_file(TARGET bthenum DESTINATION reactos/system32/drivers NO_CAB FOR all)
