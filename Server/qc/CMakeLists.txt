cmake_minimum_required(VERSION 3.10)

project("Metin2 qc")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(qc 
	src/qc.cc
	src/crc32.cc
)


target_compile_options(qc PRIVATE -Wall)

# Pas de warning pour les caractères coréens
# target_compile_options(qc PRIVATE -Wno-invalid-source-encoding)

target_include_directories(qc PRIVATE include)

find_library(LUA liblua.a PATHS ../../Extern/lib)
find_library(LUALIB liblualib.a PATHS ../../Extern/lib)

target_include_directories(qc PUBLIC /usr/local/include)
target_include_directories(qc PUBLIC ../../Extern/include)

target_link_libraries(qc ${LUA})
target_link_libraries(qc ${LUALIB})