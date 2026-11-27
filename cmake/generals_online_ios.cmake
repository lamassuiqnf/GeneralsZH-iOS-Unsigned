# GeneralsOnline for iOS — HTTP/auth/lobby client (playgenerals.online).
# P2P match transport (GameNetworkingSockets) stays optional via SAGE_IOS_GNS.

option(SAGE_IOS_GENERALS_ONLINE "Compile GeneralsOnline client sources for iOS" ON)
option(SAGE_IOS_GNS "Link GameNetworkingSockets for iOS GeneralsOnline" OFF)

if(NOT APPLE)
  return()
endif()
if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
  return()
endif()
if(NOT SAGE_IOS_GENERALS_ONLINE)
  return()
endif()

set(_GO_SRC_DIR "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Source/GameNetwork/GeneralsOnline")
set(_GO_INC_DIR "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include/GameNetwork/GeneralsOnline")

if(NOT EXISTS "${_GO_SRC_DIR}/GeneralsOnline_AndroidGlue.cpp")
  message(STATUS "GeneralsOnline sources missing — skip")
  return()
endif()

if(NOT TARGET z_gameengine)
  message(WARNING "z_gameengine missing — GeneralsOnline iOS skipped")
  return()
endif()

# Lobby/HTTP client (no P2P unless SAGE_IOS_GNS).
set(_GO_SRCS
  "${_GO_SRC_DIR}/GeneralsOnline_AndroidGlue.cpp"
  "${_GO_SRC_DIR}/GeneralsOnline_Settings.cpp"
  "${_GO_SRC_DIR}/HTTP/HTTPManager.cpp"
  "${_GO_SRC_DIR}/HTTP/HTTPRequest.cpp"
  "${_GO_SRC_DIR}/NGMPGame.cpp"
  "${_GO_SRC_DIR}/NGMP_Helpers.cpp"
  "${_GO_SRC_DIR}/NetworkBitstream.cpp"
  "${_GO_SRC_DIR}/OnlineServices_Auth.cpp"
  "${_GO_SRC_DIR}/OnlineServices_Init.cpp"
  "${_GO_SRC_DIR}/OnlineServices_LobbyInterface.cpp"
  "${_GO_SRC_DIR}/OnlineServices_MatchmakingInterface.cpp"
  "${_GO_SRC_DIR}/OnlineServices_RoomsInterface.cpp"
  "${_GO_SRC_DIR}/OnlineServices_SocialInterface.cpp"
  "${_GO_SRC_DIR}/OnlineServices_StatsInterface.cpp"
  "${_GO_SRC_DIR}/PluginInterfaces.cpp"
  "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp"
)

target_sources(z_gameengine PRIVATE ${_GO_SRCS})
target_include_directories(z_gameengine PUBLIC
  "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
  "${_GO_INC_DIR}"
)
target_compile_definitions(z_gameengine PUBLIC
  GENERALS_ONLINE
  SAGE_IOS_GENERALS_ONLINE=1
  SAGE_IOS_ONLINE_HTTP=1
)

find_package(CURL QUIET)
if(CURL_FOUND)
  target_link_libraries(z_gameengine PUBLIC CURL::libcurl)
  target_compile_definitions(z_gameengine PUBLIC SAGE_IOS_ONLINE_CURL=1)
  message(STATUS "GeneralsOnline iOS: libcurl linked")
else()
  message(WARNING "GeneralsOnline iOS: libcurl not found — HTTP will fail at runtime")
endif()

if(SAGE_IOS_GNS)
  set(GENERALS_ONLINE_ENABLE_P2P_TRANSPORT ON CACHE BOOL "" FORCE)
  set(_GNS_HINT "${CMAKE_SOURCE_DIR}/deps/ios/GameNetworkingSockets")
  find_library(GNS_LIB GameNetworkingSockets
    HINTS "${_GNS_HINT}/lib" "${CMAKE_PREFIX_PATH}"
  )
  if(GNS_LIB)
    target_sources(z_gameengine PRIVATE
      "${_GO_SRC_DIR}/NetworkMesh.cpp"
      "${_GO_SRC_DIR}/NextGenTransport.cpp"
    )
    target_link_libraries(z_gameengine PUBLIC ${GNS_LIB})
    target_include_directories(z_gameengine PUBLIC "${_GNS_HINT}/include")
    target_compile_definitions(z_gameengine PUBLIC
      SAGE_IOS_GNS=1
      GENERALS_ONLINE_ENABLE_P2P_TRANSPORT=1
    )
    message(STATUS "GeneralsOnline iOS: GameNetworkingSockets linked")
  else()
    message(WARNING "SAGE_IOS_GNS=ON but GameNetworkingSockets not found")
  endif()
endif()

# Keep a status symbol on the final executable as well.
if(TARGET z_generals)
  target_compile_definitions(z_generals PRIVATE SAGE_IOS_GENERALS_ONLINE=1)
endif()

message(STATUS "GeneralsOnline iOS: client ON; GNS=${SAGE_IOS_GNS}")
