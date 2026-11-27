# GeneralsOnline for iOS.
# Glue always compiles. Optional GNS + curl-backed client when available.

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

target_sources(z_generals PRIVATE
  "${_GO_SRC_DIR}/GeneralsOnline_iOSGlue.cpp"
)
target_include_directories(z_generals PRIVATE
  "${_GO_INC_DIR}"
  "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
)
target_compile_definitions(z_generals PRIVATE
  SAGE_IOS_GENERALS_ONLINE=1
  # Unblock Online UI paths that check platform readiness
  SAGE_IOS_ONLINE_HTTP=1
)

# Prefer curl from vcpkg (arm64-ios) for HTTP client pieces when present.
find_package(CURL QUIET)
if(CURL_FOUND)
  target_link_libraries(z_generals PRIVATE CURL::libcurl)
  target_compile_definitions(z_generals PRIVATE SAGE_IOS_ONLINE_CURL=1)
  message(STATUS "GeneralsOnline iOS: libcurl found — HTTP enabled")
else()
  message(STATUS "GeneralsOnline iOS: libcurl not found — glue-only HTTP flag")
endif()

if(SAGE_IOS_GNS)
  message(STATUS "SAGE_IOS_GNS=ON — looking for GameNetworkingSockets")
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
    message(WARNING "GameNetworkingSockets not found — mesh transport pending")
  endif()
endif()

message(STATUS "GeneralsOnline iOS: glue ON; GNS option=${SAGE_IOS_GNS}")
