<div align="center">
  <img src="docs/logo-animated.svg" width="180" alt="OpenSteamTool logo">

  <h1>OpenSteamTool-KazeFork</h1>

  <p>
    <strong>Open-Source Steam Unlock Tool</strong>
  </p>

  <p>
    <img src="https://img.shields.io/badge/C%2B%2B-20%2B-2ea44f?logo=cplusplus&logoColor=white" alt="C++ 20+">
    <img src="https://img.shields.io/badge/CMake-3.20%2B-2ea44f?logo=cmake&logoColor=white" alt="CMake 3.20+">
    <img src="https://img.shields.io/badge/Windows-only-d73a49?logo=windows&logoColor=white" alt="Windows only">
    <a href="https://deepwiki.com/OpenSteam001/OpenSteamTool">
      <img src="https://deepwiki.com/badge.svg" alt="Ask DeepWiki">
    </a>
  </p>

  <p>
    <a href="README.md">
      <img src="https://flagcdn.com/w40/us.png" width="22" alt="United States flag">
      English
    </a>
    &nbsp;|&nbsp;
    <a href="README_ES.md">
      <img src="https://flagcdn.com/w40/es.png" width="22" alt="Spain flag">
      Español
    </a>
    &nbsp;|&nbsp;
    <a href="README_ZH.md">
      <img src="https://flagcdn.com/w40/cn.png" width="22" alt="China flag">
      中文
    </a>
  </p>
</div>

## 🌸 和风兔盒一起，继续维护这份小小的工具

