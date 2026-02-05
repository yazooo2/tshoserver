cmake_minimum_required(VERSION 3.10)

project("Metin2 Game")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(METIN2_PATH /usr/home/metin2)

add_compile_definitions(__P4_VERSION__="41382")
add_compile_definitions(__USER__="")
add_compile_definitions(__HOSTNAME__="")
add_compile_definitions(__PWD__="")
add_compile_definitions(_THREAD_SAFE)
add_compile_definitions(NDEBUG)

add_custom_target(limit_time python3.11 ${PROJECT_SOURCE_DIR}/src/update_limit_time.py)

add_executable(game src/BattleArena.cpp src/day_change_mgr.cpp src/FSM.cpp src/MarkConvert.cpp src/MarkImage.cpp src/MarkManager.cpp src/OXEvent.cpp src/TrafficProfiler.cpp src/ani.cpp
		  src/arena.cpp src/banword.cpp src/battle.cpp src/block_country.cpp src/buffer_manager.cpp src/buffi.cpp src/building.cpp src/castle.cpp
		  src/char.cpp src/char_acce.cpp src/char_affect.cpp src/char_battle.cpp src/char_battlepass.cpp src/char_change_empire.cpp src/char_gem.cpp src/char_horse.cpp src/char_item.cpp src/char_manager.cpp
		  src/char_pet.cpp src/char_quickslot.cpp src/char_resist.cpp src/char_skill.cpp src/char_state.cpp src/PetSystem.cpp src/cmd.cpp src/cmd_emotion.cpp src/cmd_general.cpp
		  src/cmd_gm.cpp src/cmd_oxevent.cpp src/config.cpp src/constants.cpp src/crc32.cpp src/cuberenewal.cpp src/db.cpp src/desc.cpp
		  src/desc_client.cpp src/desc_manager.cpp src/desc_p2p.cpp src/dev_log.cpp src/dungeon.cpp src/empire_text_convert.cpp src/entity.cpp
		  src/entity_view.cpp src/event.cpp src/event_queue.cpp src/exchange.cpp src/file_loader.cpp src/fishing.cpp src/gm.cpp src/guild.cpp
		  src/guild_manager.cpp src/guild_war.cpp src/horse_rider.cpp src/horsename_manager.cpp
		  src/ikarus_shop.cpp src/ikarus_shop_manager.cpp src/ikarus_shop_safebox.cpp
		  src/input.cpp src/input_auth.cpp src/input_db.cpp
		  src/input_login.cpp src/input_main.cpp src/input_p2p.cpp src/input_udp.cpp src/ip_ban.cpp
		  src/item.cpp src/item_addon.cpp src/item_attribute.cpp src/item_manager.cpp src/item_manager_idrange.cpp src/locale.cpp
		  src/locale_service.cpp src/log.cpp src/login_data.cpp src/loot_filter.cpp src/lzo_manager.cpp src/marriage.cpp  src/messenger_manager.cpp 
		  src/mining.cpp src/mob_manager.cpp src/monarch.cpp src/motion.cpp src/New_PetSystem.cpp
		  src/over9refine.cpp src/p2p.cpp src/packet_info.cpp
		  src/party.cpp src/polymorph.cpp src/priv_manager.cpp src/pvp.cpp src/questevent.cpp src/questlua.cpp src/questlua_acce.cpp src/questlua_affect.cpp src/questlua_arena.cpp 
		  src/questlua_ba.cpp src/questlua_building.cpp src/questlua_danceevent.cpp src/questlua_dungeon.cpp src/questlua_forked.cpp src/questlua_game.cpp
		  src/questlua_global.cpp src/questlua_guild.cpp src/questlua_horse.cpp src/questlua_pet.cpp src/questlua_item.cpp src/questlua_marriage.cpp 
		  src/questlua_mgmt.cpp src/questlua_monarch.cpp src/questlua_npc.cpp src/questlua_oxevent.cpp src/questlua_party.cpp src/questlua_pc.cpp
		  src/questlua_quest.cpp src/questlua_target.cpp src/questmanager.cpp src/questnpc.cpp src/questpc.cpp
		  src/refine.cpp src/regen.cpp src/safebox.cpp src/sectree.cpp src/sectree_manager.cpp src/sequence.cpp src/shop.cpp
		  src/skill.cpp src/start_position.cpp src/target.cpp src/text_file_loader.cpp src/trigger.cpp src/utils.cpp src/vector.cpp src/war_map.cpp
		  src/wedding.cpp src/xmas_event.cpp src/version.cpp src/panama.cpp src/threeway_war.cpp src/map_location.cpp
		  src/BlueDragon.cpp src/BlueDragon_Binder.cpp src/DragonLair.cpp src/questlua_dragonlair.cpp
		  src/skill_power.cpp src/affect.cpp src/SpeedServer.cpp src/questlua_speedserver.cpp 
		  src/cipher.cpp src/ClientPackageCryptInfo.cpp 
		  src/buff_on_attributes.cpp src/dragon_soul_table.cpp src/DragonSoul.cpp
		  src/group_text_parse_tree.cpp src/char_dragonsoul.cpp src/questlua_dragonsoul.cpp
		  src/shop_manager.cpp src/shopEx.cpp src/item_manager_read_tables.cpp 
		  src/minilzo.c src/main.cpp src/switchbot.cpp src/world_boss.cpp src/discord_webhook.cpp src/survival_event.cpp
)

