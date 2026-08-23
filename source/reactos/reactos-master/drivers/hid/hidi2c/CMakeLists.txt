# Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
# No INF or ISO registration: a real I2C transport backend is still required.

list(APPEND SOURCE
    hidi2c.c
    hidi2c.h)

add_library(hidi2c MODULE ${SOURCE} hidi2c.rc)
set_module_type(hidi2c kernelmodedriver)
add_importlibs(hidi2c ntoskrnl hal)
add_pch(hidi2c hidi2c.h SOURCE)
