# 网络探针 SDK (net_probe)

用于 CDN 资源测速：从多个 URL 中选出当前最快的地址，支持按类型（category）获取最优链接。

**License**: [MIT](LICENSE)

## 需求概要

- 启动时从配置文件读取：URL 类别、每类默认 URL、超时、测速间隔、拉取 URL 列表的地址与重试等。
- 后台任务：从配置的地址拉取 URL 列表并解析 → 定时对各类别测速并排序（快在前）→ 若某类全部超时则重新拉取列表。
- 用户接口：按类型取最优 URL，可排除指定 URL（例如当前不想用的那个）。

## 技术栈

- C++17，RAII，错误码，驼峰命名，高内聚低耦合
- 网络：libhv
- 日志：spdlog
- 配置：JSON 文件

## 构建

依赖通过 vcpkg 提供，**必须**安装带 SSL 的 libhv（否则会出现 “Please recompile WITH_SSL”，拉取列表和测速均会失败）：

```bash
vcpkg install nlohmann-json spdlog libhv[ssl] openssl
```

若之前装过不带 ssl 的 libhv，需先移除再装带 ssl 的版本：

```bash
vcpkg remove libhv
vcpkg install libhv[ssl]
```

若使用本机 vcpkg（如 CLion 的 `~/.vcpkg-clion/vcpkg`），CMake 会自动选用该工具链，无需传参：

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

或显式指定工具链：

```bash
cmake .. -DCMAKE_TOOLCHAIN_FILE=$HOME/.vcpkg-clion/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build .
```

## 配置与业务约定

- **拉取 URL 列表**：请求 `urlListFetch.url`（示例：`https://www.xx.com`），响应格式为 `{ "pools": [ { "type": "vod_domain"|"live_domain", "items": [ { "host": "https://...", "priority": 10 } ] } ] }`。
- **测速方式**：对每个 host 请求 `host + probePath`（默认 `/_/ping`），以请求耗时作为延迟排序，返回给用户的是原始 host。
- `probeIntervalSeconds`：测速任务间隔（秒）
- `probePath`：全局测速路径，默认 `/_/ping`
- `urlListFetch`：拉取列表的 URL、重试次数、超时；可选 **signSecretKey**；可选 **fetcher** / **parser**：实现类型名（见下）
- `urlCategories`：每类的 `type`、`defaultUrls`、`timeoutMs`；可选 **probePath**；可选 **strategy**：测速策略名（如 `"ping"`、`"get"`）

**按配置选择实现（工厂注册）**：`urlListFetch.fetcher`（默认 `"default"`）、`urlListFetch.parser`（默认 `"routing-config"`）、每类 `strategy`（默认 `"ping"`）。内置类型：fetcher `default`；parser `routing-config`；strategy `ping`（按 path 测速）、`get`（对完整 URL 做 GET）。自定义类型需在 `start()` 前通过 `FactoryRegistry::getDefault().register*()` 注册。

默认：**DefaultUrlListFetcher**（HTTP GET + 可选 sign）→ **RoutingConfigParser**（pools JSON）→ **PingProbeStrategy**（按 path 测速）。获取/解析方式、每类测速方式也可通过 API 替换（见下）。

## 使用示例

```cpp
#include "log/Logger.h"
#include "sdk/NetProbeSdk.h"

net_probe::Logger::init("net_probe", spdlog::level::info);
net_probe::NetProbeSdk sdk;
if (sdk.start("config.json") != net_probe::ErrorCode::kOk) return 1;

// 获取该类型下当前最优 URL（不排除任何地址）
std::string best = sdk.getBestUrl("static", "");

// 获取最优 URL，但排除用户不想要的地址（该 URL 会进入降级列表，本周期内优先返回其他节点）
best = sdk.getBestUrl("api", "https://api-a.example.com");

sdk.stop();
```

## 扩展点：获取/解析 URL 与按类型测速

**1. 获取 URL 列表的方式可替换**

- 接口：`IUrlListFetcher::fetch(body)`，负责把“原始内容”写入 `body`（来源任意：HTTP、文件、gRPC 等）。
- 默认：`DefaultUrlListFetcher`，按配置对 `urlListFetch.url` 做 HTTP GET，支持 `signSecretKey` 追加 `?expires=&sign=`。
- 替换：`sdk.setUrlListFetcher(std::make_unique<MyFetcher>(...));`（在 `start()` 前调用）。

**2. 解析 URL 列表的方式可替换**

- 接口：`IUrlListParser::parse(body, out)`，把 `body` 解析成 `ParsedUrlList`（category → url 列表）。
- 默认：`RoutingConfigParser`，解析 `pools[].type`、`pools[].items[].host` 等 JSON。
- 替换：`sdk.setUrlListParser(std::make_unique<MyParser>());`

**3. 每种类型的测速方式可替换**

- 接口：`IProbeStrategy::probe(urls, timeoutMs, results)`，对一批 URL 测速并填 `results`（含 latencyMs）。
- 默认：按 category 使用 `PingProbeStrategy`，测速路径来自配置（全局 `probePath` 或该类型的 `probePath`）。
- 替换：`sdk.setProbeStrategyFactory(...)`；或配置里为每类指定 **strategy** 名（如 `"ping"`、`"get"`），通过 `FactoryRegistry::getDefault().registerStrategy("my_strategy", ...)` 注册后即可在配置中使用。

**4. 配置 + 工厂注册**

- `FactoryRegistry::getDefault()` 提供内置 `default` fetcher、`routing-config` parser、`ping` / `get` strategy。
- 自定义实现可在 `sdk.start()` 前注册：`FactoryRegistry::getDefault().registerFetcher("my_fetcher", ...)`、`registerParser(...)`、`registerStrategy(...)`，配置中填写对应名称即可生效。

## 模块与目录

- **配置**：`ConfigLoader` 从 JSON 加载。
- **获取列表**：`IUrlListFetcher` + `DefaultUrlListFetcher`。
- **解析列表**：`IUrlListParser` + `RoutingConfigParser` / `JsonUrlListParser`。
- **测速**：`SpeedProbe` + `IProbeStrategy`（如 `PingProbeStrategy`、`GetProbeStrategy`），按 category 选策略。
- **工厂注册**：`FactoryRegistry`，按配置名创建 fetcher/parser/strategy。
- **网络**：`HttpClient`（libhv 封装）。
- **定时器**：`Timer`；**日志**：`Logger`（spdlog）。

```
src/
  common/       # 错误码
  config/       # 配置
  fetcher/      # IUrlListFetcher、DefaultUrlListFetcher
  log/          # 日志
  network/      # HttpClient
  parser/       # IUrlListParser、RoutingConfigParser、JsonUrlListParser
  probe/        # IProbeStrategy、SpeedProbe、PingProbeStrategy、GetProbeStrategy
  registry/     # FactoryRegistry（按名称创建 fetcher/parser/strategy）
  sdk/          # NetProbeSdk
  timer/        # 定时器
```

## 许可证与依赖

- 本仓库采用 [MIT 许可证](LICENSE)。  
- 依赖及各自许可证：nlohmann_json (MIT)、spdlog (MIT)、libhv (BSD)、OpenSSL (OpenSSL/SSLeay)。使用 vcpkg 安装时请以 vcpkg 及各包声明为准。
