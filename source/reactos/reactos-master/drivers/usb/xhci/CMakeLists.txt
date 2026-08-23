# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

list(APPEND SOURCE
    xhci.c
    xhci.h)

add_library(xhci MODULE
    ${SOURCE}
    xhci.rc)

option(REACTOS_XHCI_ENABLE_EXPERIMENTAL
       "Enable incomplete xHCI parser/ring contracts (not a USBPORT host controller)"
       OFF)

if(REACTOS_XHCI_ENABLE_EXPERIMENTAL)
    target_compile_definitions(xhci PRIVATE XHCI_ENABLE_EXPERIMENTAL=1)
endif()

set_module_type(xhci kernelmodedriver)
add_importlibs(xhci ntoskrnl hal)
add_pch(xhci xhci.h SOURCE)
add_cd_file(TARGET xhci DESTINATION reactos/system32/drivers NO_CAB FOR all)
