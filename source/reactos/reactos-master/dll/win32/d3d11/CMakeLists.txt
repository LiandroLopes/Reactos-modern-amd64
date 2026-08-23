# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(d3d11.dll d3d11.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    main.c
    d3d11_private.h
    ${CMAKE_CURRENT_BINARY_DIR}/d3d11.def)

add_library(d3d11 MODULE ${SOURCE})
set_module_type(d3d11 win32dll ENTRYPOINT 0)
target_link_libraries(d3d11 crtheap)
add_importlibs(d3d11 kernel32 ntdll)
add_cd_file(TARGET d3d11 DESTINATION reactos/system32 FOR all)