add_dependencies(game limit_time)
add_dependencies(game libthecore)
add_dependencies(game libgame)
add_dependencies(game libsql)
add_dependencies(game libpoly)

target_compile_options(game PRIVATE -g -Wall -O2 -pipe -fexceptions)

# Pas de warning pour les caract�res cor�ens
target_compile_options(game PRIVATE -Wno-invalid-source-encoding)

find_library(CRYPTOPP libcryptopp.a PATHS ../../Extern/lib)
find_library(DEVIL libIL.a PATHS ../../Extern/lib)
find_library(JASPER libjasper.a PATHS ../../Extern/lib)
find_library(JPEG libjpeg.a PATHS ../../Extern/lib)
find_library(PNG libpng.a PATHS ../../Extern/lib)
find_library(TIFF libtiff.a PATHS ../../Extern/lib)
find_library(LUA liblua.a PATHS ../../Extern/lib)
find_library(LUALIB liblualib.a PATHS ../../Extern/lib)
find_library(MYSQL libmysqlclient.so /usr/local/lib/mysql)
find_library(CURL libcurl.a PATHS ../../Extern/lib)
find_library(SSH2 libssh2.a PATHS /usr/local/lib)
find_library(ZLIB z PATHS /usr/lib /usr/local/lib)
find_library(NGHTTP2 nghttp2 PATHS /usr/local/lib)
find_library(SSL libssl.a PATHS /usr/local/lib)
find_library(CRYPTO libcrypto.a PATHS /usr/local/lib)
find_library(PSL libpsl.a PATHS /usr/local/lib)
find_library(GSSAPI libgssapi_krb5.a PATHS /usr/lib /usr/local/lib)
find_library(IDN2 libidn2.a PATHS /usr/local/lib)
find_library(UNISTRING libunistring.so PATHS /usr/local/lib)
# Ajout de libgssapi lors de la v�rification des biblioth�ques
find_library(GSSAPI_KRB5 gssapi_krb5 PATHS /usr/lib /usr/local/lib)
find_library(GSSAPI gssapi PATHS /usr/lib /usr/local/lib)
find_library(BROTLI_DEC brotlidec PATHS /usr/local/lib /usr/lib)
find_library(BROTLI_COMMON brotlicommon PATHS /usr/local/lib /usr/lib)


if (NOT BROTLI_DEC OR NOT BROTLI_COMMON)
    message(FATAL_ERROR "Brotli libraries not found. Install brotli.")
else()
    message(STATUS "Brotli found: ${BROTLI_DEC}, ${BROTLI_COMMON}")
endif()

# V�rifie si les biblioth�ques GSSAPI ont �t� trouv�es
if (GSSAPI_KRB5)
    message(STATUS "libgssapi_krb5 found at ${GSSAPI_KRB5}")
    target_link_libraries(game ${GSSAPI_KRB5})
elseif(GSSAPI)
    message(STATUS "libgssapi found at ${GSSAPI}")
    target_link_libraries(game ${GSSAPI})
else()
    message(FATAL_ERROR "libgssapi not found. Make sure it is installed.")
endif()
# V�rification des biblioth�ques critiques
foreach(lib CURL SSH2 ZLIB NGHTTP2 SSL CRYPTO PSL GSSAPI IDN2 UNISTRING)
    if (NOT ${lib})
        message(FATAL_ERROR "${lib} not found. Make sure it is installed.")
    else()
        message(STATUS "${lib} found at ${${lib}}")
    endif()
endforeach()

target_include_directories(game PUBLIC /usr/local/include)
target_include_directories(game PUBLIC ../../Extern/include)
target_include_directories(game PUBLIC ${PROJECT_BINARY_DIR})

target_link_libraries(game ${CRYPTOPP} ${DEVIL} ${JASPER} ${JPEG} ${PNG} ${TIFF})
target_link_libraries(game libthecore libgame libpoly libsql)
target_link_libraries(game ${LUA} ${LUALIB} ${MYSQL})
target_link_libraries(game -pthread -lmd)
target_link_libraries(game ${CURL} ${BROTLI_DEC} ${SSH2} ${ZLIB} ${NGHTTP2} ${SSL} ${CRYPTO} ${PSL} ${GSSAPI} ${IDN2} ${UNISTRING})