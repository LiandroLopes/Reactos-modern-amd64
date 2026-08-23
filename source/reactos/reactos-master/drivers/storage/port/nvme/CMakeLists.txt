# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    nvme.c
    nvme.h)

option(REACTOS_NVME_ENABLE_EXPERIMENTAL
       "Enable the incomplete NVMe queue/I/O path (unsafe for release builds)"
       OFF)

add_library(nvme MODULE
    ${SOURCE}
    nvme.rc)

if(REACTOS_NVME_ENABLE_EXPERIMENTAL)
    target_compile_definitions(nvme PRIVATE NVME_ENABLE_EXPERIMENTAL=1)
endif()

set_module_type(nvme kernelmodedriver)
add_importlibs(nvme storport ntoskrnl hal)
add_pch(nvme nvme.h SOURCE)
add_cd_file(TARGET nvme DESTINATION reactos/system32/drivers NO_CAB FOR all)
