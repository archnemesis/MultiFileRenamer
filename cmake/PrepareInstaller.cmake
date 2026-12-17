cmake_path(ABSOLUTE_PATH BUILD_DIR NORMALIZE OUTPUT_VARIABLE build_dir)
cmake_path(ABSOLUTE_PATH STAGE_DIR NORMALIZE OUTPUT_VARIABLE stage_dir)
cmake_path(IS_PREFIX build_dir "${stage_dir}" NORMALIZE is_in_build_dir)

if(NOT is_in_build_dir OR stage_dir STREQUAL build_dir)
    message(FATAL_ERROR "Installer stage directory must be inside the build directory")
endif()

file(REMOVE_RECURSE "${stage_dir}")
file(MAKE_DIRECTORY "${stage_dir}")
