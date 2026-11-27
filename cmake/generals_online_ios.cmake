# Phase 3: GeneralsOnline sources for iOS (scaffolding).
# Full GameNetworkingSockets link is enabled when SAGE_IOS_GNS=ON and the
# prebuilt/ios GNS tree exists. Until then we compile the iOS glue only so
# the engine still links.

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
target_include_directories(z_generals PRIVATE "${_GO_INC_DIR}")
target_compile_definitions(z_generals PRIVATE SAGE_IOS_GENERALS_ONLINE=1)

if(SAGE_IOS_GNS)
  message(STATUS "SAGE_IOS_GNS=ON — ensure GameNetworkingSockets is in CMAKE_PREFIX_PATH")
  find_library(GNS_LIB GameNetworkingSockets)
  if(GNS_LIB)
    target_link_libraries(z_generals PRIVATE ${GNS_LIB})
    target_compile_definitions(z_generals PRIVATE SAGE_IOS_GNS=1)
  else()
    message(WARNING "GameNetworkingSockets not found — online transport disabled")
  endif()
endif()
