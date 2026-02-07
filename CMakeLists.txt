cmake_minimum_required(VERSION 3.14)

project(net_probe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(libhv CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

set(NET_PROBE_SOURCES
  src/config/ConfigLoader.cpp
  src/fetcher/DefaultUrlListFetcher.cpp
  src/log/Logger.cpp
  src/network/HttpClient.cpp
  src/parser/UrlListParser.cpp
  src/parser/RoutingConfigParser.cpp
  src/probe/GetProbeStrategy.cpp
  src/probe/PingProbeStrategy.cpp
  src/probe/SpeedProbe.cpp
  src/registry/FactoryRegistry.cpp
  src/sdk/NetProbeSdk.cpp
  src/timer/Timer.cpp
)

add_library(net_probe_sdk STATIC ${NET_PROBE_SOURCES})
target_include_directories(net_probe_sdk PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(net_probe_sdk PUBLIC
  nlohmann_json::nlohmann_json
  spdlog::spdlog
  hv_static
  OpenSSL::Crypto
)
if(UNIX AND NOT APPLE)
  target_link_libraries(net_probe_sdk PUBLIC pthread)
endif()

add_executable(net_probe main.cpp)
target_link_libraries(net_probe PRIVATE net_probe_sdk)

# 将示例配置复制到 build 目录，便于从 build 运行可执行文件
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config.example.json
  ${CMAKE_CURRENT_BINARY_DIR}/config.example.json COPYONLY)
