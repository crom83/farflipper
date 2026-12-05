# farflipper for far2mac (macOS), through far2m-mac's far3compat adapter.
#
# On its own (needs: brew install cmake pkg-config protobuf):
#   cmake -S far2mac -B build && cmake --build build
# fetches far2m-mac's sources (or uses -DFAR2M_SOURCE_DIR=<far2m-mac>) and
# builds only the plugin. As a part of far2m:
#   cmake -S <far2m-mac> -B <build> -DFAR3_PLUGINS=<path to farflipper>
# Either way the plugin goes to ~/Library/Application Support/far2mac/Plugins.
cmake_minimum_required(VERSION 3.18)

if (NOT COMMAND far3_add_plugin)
	project(farflipper C CXX)
	set(FAR2M_SOURCE_DIR "" CACHE PATH "far2m-mac sources; fetched from FAR2M_GIT_REPOSITORY when empty")
	set(FAR2M_GIT_REPOSITORY "https://github.com/crom83/far2m-mac.git" CACHE STRING "")
	set(FAR2M_GIT_TAG "far3compat" CACHE STRING "far2m-mac branch or tag with far3compat")
	if (NOT FAR2M_SOURCE_DIR)
		include(FetchContent)
		# sources only: SOURCE_SUBDIR has no CMakeLists.txt, far2m itself is not configured
		FetchContent_Declare(far2m
			GIT_REPOSITORY ${FAR2M_GIT_REPOSITORY}
			GIT_TAG ${FAR2M_GIT_TAG}
			GIT_SHALLOW TRUE
			SOURCE_SUBDIR do-not-configure)
		FetchContent_MakeAvailable(far2m)
		set(FAR2M_SOURCE_DIR ${far2m_SOURCE_DIR})
	endif()
	include(${FAR2M_SOURCE_DIR}/far3compat/standalone.cmake)
endif()

set(FF ${CMAKE_CURRENT_SOURCE_DIR}/..)

find_package(protobuf CONFIG REQUIRED)

set(PROTOS application flipper gpio gui property storage system desktop)
set(PROTO_SRCS)
foreach(p ${PROTOS})
	list(APPEND PROTO_SRCS ${CMAKE_CURRENT_BINARY_DIR}/${p}.pb.cc)
endforeach()
add_custom_command(
	OUTPUT ${PROTO_SRCS}
	COMMAND protobuf::protoc --cpp_out=${CMAKE_CURRENT_BINARY_DIR} -I${CMAKE_CURRENT_SOURCE_DIR}/proto
		${CMAKE_CURRENT_SOURCE_DIR}/proto/*.proto
	DEPENDS protobuf::protoc
	COMMENT "farflipper: protoc")
# a library of its own: protobuf code must not see far3compat.h / WinPort macros
add_library(farflipper_proto STATIC ${PROTO_SRCS})
set_target_properties(farflipper_proto PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(farflipper_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(farflipper_proto PUBLIC protobuf::libprotobuf)

far3_add_plugin(farflipper
	SOURCES
		${FF}/farflipper.cpp
		${FF}/farflipperPlugin.cpp
		${FF}/protobuff.cpp
		${FF}/stdafx.cpp
		${FF}/stuffs/Config.cpp
		${FF}/stuffs/CStringMap.cpp
		${FF}/stuffs/FARstuffs.cpp
		${FF}/stuffs/myrtl.cpp
		${FF}/stuffs/MyStr.cpp
		${FF}/stuffs/stuffs.cpp
		${FF}/stuffs/taskbarIcon.cpp
	DEF ${FF}/farflipper.def
	INCLUDES ${FF} ${CMAKE_CURRENT_BINARY_DIR} ${FAR3COMPAT_DIR}/atl
	LANG ${FF}/texts/farflipper_Eng.lng ${FF}/texts/farflipper_Rus.lng ${FF}/texts/farflipper_Rus.hlf
	LIBS farflipper_proto
	# written for MSVC: templates use base class members without this->
	DEFINES _UNICODE UNICODE
	OPTIONS -fdelayed-template-parsing -Wno-microsoft-template -Wno-register)
