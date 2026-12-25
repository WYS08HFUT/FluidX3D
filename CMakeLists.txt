cmake_minimum_required(VERSION 3.16)

project(FluidX3D LANGUAGES CXX)

add_executable(FluidX3D
	src/graphics.cpp
	src/info.cpp
	src/kernel.cpp
	src/lbm.cpp
	src/lodepng.cpp
	src/main.cpp
	src/setup.cpp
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

target_include_directories(FluidX3D PRIVATE src/OpenCL/include)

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
	target_link_directories(FluidX3D PRIVATE src/OpenCL/lib)
	target_link_libraries(FluidX3D PRIVATE OpenCL)
else()
	message(FATAL_ERROR "FluidX3D does not support this platform.")
endif()

option(FLUIDX3D_ENABLE_X11 "Link X11 libraries for interactive graphics on Linux" OFF)
if(FLUIDX3D_ENABLE_X11)
	if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
		target_link_directories(FluidX3D PRIVATE src/X11/lib)
	elseif(APPLE)
		target_link_directories(FluidX3D PRIVATE /opt/X11/lib)
	else()
		message(FATAL_ERROR "X11 linking is only supported on Linux and macOS.")
	endif()
	target_link_libraries(FluidX3D PRIVATE X11 Xrandr)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(FluidX3D PRIVATE -Wno-comment)
endif()

option(FLUIDX3D_BUILD_QT_LAUNCHER "Build the Qt case launcher" OFF)
if(FLUIDX3D_BUILD_QT_LAUNCHER)
	add_subdirectory(launcher)
endif()
