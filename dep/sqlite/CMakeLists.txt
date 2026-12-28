# This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
#
# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.


# The bot event log's store (src/server/game/Bots/BotEventLog.cpp): one connection, owned by its
# writer thread, so the multi-thread mode is enough.
add_library(sqlite STATIC)

target_sources(sqlite
  PRIVATE
    sqlite3.c)

target_sources(sqlite
  PUBLIC
    FILE_SET HEADERS
    FILES
      sqlite3.h)

target_compile_definitions(sqlite
  PRIVATE
    SQLITE_THREADSAFE=2
    SQLITE_DQS=0
    SQLITE_DEFAULT_WAL_SYNCHRONOUS=1
    # No count of the memory in use: each allocation would take one mutex for it, and nothing reads it.
    SQLITE_DEFAULT_MEMSTATUS=0
    SQLITE_OMIT_LOAD_EXTENSION
    SQLITE_OMIT_DEPRECATED)

target_link_libraries(sqlite
  PRIVATE
    trinity-dependency-interface
    threads
    ${CMAKE_DL_LIBS})

set_target_properties(sqlite
  PROPERTIES
    FOLDER
      "dep")
