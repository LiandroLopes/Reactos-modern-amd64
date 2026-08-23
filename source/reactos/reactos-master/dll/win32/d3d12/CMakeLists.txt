# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(d3d12.dll d3d12.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    main.c
    d3d12_private.h
    ${CMAKE_CURRENT_BINARY_DIR}/d3d12.def)

add_library(d3d12 MODULE ${SOURCE})
set_module_type(d3d12 win32dll ENTRYPOINT 0)
target_link_libraries(d3d12 crtheap)
add_importlibs(d3d12 kernel32 ntdll)
add_cd_file(TARGET d3d12 DESTINATION reactos/system32 FOR all)
