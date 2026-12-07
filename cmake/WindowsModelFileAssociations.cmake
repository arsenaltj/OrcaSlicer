# Register optional Windows Open With candidates after the payload is installed.
# Keep these commands in includes to preserve NSIS quoting through CPackConfig.cmake.
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    configure_file("${CMAKE_CURRENT_LIST_DIR}/WindowsModelFileAssociations.nsh.in"
        "${CMAKE_CURRENT_BINARY_DIR}/WindowsModelFileAssociations.nsh" @ONLY)
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_BINARY_DIR}/WindowsModelFileAssociations.nsh" _honor_assoc_nsh)
    string(REPLACE "\\" "\\\\" _honor_assoc_nsh "${_honor_assoc_nsh}")
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "!include \\\"${_honor_assoc_nsh}\\\"
!insertmacro HonorModelAssociationInstallHook")
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "!insertmacro HonorModelAssociationUninstallHook")
endif()
