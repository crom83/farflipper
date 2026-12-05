# farflipper for far2mac (macOS): built by far2m's far3compat adapter.
# far2m: cmake -DFAR3_PLUGINS=<path to farflipper> ...
# Needs: brew install protobuf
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
