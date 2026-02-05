cmake_minimum_required(VERSION 3.10)

project("Metin2 db")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(METIN2_PATH /usr/home/metin2)

add_compile_definitions(__P4_VERSION__="110")
add_compile_definitions(__USER__="")
add_compile_definitions(__HOSTNAME__="")
add_compile_definitions(__PWD__="")
add_compile_definitions(_THREAD_SAFE)

add_executable(db 
	src/BlockCountry.cpp
	src/buffer_manager.cpp
	src/Cache.cpp
	src/ClientManager.cpp
	src/ClientManagerBoot.cpp
	src/ClientManagerEventFlag.cpp
	src/ClientManagerGuild.cpp
	src/ClientManagerHorseName.cpp
	src/ClientManagerIkarusShop.cpp
	src/ClientManagerLogin.cpp
	src/ClientManagerParty.cpp
	src/ClientManagerPlayer.cpp
	src/ClientManagerGiftCode.cpp
	src/Config.cpp
	src/CsvReader.cpp
	src/DBManager.cpp
	src/GuildManager.cpp
	src/HB.cpp
	src/IkarusShopCache.cpp
	src/ItemAwardManager.cpp
	src/ItemIDRangeManager.cpp
	src/Lock.cpp
	src/LoginData.cpp
	src/Main.cpp
	src/Marriage.cpp
	src/Monarch.cpp
	src/MoneyLog.cpp
	src/NetBase.cpp
	src/Peer.cpp
	src/PeerBase.cpp
	src/PrivManager.cpp
	src/ProtoReader.cpp
	src/version.cpp
)

target_compile_definitions(db PRIVATE FMT_HEADER_ONLY=1)

add_dependencies(db libthecore)
add_dependencies(db libgame)
add_dependencies(db libsql)
add_dependencies(db libpoly)

target_compile_options(db PRIVATE -g -Wall -O2 -pipe -fno-rtti -fno-exceptions)

# Pas de warning pour les caract�res cor�ens
target_compile_options(db PRIVATE -Wno-invalid-source-encoding)

find_library(MYSQL libmysqlclient.so /usr/local/lib/mysql)

target_include_directories(db PUBLIC ../../Extern/include)
target_include_directories(db PUBLIC /usr/local/include)
target_link_libraries(db libthecore)
target_link_libraries(db libgame)
target_link_libraries(db libpoly)
target_link_libraries(db libsql)
target_link_libraries(db ${MYSQL})
target_link_libraries(db -pthread)
