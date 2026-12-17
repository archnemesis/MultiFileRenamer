if(CONFIG STREQUAL "Debug")
    # windeployqt stages debug runtime DLLs, not vc_redist.x64/x86.exe.
    return()
endif()

if(NOT EXISTS "${STAGE_DIR}/${REDIST_NAME}")
    message(FATAL_ERROR
            "windeployqt did not stage ${REDIST_NAME} for the ${CONFIG} installer; check the MSVC runtime deployment configuration")
endif()
