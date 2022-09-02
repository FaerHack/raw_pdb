file(GLOB SOURCES "Foundation/*.h" "*.h" "*.cpp")

add_library(raw_pdb
	STATIC
	${SOURCES}
)

set_target_properties(raw_pdb PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(raw_pdb
  PUBLIC
    .
)

target_precompile_headers(raw_pdb
  PRIVATE
    PDB_PCH.h
)

if (RAWPDB_BUILD_EXAMPLES)
	add_subdirectory(Examples)
endif()

if (UNIX)
	include(GNUInstallDirs)

	install(
		TARGETS raw_pdb
		LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
	)

	file(GLOB_RECURSE HEADER_FILES
		"${CMAKE_CURRENT_SOURCE_DIR}/*.h"
	)

	file(GLOB_RECURSE HEADER_FILES_FOUNDATION
		"${CMAKE_CURRENT_SOURCE_DIR}/Foundation/*.h"
	)

	install(
		FILES ${HEADER_FILES}
		DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/raw_pdb/"
	)

	install(
		FILES ${HEADER_FILES_FOUNDATION}
		DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/raw_pdb/Foundation"
	)
endif (UNIX)