你好呀，欢迎来到 **OpenSteamTool-KazeFork**！这是风风为 [风兔盒（KAZEUSA）](https://github.com/futurelesswindchan/DLCtool0fwindchan) 用户维护的 OpenSteamTool 分支 awa。

感谢 [OpenSteamTool 上游项目](https://github.com/OpenSteam001/OpenSteamTool) 与社区开发者提供的基础。咱们围绕风兔盒的使用场景，逐步维护 Steam 兼容修复与[签名元数据](https://github.com/futurelesswindchan/OpenSteamTool-KazeFork-metadata)。下方保留上游功能与开发参考；各项能力的实际验证范围请以本分支发布说明为准。

👉 **[下载 kaze.1](https://github.com/futurelesswindchan/OpenSteamTool-KazeFork/releases/tag/kaze.1)** · **[中文使用与技术说明](README_ZH.md)** · **[风兔盒 v2.1.0](https://github.com/futurelesswindchan/DLCtool0fwindchan/releases/tag/v2.1.0)**

### 📦 两个项目，怎样配合？

- **风兔盒**：获取、管理与部署 Lua 清单和 manifest。v2.1.0 起会将包内 manifest 写入 Steam 的 `depotcache`，再部署 Lua。
- **KazeFork**：负责 Steam 侧的兼容与加载；由用户手动安装、更新。
- **元数据仓库**：提供与 Steam DLL SHA-256 对应的签名及 IPC 数据。有有效缓存时立即加载，远程刷新在后台进行，下次启动生效。

### 🚀 开始使用

完全退出 Steam，备份原有 DLL 后，从发布页下载 Release ZIP，将同一包内的 `dwmapi.dll`、`xinput1_4.dll`、`OpenSteamTool.dll` 一起放进 Steam 根目录。保留现有配置与缓存，再通过风兔盒管理 DLC；需要日志排查时使用 Debug 包。

> [!NOTE]
> `kaze.1` 实测环境为 Windows x64、Steam stable build `1794536281`。其他构建的兼容性需要匹配元数据与后续验证。DLC 包含在本体内时已验证可即时热重载；独立 Depot DLC 还需要对应版本的有效 manifest，可能需要重启 Steam。正式 ZIP 与风兔盒 v2.1.0 的独立 Depot 下载联调尚未补测，详见发布说明。

### 💬 反馈与维护范围

Steam 兼容与加载问题请到 [KazeFork Issues](https://github.com/futurelesswindchan/OpenSteamTool-KazeFork/issues)，附上版本、Steam BuildID、复现步骤和 Debug 日志。风兔盒的界面、清单获取与部署问题请到[风兔盒 Issues](https://github.com/futurelesswindchan/DLCtool0fwindchan/issues)。本分支围绕风兔盒用户维护，其余上游能力会按实际需求逐项评估。

---

## Upstream feature reference

The following sections retain the upstream feature and development reference. For KazeFork support and tested compatibility, use the release notes and introduction above.

## Feature

### Core Unlocks
- Unlock an unlimited number of unowned games.
- Unlock all DLCs for unowned games.
- Support auto load depot decryption keys from Lua config.
- Support auto manifest download via `opensteamtool` / `steamrun` / `wudrm` upstream APIs, or a custom Lua endpoint (see [Manifest via Lua](#manifest-via-lua)). KazeFork defaults to `none`, which sends no request, because the built-in upstreams are currently unavailable; place manifests in `<Steam>/depotcache` instead.
- Support downloading protected games or DLCs that require an access token.
- Support binding manifest to prevent specific games from being updated.

### Hot Reload
- Adding, modifying, deleting, or overwriting `.lua` files in any watched directory automatically triggers a reload. No restart, no offline/online toggle needed.

### Injection
- Add optional game-process library injection through `[inject]` in `opensteamtool.toml`.
- Configure `enabled`, `library_x64`, and `library_x86`; the injected library must match the target process architecture.`library_x64` and `library_x86` may be absolute paths, or relative paths resolved from the Steam root directory.

### Family Sharing and Remote Play
- Bypass Steam Family Sharing restrictions for games that have been added to the library with `addappid` in Lua. All accounts in the Steam Family that participate in sharing must use OpenSteamTool for this to work.

### Compatible with games protected by Denuvo and SteamStub
- SteamStub-only games do not require configuring `AppTicket`. OpenSteamTool can reuse Steam's local ConfigStore ticket and forge the requested AppId through a SteamDRMP off-by-four ticket parsing vulnerability, without injecting into the game process.
- Denuvo-protected games still require explicit ticket data. OpenSteamTool stores `AppTicket` and `ETicket` through the platform credential store.
- Use `setAppTicket(appid, "hex")` and `setETicket(appid, "hex")` in Lua config to write these values to the platform credential store automatically.
- Denuvo verification has a 30-minute validity window. After this window expires, authorization may fail with Denuvo error code `88500005`; refresh the ticket data before retrying.
- AppTicket priority: explicit tickets have the highest priority, including tickets configured by `setAppTicket` and existing cached `AppTicket` credential values. If no explicit AppTicket is available, OpenSteamTool falls back to the forged local ConfigStore ticket path.
- SteamID priority: read cached `SteamID` first; if missing, parse from explicit `AppTicket`. On Windows, the credential store backend currently uses `HKCU\Software\Valve\Steam\Apps\<AppId>`. The Linux backend is not implemented yet.

#### Extracting tickets with `extract_tickets`

The `extract_tickets` tool dumps the `AppTicket` and `ETicket` hex strings you need for `setAppTicket` / `setETicket`. Run it on a machine where Steam is running and logged into an account that **owns** the target game.

1. Build the tools (see [Build](#build)); the binary lands in `build/tools/Release/extract_tickets.exe`.
2. Run it with the target AppId (or run it with no argument and type the AppId when prompted):
   ```powershell
   extract_tickets.exe 1361510
   ```
3. It reads the Steam install path from the registry, loads `steamclient64.dll`, and writes everything into an `<appid>/` folder next to the executable:
   - `appticket.bin` — raw app ownership ticket (binary)
   - `eticket.bin` — raw encrypted app ticket (binary)
   - `tickets.txt` — plain-text summary with the hex strings:
     ```
     appid:1361510
     appticket(184 bytes):14000000...
     eticket(143 bytes):...
     ```
   A ticket that could not be obtained is reported as `appticket:null` / `eticket:null`.
4. Paste the hex strings from `tickets.txt` into your Lua config:
   ```lua
   setAppTicket(1361510, "14000000...")
   setETicket(1361510, "...")
   ```

> **Note:** Tickets are only valid when extracted from an account that **genuinely owns** the game.

### Stats and Achievements
- Enable stats and achievements for unowned games.
- Uses `setStat(appid, "steamid")` to configure which SteamID's achievement data to pull.
- If no `setStat` is configured for an app, OpenSteamTool queries `https://stats.opensteamtool.com/{appid}` when `[stats] enable_api = true`. KazeFork turns this off by default, because each query sends the AppID to a third-party service that is currently unavailable.
- Priority: `setStat` > stats API when enabled and valid > hardcoded preset SteamID `76561198028121353`.

### Online Fix
- Add `-onlinefix` to the Steam launch parameters to enable 480-based online play in games that use lobby matchmaking. The current limitation is that only one such game can run at a time.To revert, simply remove -onlinefix from the launch parameters — online play returns to normal on the next launch.

## Future
- Steam Cloud synchronization support.(This is a huge project)

## Usage
1. Run `build.bat` from the project root to build the project.
2. Copy generated `dwmapi.dll`, `xinput1_4.dll` and `OpenSteamTool.dll` to the Steam root directory.
3. Create Lua directory (for example `C:\steam\config\lua`) and place Lua scripts there. The DLL will automatically load and execute them.
4. Lua example:
```lua
addappid(1361510) -- unlock game with appid 1361510

addappid(1361511, 0,"5954562e7f5260400040a818bc29b60b335bb690066ff767e20d145a3b6b4af0") -- unlock game with appid 1361511 depotKey is "5954562e7f5260400040a818bc29b60b335bb690066ff767e20d145a3b6b4af0" 

addtoken(1361510,"2764735786934684318") -- add access token ("2764735786934684318") for game with appid 1361510 
-- No Longer Supported:
--pinApp(1361510) -- pin game with appid 1361510 to prevent it from being updated

setManifestid(1361511,"5656605350306673283") -- pin depotid:1361511 manifest_gid:5656605350306673283, size defaults to 0
setManifestid(1361511,"5656605350306673283", 12345678) -- same but with explicit size

setAppTicket(1361510,"0100000000000000...") -- write AppTicket to the credential store; on Windows: HKCU\Software\Valve\Steam\Apps\1361510\AppTicket

setETicket(1361510,"0100000000000000...") -- write ETicket to the credential store; on Windows: HKCU\Software\Valve\Steam\Apps\1361510\ETicket

setStat(1361510, "76561197960287930") -- use the specified SteamID's achievement data for appid 1361510
-- If not configured, the stats API is used when enabled; otherwise default SteamID 76561198028121353 is used.
```

All function names are **case-insensitive**. `setAppTicket`, `setappticket`, `SetAppticket`, `SETAPPTICKET` etc. are all equivalent. The same applies to every registered function (`addAppId`, `AddToken`, `SETManifestid`, etc.).

### Configuration (optional)

Rename `opensteamtool.example.toml` to `opensteamtool.toml` and place it in the Steam root directory (next to `steam.exe`).
If no config file is found, built-in defaults are used — no auto-creation.
The file is watched while Steam is running; valid changes are hot-reloaded without restarting Steam.

```toml
[log]
# Debug build only.  Level: trace, debug, info, warn, error
level = "info"

[manifest]
# Upstream API for depot manifest request codes.  Options: "none", "opensteamtool", "steamrun", "wudrm"
# KazeFork default is "none" (no request is sent).
url = "none"

# HTTP timeouts for manifest requests (milliseconds)
timeout_resolve_ms = 5000
timeout_connect_ms = 5000
timeout_send_ms    = 10000
timeout_recv_ms    = 10000

[stats]
# Query https://stats.opensteamtool.com/{appid} when no Lua setStat override exists.
# Priority: setStat > stats API > hardcoded preset SteamID.
# Off by default in KazeFork; set to true to opt in.
enable_api = false

# Additional Lua config directories (optional).
# Files are loaded after the default <Steam>/config/lua folder.
# The default folder is always loaded last so user files take priority.
[lua]
paths = []

[inject]
# Optional library injection into game processes.
# The injected library must match the target process architecture.
enabled = false
# library_x64 = "OpenSteamTool.GameHook.x64.dll"
# library_x86 = "OpenSteamTool.GameHook.x86.dll"

# Optional metadata mirror. See "Steam version compatibility" below.
[remote]
# url_template = "https://your.server/{channel}/{component}/{sha256}.toml"
```

### Manifest via Lua

Two manifest code functions are supported:

#### `fetch_manifest_code(gid)`

Basic function that receives only the manifest GID.

#### `fetch_manifest_code_ex(app_id, depot_id, gid)` *(recommended)*

Extended function that receives `app_id`, `depot_id`, and `gid`. Allows constructing API endpoints that require app identification.

The C++ runtime provides two Lua helpers:

| Function | Signature | Returns |
|----------|-----------|---------|
| `http_get`  | `http_get(url [, headers])`       | `body, status_code` |
| `http_post` | `http_post(url, body [, headers])` | `body, status_code` |

`headers` is an optional table: `{["Key"]="Value", ...}`.

### Steam version compatibility

OpenSteamTool computes the SHA-256 of `steamclient64.dll` and `steamui.dll` on disk at launch. KazeFork publishes metadata for tested Steam builds in [`futurelesswindchan/OpenSteamTool-KazeFork-metadata`](https://github.com/futurelesswindchan/OpenSteamTool-KazeFork-metadata), on the `pattern` and `ipc` branches. Older builds can use the upstream [`OpenSteam001/steam-monitor`](https://github.com/OpenSteam001/steam-monitor) tracker.

Lookup order (every launch):

1. **Local cache** — `<Steam>\opensteamtool\<channel>\<component>\<sha256>.toml`. A nonempty, parseable TOML for the exact DLL SHA is used immediately; it does not wait for network access.
2. **KazeFork metadata** — GitHub raw first, then jsDelivr if the request fails (timeout, connection error, 5xx).
3. **Upstream tracker** — GitHub raw first, then jsDelivr for older Steam builds absent from KazeFork metadata.

Each source's mirrors serve the same content: HTTP 404 skips the remaining mirrors **of that source** and tries the next source. With a valid local cache, this lookup runs in the background; without one, Steam initialization waits for a valid file or for all sources to fail.

Remote refreshes replace the cached file only if a nonempty, parseable TOML differs from it. A running Steam session keeps the signatures it loaded at startup; a corrected cache takes effect on the next launch. Without a usable cache, the initial download still blocks initialization until a matching file is fetched or all sources fail.

An **HTTP 404** means that source has no file for this SHA. The lookup continues with the next source; if none has a valid file and no cache exists, a one-shot popup shows the unmatched DLL name, SHA-256 and cache path. Only hooks tied to that DLL are disabled.

You can drop a pattern TOML into the cache directory manually; name it `<sha256>.toml`. It will be used on the next launch if it parses successfully.

> When a valid cache exists, outbound HTTPS requests run in background threads and cannot delay signature loading. Without a valid cache, Steam initialization waits for the remote lookup.

#### Using a different mirror

For most users, the built-in KazeFork and upstream sources are enough. To use a private mirror or intranet server, configure a full URL template. A custom mirror replaces all built-in remote sources; the local cache is still loaded first.

The template must include `{channel}`, `{component}`, and `{sha256}`. Channels currently used are `pattern` and `ipc`.

```toml
[remote]
url_template = "https://your.server/{channel}/{component}/{sha256}.toml"
# url_template = "https://raw.githubusercontent.com/futurelesswindchan/OpenSteamTool-KazeFork-metadata/{channel}/{component}/{sha256}.toml"
```

### Debug logging

Debug builds write per-module log files under `<Steam>/opensteamtool/`:

| File | Source | Content |
|------|--------|---------|
| `main.log`          | General | Init, config loading, Lua parsing, utilities |
| `ipc.log`           | `LOG_IPC_*` | IPC commands, InterfaceCall dispatch, spoofing |
| `netpacket.log`     | `LOG_NETPACKET_*` | Network packet send/recv, eMsg dispatch |
| `manifest.log`      | `LOG_MANIFEST_*` | Manifest download, `fetch_manifest_code`, manifest binding |
| `decryptionkey.log` | `LOG_DECRYPTIONKEY_*` | Depot decryption key injection |
| `keyvalue.log`      | `LOG_KEYVALUE_*` | KeyValues patching (manifest binding) |
| `misc.log`          | `LOG_MISC_*` | Engine pointer capture, AppId hints |
| `achievement.log`   | `LOG_ACHIEVEMENT_*` | UserStats requests/responses, steamid spoofing |
| `pics.log`          | `LOG_PICS_*` | PICS access token injection |
| `package.log`       | `LOG_PACKAGE_*` | Package injection, FileWatcher events |
| `onlinefix.log`     | `LOG_ONLINEFIX_*` | Online fix (480 AppId spoofing) |
| `richpresence.log`  | `LOG_RICHPRESENCE_*` | Rich Presence packet construction and injection |
| `steamui.log`       | `LOG_STEAMUI_*` | SteamUI hook diagnostics |
| `pipe.log`          | `LOG_PIPE_*` | Pipe handshakes, process inspection, Denuvo authorization, library injection |
| `platform.log`      | `LOG_PLATFORM_*` | Platform helper diagnostics, including remote-process operations |

The log level is controlled by `[log] level` in `opensteamtool.toml`.

## Build

### Requirements
- Windows 10/11
- CMake 3.20+
- Visual Studio 2022 with MSVC (x64 toolchain)

### Runtime requirements
- Outbound HTTPS access to `raw.githubusercontent.com` on first launch after a Steam update (see [Steam version compatibility](#steam-version-compatibility)). Cached afterwards.

### Quick build
```powershell
build.bat
```

### Output
- Debug: `build/Debug/OpenSteamTool.dll`, `build/Debug/dwmapi.dll`, `build/Debug/xinput1_4.dll`
- Release: `build/Release/OpenSteamTool.dll`, `build/Release/dwmapi.dll`, `build/Release/xinput1_4.dll`

## Disclaimer
This project is provided for research and educational purposes only. You are responsible for complying with local laws, platform terms of service, and software licenses.
