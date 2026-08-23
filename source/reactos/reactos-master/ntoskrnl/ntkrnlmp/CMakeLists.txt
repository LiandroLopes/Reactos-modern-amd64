# Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.


include(../ntos.cmake)

include_directories(${REACTOS_SOURCE_DIR}/ntoskrnl)
spec2def(ntkrnlmp.exe ../ntoskrnl.spec)

if(MSVC_IDE)
    set_source_files_properties(${NTKRNLMP_ASM_SOURCE} PROPERTIES COMPILE_DEFINITIONS "CONFIG_SMP")
endif()

add_asm_files(ntkrnlmp_asm ${NTKRNLMP_ASM_SOURCE})

if(ARCH STREQUAL "i386")
    list(APPEND NTKRNLMP_SOURCE
        ${REACTOS_SOURCE_DIR}/ntoskrnl/ke/i386/mproc.c)
elseif(ARCH STREQUAL "amd64")
    list(APPEND NTKRNLMP_SOURCE
        ${REACTOS_SOURCE_DIR}/ntoskrnl/ke/amd64/mproc.c)
elseif(ARCH STREQUAL "arm")
    #TBD
endif()

list(APPEND NTKRNLMP_PCH_SKIP_SOURCE
    ${REACTOS_SOURCE_DIR}/ntoskrnl/guid.c)

add_executable(ntkrnlmp
    ${ntkrnlmp_asm}
    ${NTKRNLMP_SOURCE}
    ${NTKRNLMP_PCH_SKIP_SOURCE}
    ${REACTOS_SOURCE_DIR}/ntoskrnl/ntoskrnl.rc
    ${CMAKE_CURRENT_BINARY_DIR}/ntkrnlmp.def)
set_module_type(ntkrnlmp kernel)
target_compile_definitions(ntkrnlmp PRIVATE CONFIG_SMP)

if(SYSCALL_STACK_PROTECTOR AND ARCH STREQUAL "amd64" AND
   (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang"))
    # Only functions explicitly marked with stack_protect are instrumented.
    target_compile_options(ntkrnlmp PRIVATE -fstack-protector-explicit)
endif()

# dynamic analysis switches
if(STACK_PROTECTOR OR SYSCALL_STACK_PROTECTOR)
    target_link_libraries(ntkrnlmp gcc_ssp_nt)
endif()

target_link_libraries(ntkrnlmp ntoskrnl_vista cportlib csq ${PSEH_LIB} arbiter cmlib ntlsalib rtl rtl_vista ${ROSSYM_LIB} libcntpr setjmp wdmguid poguid ioevent)
add_importlibs(ntkrnlmp hal kdcom bootvid)
add_pch(ntkrnlmp ${REACTOS_SOURCE_DIR}/ntoskrnl/include/ntoskrnl.h "${NTKRNLMP_PCH_SKIP_SOURCE}")
add_dependencies(ntkrnlmp psdk asm)
add_cd_file(TARGET ntkrnlmp DESTINATION reactos/system32 NO_CAB FOR all)
