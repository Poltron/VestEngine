add_library(xxhash
	"${CMAKE_CURRENT_SOURCE_DIR}/src/xxhash.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/include/xxhash.h")
target_include_directories(xxhash PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

set_target_properties(xxhash PROPERTIES FOLDER "ThirdParty")