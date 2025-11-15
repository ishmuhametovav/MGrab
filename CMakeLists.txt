cmake_minimum_required(VERSION 3.21)

project(MGrab VERSION 1.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
	main.cpp
	GUI.cpp
	functions.cpp
	MGrab.rc
)

set(HEADERS
	EveryThing.h
	GUI.h
	functions.h
	ObjectIDs.h
	resource.h
)

add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS})

if(MSVC)
	set_property(TARGET ${PROJECT_NAME} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
	target_link_options(${PROJECT_NAME} PRIVATE -static)
endif()

target_link_libraries(${PROJECT_NAME} 
	PRIVATE
		Ole32 
		User32
		Gdi32
		Shell32
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})