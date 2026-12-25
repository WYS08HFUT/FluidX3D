cmake_minimum_required(VERSION 3.16)

project(FluidX3D LANGUAGES CXX)

# Build the normal executable with a tiny deterministic setup in a separate
# build directory when validating the OpenCL installation on a CPU or GPU.
option(FLUIDX3D_SMOKE_TEST "Use the finite headless OpenCL smoke-test setup" OFF)
set(fluidx3d_setup src/setup.cpp)
if(FLUIDX3D_SMOKE_TEST)
	set(fluidx3d_setup tests/smoke_setup.cpp)
endif()

add_executable(FluidX3D
	src/graphics.cpp
	src/info.cpp
	src/kernel.cpp
	src/lbm.cpp
	src/lodepng.cpp
	src/main.cpp
	${fluidx3d_setup}
	src/shapes.cpp
)

set_target_properties(FluidX3D PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
	CXX_EXTENSIONS OFF
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# FluidX3D loads STL meshes and the free-surface skybox relative to the executable:
# <exe_dir>/../stl and <exe_dir>/../skybox. Mirror both asset directories into the build tree.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/stl")
	add_custom_command(TARGET FluidX3D POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:FluidX3D>/../stl"
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/stl"
			"$<TARGET_FILE_DIR:FluidX3D>/../stl"
	)
else()
	message(STATUS "FluidX3D: stl directory not found; setups that need STL meshes will not run.")
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/skybox")
	add_custom_command(TARGET FluidX3D POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:FluidX3D>/../skybox"
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/skybox"
			"$<TARGET_FILE_DIR:FluidX3D>/../skybox"
	)
endif()

target_include_directories(FluidX3D PRIVATE src src/OpenCL/include)

find_package(Threads REQUIRED)
target_link_libraries(FluidX3D PRIVATE Threads::Threads)

if(WIN32)
	target_sources(FluidX3D PRIVATE src/resource.rc)
	target_link_directories(FluidX3D PRIVATE src/OpenCL/lib)
	target_link_libraries(FluidX3D PRIVATE OpenCL user32 gdi32)
elseif(APPLE)
	target_link_libraries(FluidX3D PRIVATE "-framework OpenCL")
elseif(ANDROID)
	target_link_directories(FluidX3D PRIVATE /system/vendor/lib64)
	target_link_libraries(FluidX3D PRIVATE OpenCL)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	# Use the target system's ICD loader, not the bundled x86-64 Linux binary.
	find_package(OpenCL REQUIRED)
	target_link_libraries(FluidX3D PRIVATE OpenCL::OpenCL)
else()
	message(FATAL_ERROR "FluidX3D does not support this platform.")
endif()

# The native graphics backend is selected by defines.hpp. AUTO follows the
# active definitions (BENCHMARK disables interactive graphics). Explicit
# ON/OFF remain supported for callers that manage their own configuration.
set(FLUIDX3D_ENABLE_X11 AUTO CACHE STRING "X11 graphics: AUTO, ON or OFF")
set_property(CACHE FLUIDX3D_ENABLE_X11 PROPERTY STRINGS AUTO ON OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/src/defines.hpp")
	file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/defines.hpp" interactive_def
		REGEX "^[ 	]*#[ 	]*define[ 	]+INTERACTIVE_GRAPHICS([ 	]|$)")
	file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/defines.hpp" benchmark_def
		REGEX "^[ 	]*#[ 	]*define[ 	]+BENCHMARK([ 	]|$)")
	set(needs_x11 OFF)
	if(interactive_def AND NOT benchmark_def)
		set(needs_x11 ON)
	endif()
	if(FLUIDX3D_ENABLE_X11 STREQUAL "AUTO")
		set(use_x11 ${needs_x11})
	elseif(FLUIDX3D_ENABLE_X11)
		set(use_x11 ON)
	else()
		set(use_x11 OFF)
	endif()
	if(needs_x11 AND NOT use_x11)
		message(FATAL_ERROR "INTERACTIVE_GRAPHICS requires X11: set FLUIDX3D_ENABLE_X11=AUTO or ON.")
	endif()
	if(use_x11)
		find_package(X11 REQUIRED)
		if(NOT TARGET X11::Xrandr)
			message(FATAL_ERROR "X11 graphics requires the Xrandr development package.")
		endif()
		target_link_libraries(FluidX3D PRIVATE X11::X11 X11::Xrandr)
	endif()
elseif(FLUIDX3D_ENABLE_X11 AND NOT FLUIDX3D_ENABLE_X11 STREQUAL "AUTO")
	if(APPLE)
		# Preserve the existing explicit opt-in XQuartz layout.
		target_link_directories(FluidX3D PRIVATE /opt/X11/lib)
		target_link_libraries(FluidX3D PRIVATE X11 Xrandr)
	else()
		message(FATAL_ERROR "X11 linking is only supported on Linux and macOS.")
	endif()
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(FluidX3D PRIVATE -Wno-comment)
endif()

option(FLUIDX3D_BUILD_QT_LAUNCHER "Build the Qt case launcher" OFF)
if(FLUIDX3D_BUILD_QT_LAUNCHER)
	add_subdirectory(launcher)
endif()

if(FLUIDX3D_SMOKE_TEST)
	enable_testing()
	add_test(NAME fluidx3d_opencl_smoke COMMAND FluidX3D)
	set_tests_properties(fluidx3d_opencl_smoke PROPERTIES
		TIMEOUT 180
		ENVIRONMENT "FLUIDX3D_TOTAL_STEPS=;FLUIDX3D_VTK_SAVE_INTERVAL=;FLUIDX3D_VTK_SAVE_PATH=")
endif()
