# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

spec2def(dwrite.dll dwrite.spec ADD_IMPORTLIB)

list(APPEND SOURCE
    main.c
    dwrite_private.h
    ${CMAKE_CURRENT_BINARY_DIR}/dwrite.def)

add_library(dwrite MODULE ${SOURCE})
set_module_type(dwrite win32dll ENTRYPOINT 0)
target_link_libraries(dwrite crtheap)
add_importlibs(dwrite kernel32 ntdll)
add_cd_file(TARGET dwrite DESTINATION reactos/system32 FOR all)
