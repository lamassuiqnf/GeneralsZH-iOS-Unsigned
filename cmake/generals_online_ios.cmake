# Phase 3: GeneralsOnline sources for iOS.
# Full GameNetworkingSockets link is enabled when SAGE_IOS_GNS=ON and the
# prebuilt/ios GNS tree exists. Until then we compile the iOS glue (+ safe
# settings helpers) so the engine still links and the launcher can query status.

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

if(NOT EXISTS "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp")
  message(STATUS "GeneralsOnline iOS glue missing — skip")
  return()
endif()

# Always compile the iOS glue. Full client .cpp set requires GNS + Android-free paths.
target_sources(z_generals PRIVATE
  "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp"
)
target_include_directories(z_generals PRIVATE
  "${_GO_INC_DIR}"
  "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
)
target_compile_definitions(z_generals PRIVATE SAGE_IOS_GENERALS_ONLINE=1)

# Optional: compile GeneralsOnline_Settings.cpp when it has no hard Android deps.
# Kept OFF by default — Settings pulls NGMP headers that need the full client.
option(SAGE_IOS_GENERALS_ONLINE_SETTINGS "Compile GeneralsOnline_Settings.cpp on iOS" OFF)
if(SAGE_IOS_GENERALS_ONLINE_SETTINGS AND EXISTS "${_GO_SRC_DIR}/GeneralsOnline_Settings.cpp")
  target_sources(z_generals PRIVATE "${_GO_SRC_DIR}/GeneralsOnline_Settings.cpp")
endif()

if(SAGE_IOS_GNS)
  message(STATUS "SAGE_IOS_GNS=ON — looking for GameNetworkingSockets")
  # Prefer a prebuilt tree staged under deps/ios/GameNetworkingSockets
  set(_GNS_HINT "${CMAKE_SOURCE_DIR}/deps/ios/GameNetworkingSockets")
  find_library(GNS_LIB GameNetworkingSockets
    HINTS "${_GNS_HINT}/lib" "${CMAKE_PREFIX_PATH}"
  )
  if(GNS_LIB)
    target_link_libraries(z_generals PRIVATE ${GNS_LIB})
    target_include_directories(z_generals PRIVATE "${_GNS_HINT}/include")
    target_compile_definitions(z_generals PRIVATE SAGE_IOS_GNS=1)
    message(STATUS "Linked GameNetworkingSockets: ${GNS_LIB}")
  else()
    message(WARNING "GameNetworkingSockets not found — online transport disabled (glue only)")
  endif()
endif()

message(STATUS "GeneralsOnline iOS: glue ON; GNS option=${SAGE_IOS_GNS}")
