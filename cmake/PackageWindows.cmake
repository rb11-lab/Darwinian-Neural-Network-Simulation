set(PACKAGE_NAME "Darwinian-Neural-Network-Simulation-windows-x64")
set(PACKAGE_DIR "${BINARY_DIR}/package/${PACKAGE_NAME}")
set(ZIP_FILE "${SOURCE_DIR}/${PACKAGE_NAME}.zip")

file(REMOVE_RECURSE "${BINARY_DIR}/package")
file(MAKE_DIRECTORY "${PACKAGE_DIR}/bin")
file(MAKE_DIRECTORY "${PACKAGE_DIR}/licenses/raylib")

configure_file("${EXECUTABLE}" "${PACKAGE_DIR}/bin/darwinian_sim.exe" COPYONLY)
configure_file("${RAYLIB_LICENSE}" "${PACKAGE_DIR}/licenses/raylib/LICENSE.txt" COPYONLY)

file(REMOVE "${ZIP_FILE}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${ZIP_FILE}" --format=zip "${PACKAGE_NAME}"
    WORKING_DIRECTORY "${BINARY_DIR}/package"
    RESULT_VARIABLE TAR_RESULT
)

if(NOT TAR_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to create ${ZIP_FILE}")
endif()
