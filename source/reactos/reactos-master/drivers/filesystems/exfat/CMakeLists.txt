# Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
# The driver is an isolated recognition boundary; it is not boot-loaded.

list(APPEND SOURCE
    exfat.c
    exfat.h)

add_library(exfat MODULE ${SOURCE} exfat.rc)
set_module_type(exfat kernelmodedriver)
add_importlibs(exfat ntoskrnl hal)
add_pch(exfat exfat.h SOURCE)
# Deliberately not added to the ISO: mount/write support is not promoted yet.
