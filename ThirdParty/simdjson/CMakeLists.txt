add_library(simdjson
	"${CMAKE_CURRENT_SOURCE_DIR}/src/simdjson.cpp"
	"${CMAKE_CURRENT_SOURCE_DIR}/include/simdjson.h")
target_include_directories(simdjson PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

set_target_properties(simdjson PROPERTIES FOLDER "ThirdParty")