cmake_minimum_required(VERSION 3.29)
project(MultiFileRenamer VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)


find_package(Qt6 COMPONENTS
        Core
        Gui
        Network
        Widgets
        REQUIRED)

add_executable(MultiFileRenamer
        main.cpp
        mainwindow.h
        mainwindow.cpp
        tabs/multifilerenamertab.h
        tabs/multifilerenamertab.cpp
        tabs/tvshowrenamertab.h
        tabs/tvshowrenamertab.cpp
        tabs/instructionstab.h
        tabs/instructionstab.cpp
        widgets/regexhighlightdisplay.h
        widgets/regexhighlightdisplay.cpp
)
target_link_libraries(MultiFileRenamer
        Qt::Core
        Qt::Gui
        Qt::Network
        Qt::Widgets
)

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE NAMES windeployqt
            HINTS "${Qt6_DIR}/../../../bin")
    find_program(INNO_SETUP_COMPILER NAMES ISCC.exe ISCC
            HINTS
            "$ENV{ProgramFiles}/Inno Setup 7"
            "$ENV{ProgramFiles}/Inno Setup 6"
            "C:/Program Files (x86)/Inno Setup 6")

    if(WINDEPLOYQT_EXECUTABLE AND INNO_SETUP_COMPILER)
        set(INSTALLER_STAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/installer/stage/$<CONFIG>")
        set(INSTALLER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/installer/output/$<CONFIG>")
        set(WINDEPLOYQT_COMMAND "${WINDEPLOYQT_EXECUTABLE}")

        if(MSVC)
            file(TO_CMAKE_PATH "${CMAKE_CXX_COMPILER}" _compiler_path)
            string(REGEX REPLACE "/Tools/MSVC/.*$" "" _vc_dir "${_compiler_path}")
            if(NOT _vc_dir STREQUAL _compiler_path)
                set(WINDEPLOYQT_COMMAND "${CMAKE_COMMAND}" -E env
                        "VCINSTALLDIR=${_vc_dir}/" "${WINDEPLOYQT_EXECUTABLE}")
            endif()
        endif()

        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(INSTALLER_REDIST_NAME vc_redist.x64.exe)
        else()
            set(INSTALLER_REDIST_NAME vc_redist.x86.exe)
        endif()

        if(MSVC)
            set(CHECK_INSTALLER_RUNTIME_COMMAND
                    COMMAND "${CMAKE_COMMAND}"
                        "-DSTAGE_DIR=${INSTALLER_STAGE_DIR}"
                        "-DREDIST_NAME=${INSTALLER_REDIST_NAME}"
                        "-DCONFIG=$<CONFIG>"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckInstallerRuntime.cmake")
        endif()

        add_custom_target(installer
                COMMAND "${CMAKE_COMMAND}"
                    "-DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                    "-DSTAGE_DIR=${INSTALLER_STAGE_DIR}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PrepareInstaller.cmake"
                COMMAND "${CMAKE_COMMAND}" -E copy
                    "$<TARGET_FILE:MultiFileRenamer>" "${INSTALLER_STAGE_DIR}/"
                COMMAND ${WINDEPLOYQT_COMMAND}
                    --dir "${INSTALLER_STAGE_DIR}"
                    "$<TARGET_FILE:MultiFileRenamer>"
                ${CHECK_INSTALLER_RUNTIME_COMMAND}
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${INSTALLER_OUTPUT_DIR}"
                COMMAND "${INNO_SETUP_COMPILER}"
                    "/DAppVersion=${PROJECT_VERSION}"
                    "/DSourceDir=${INSTALLER_STAGE_DIR}"
                    "/DOutputDir=${INSTALLER_OUTPUT_DIR}"
                    "/DOutputBaseFilename=MultiFileRenamer-${PROJECT_VERSION}-$<CONFIG>-Setup"
                    "/DRedistName=${INSTALLER_REDIST_NAME}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/installer/MultiFileRenamer.iss"
                DEPENDS MultiFileRenamer
                COMMENT "Creating the MultiFileRenamer Inno Setup installer"
                VERBATIM)
    else()
        message(STATUS "Installer target unavailable: install Inno Setup and Qt's windeployqt")
    endif()
endif()
