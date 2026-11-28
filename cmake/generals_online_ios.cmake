# GeneralsOnline for iOS.
# Full HTTP/auth/lobby client is compiled when SAGE_IOS_GENERALS_ONLINE_FULL=ON
# (device-code Safari login linked into lobby). Default ON for store parity.

option(SAGE_IOS_GENERALS_ONLINE "Compile GeneralsOnline glue for iOS" ON)
option(SAGE_IOS_GENERALS_ONLINE_FULL "Compile full GeneralsOnline HTTP/lobby client" ON)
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

if(NOT EXISTS "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp")
  message(STATUS "GeneralsOnline iOS glue missing — skip")
  return()
endif()

if(NOT TARGET z_generals)
  message(WARNING "z_generals missing — GeneralsOnline iOS skipped")
  return()
endif()

# Lightweight Online handoff / OpenSignInURL (always).
target_sources(z_generals PRIVATE
  "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp"
)
target_include_directories(z_generals PRIVATE
  "${_GO_INC_DIR}"
  "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
)
target_compile_definitions(z_generals PRIVATE
  SAGE_IOS_GENERALS_ONLINE=1
  SAGE_IOS_ONLINE_HTTP=1
)

if(SAGE_IOS_GENERALS_ONLINE_FULL AND TARGET z_gameengine)
  set(_GO_SRCS
    "${_GO_SRC_DIR}/GeneralsOnline_AndroidGlue.cpp"
    "${_GO_SRC_DIR}/GeneralsOnline_iOSLauncherAuth.cpp"
    "${_GO_SRC_DIR}/GeneralsOnline_iOSStubs.cpp"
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
  )
  target_sources(z_gameengine PRIVATE ${_GO_SRCS})
  target_include_directories(z_gameengine PUBLIC
    "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
    "${_GO_INC_DIR}"
  )
  target_compile_definitions(z_gameengine PUBLIC
    GENERALS_ONLINE
    SAGE_IOS_GENERALS_ONLINE_FULL=1
    # 30 Hz GeneralsOnline client (matches GENERALS_ONLINE_CLIENT_ID gen_online_30hz).
    GENERALS_ONLINE_HIGH_FPS_LIMIT=30
    GENERALS_ONLINE_HIGH_FPS_FRAME_MULTIPLIER=1
  )
  # iOSGlue must not define TryStartGeneralsOnline when FULL provides it.
  target_compile_definitions(z_generals PRIVATE SAGE_IOS_GENERALS_ONLINE_FULL=1)
  # iOSLauncher.cpp calls GeneralsOnline_iOS_* from the FULL client.
  target_include_directories(z_generals PRIVATE
    "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
  )

  find_package(CURL CONFIG REQUIRED)
  target_link_libraries(z_gameengine PUBLIC CURL::libcurl)
  target_compile_definitions(z_gameengine PUBLIC SAGE_IOS_ONLINE_CURL=1)

  # Auth + MainMenu Help/Online open Safari via SDL_OpenURL.
  if(TARGET SDL3::SDL3)
    target_link_libraries(z_gameengine PUBLIC SDL3::SDL3)
  elseif(TARGET SDL3::SDL3-shared)
    target_link_libraries(z_gameengine PUBLIC SDL3::SDL3-shared)
  endif()

  message(STATUS "GeneralsOnline iOS: FULL client ON (curl + device-code login)")
else()
  message(STATUS "GeneralsOnline iOS: glue + EA-DNS bypass (FULL client OFF)")
endif()

if(SAGE_IOS_GNS)
  message(STATUS "SAGE_IOS_GNS=ON — looking for GameNetworkingSockets")
  set(_GNS_HINT "${CMAKE_SOURCE_DIR}/deps/ios/GameNetworkingSockets")
  find_library(GNS_LIB GameNetworkingSockets
    HINTS "${_GNS_HINT}/lib" "${CMAKE_PREFIX_PATH}"
  )
  if(GNS_LIB AND TARGET z_generals)
    target_link_libraries(z_generals PRIVATE ${GNS_LIB})
    target_include_directories(z_generals PRIVATE "${_GNS_HINT}/include")
    target_compile_definitions(z_generals PRIVATE SAGE_IOS_GNS=1)
  else()
    message(WARNING "GameNetworkingSockets not found — mesh transport pending")
  endif()
endif()
