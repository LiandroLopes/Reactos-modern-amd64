# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(vulkan-1.dll vulkan-1.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    main.c
    vulkan_private.h
    ${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def)

add_library(vulkan-1 MODULE ${SOURCE})
set_module_type(vulkan-1 win32dll ENTRYPOINT 0)
target_link_libraries(vulkan-1 crtheap)
add_importlibs(vulkan-1 kernel32 ntdll)
add_cd_file(TARGET vulkan-1 DESTINATION reactos/system32 FOR all)
