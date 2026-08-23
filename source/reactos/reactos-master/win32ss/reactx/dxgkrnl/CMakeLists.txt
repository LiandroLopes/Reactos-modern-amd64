# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    dxgkrnl.c
    dxgkrnl.h)

add_library(dxgkrnl MODULE
    ${SOURCE}
    dxgkrnl.rc)

set_module_type(dxgkrnl kernelmodedriver)
add_importlibs(dxgkrnl ntoskrnl hal)
add_pch(dxgkrnl dxgkrnl.h SOURCE)
add_cd_file(TARGET dxgkrnl DESTINATION reactos/system32/drivers NO_CAB FOR all)
