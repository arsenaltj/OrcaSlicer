# Register optional Windows Open With candidates after the payload is installed.
# Keep these commands in includes to preserve NSIS quoting through CPackConfig.cmake.
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)

    # Keep Explorer's application candidates in sync with the model picker.
    file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../src/libslic3r/Format/ExternalModelFileTypes.hpp"
        _honor_extensions REGEX "^    +\"\\.glb\"")
    string(REGEX MATCHALL "\\.[a-z0-9]+" _honor_extensions "${_honor_extensions}")
    if (NOT _honor_extensions)
        message(FATAL_ERROR "Windows model file associations are missing")
    endif ()
    set(HONOR_MODEL_ASSOC_SUPPORTED_TYPES "")
    foreach (_extension IN LISTS _honor_extensions)
        string(APPEND HONOR_MODEL_ASSOC_SUPPORTED_TYPES [=[
  !insertmacro ${OP} ${ROOT} ${HANDLE} "${BASE}" "${HFA_APP}\SupportedTypes" "]=] "${_extension}" [=[" ""
]=])
    endforeach ()
    configure_file("${CMAKE_CURRENT_LIST_DIR}/WindowsModelFileAssociations.nsh.in"
        "${CMAKE_CURRENT_BINARY_DIR}/WindowsModelFileAssociations.nsh" @ONLY)
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_BINARY_DIR}/WindowsModelFileAssociations.nsh" _honor_assoc_nsh)
    string(REPLACE "\\" "\\\\" _honor_assoc_nsh "${_honor_assoc_nsh}")
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "!include \\\"${_honor_assoc_nsh}\\\"
!insertmacro HonorModelAssociationInstallHook")
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "!insertmacro HonorModelAssociationUninstallHook")
endif()
