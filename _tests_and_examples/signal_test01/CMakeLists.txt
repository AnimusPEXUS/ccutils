cmake_minimum_required(VERSION 3.27)

project(ccutils_signal_test01)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(../.. ccutils-bindir)

add_executable(
	ccutils_signal_test01
	t.cpp
    )

target_link_libraries(
    ccutils_signal_test01
    PUBLIC
    ccutils_signal
    )

#target_include_directories(
#    ccutils_signal_test01 
#    PRIVATE 
#    ${ccutils_signal_INCLUDE_DIRS}
#    )

