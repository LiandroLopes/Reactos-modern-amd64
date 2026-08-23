# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(d2d1.dll d2d1.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    main.c
    softgfx.c
    d2d1_private.h
    softgfx.h
    ${CMAKE_CURRENT_BINARY_DIR}/d2d1.def)

add_library(d2d1 MODULE ${SOURCE})
set_module_type(d2d1 win32dll ENTRYPOINT 0)
target_link_libraries(d2d1 crtheap)
add_importlibs(d2d1 kernel32 ntdll)
add_cd_file(TARGET d2d1 DESTINATION reactos/system32 FOR all)
