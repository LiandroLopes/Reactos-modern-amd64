# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.

add_executable(msinfo32 msinfo32.c)
set_module_type(msinfo32 win32cui UNICODE)
add_importlibs(msinfo32 advapi32 msvcrt kernel32)
add_cd_file(TARGET msinfo32 DESTINATION reactos/system32 FOR all)
