cmake_minimum_required(VERSION 3.10)

project("Metin2 Server")

set(METIN2_PATH /usr/home/metin2)

add_subdirectory(libthecore ${PROJECT_SOURCE_DIR}/libthecore/build)
add_subdirectory(libgame ${PROJECT_SOURCE_DIR}/libgame/build)
add_subdirectory(libsql ${PROJECT_SOURCE_DIR}/libsql/build)
add_subdirectory(libpoly ${PROJECT_SOURCE_DIR}/libpoly/build)

add_subdirectory(game ${PROJECT_SOURCE_DIR}/game/build)
add_subdirectory(db ${PROJECT_SOURCE_DIR}/db/build)
add_subdirectory(qc ${PROJECT_SOURCE_DIR}/qc/build)
add_custom_target(server)
add_dependencies(server game)
add_dependencies(server db)
add_dependencies(server qc)

add_custom_target(move cp ../db/build/db ${METIN2_PATH}/db/db && cp ../game/build/game ${METIN2_PATH}/share/game && cp ../qc/build/qc ${METIN2_PATH}/share/locale/france/quest)
add_custom_target(stop COMMAND cd ${METIN2_PATH} && ./close.sh)
add_custom_target(start COMMAND cd ${METIN2_PATH} && ./start.sh force)
add_custom_target(quest COMMAND cd ${METIN2_PATH} && ./quest.sh)
add_custom_target(clear COMMAND cd ${METIN2_PATH} && ./clear.sh)

add_custom_target(restart COMMAND make stop && sleep 1 && make move && make clear && make quest && make start)