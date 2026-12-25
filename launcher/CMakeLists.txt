cmake_minimum_required(VERSION 3.16)

project(FluidX3DLauncher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(FluidX3DLauncher WIN32 main.cpp)
target_include_directories(FluidX3DLauncher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(FluidX3DLauncher PRIVATE Qt6::Widgets)

if(WIN32)
	find_program(WINDEPLOYQT_EXECUTABLE windeployqt
		HINTS "${CMAKE_PREFIX_PATH}/bin" "C:/Qt/6.8.3/msvc2022_64/bin"
	)
	if(WINDEPLOYQT_EXECUTABLE)
		add_custom_command(TARGET FluidX3DLauncher POST_BUILD
			COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --no-opengl-sw --no-system-d3d-compiler --compiler-runtime "$<TARGET_FILE:FluidX3DLauncher>"
		)
	endif()
endif()
