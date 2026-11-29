#include "RemoteToml.h"
#include "OSTPlatform/include/Http.h"
#include "Utils/Config/Config.h"
#include "Utils/Logging/Log.h"
#include "Utils/SteamMetadata/SteamDiagnostics.h"

#include <windows.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace RemoteToml {
namespace {
    namespace fs = std::filesystem;

    constexpr const char* kKazeGithubTemplate =
        "https://raw.githubusercontent.com/futurelesswindchan/OpenSteamTool-KazeFork-metadata/"
        "{channel}/{component}/{sha256}.toml";
    constexpr const char* kKazeJsdelivrTemplate =
        "https://cdn.jsdelivr.net/gh/futurelesswindchan/OpenSteamTool-KazeFork-metadata@"
        "{channel}/{component}/{sha256}.toml";
    constexpr const char* kUpstreamGithubTemplate =
        "https://raw.githubusercontent.com/OpenSteam001/steam-monitor/"
        "{channel}/{component}/{sha256}.toml";
    constexpr const char* kUpstreamJsdelivrTemplate =
        "https://cdn.jsdelivr.net/gh/OpenSteam001/steam-monitor@"
        "{channel}/{component}/{sha256}.toml";

    struct SourceUrl {
        std::string urlTemplate;
        // A 404 means only this source lacks the SHA; skip its other mirrors.
        unsigned source;
    };

    static bool HasPlaceholder(std::string_view text, std::string_view placeholder)
    {
        return text.find(placeholder) != std::string_view::npos;
    }

    static bool IsValidTemplate(std::string_view urlTemplate)
    {
        return HasPlaceholder(urlTemplate, "{channel}") &&
               HasPlaceholder(urlTemplate, "{component}") &&
               HasPlaceholder(urlTemplate, "{sha256}");
    }

    static void ReplaceAll(std::string& text, std::string_view from, std::string_view to)
    {
        size_t pos = 0;
        while ((pos = text.find(from, pos)) != std::string::npos) {
            text.replace(pos, from.size(), to);
            pos += to.size();
        }
    }

    static std::string ExpandTemplate(std::string urlTemplate,
                                      const Request& request, std::string_view sha256)
    {
        ReplaceAll(urlTemplate, "{channel}", request.channel);
        ReplaceAll(urlTemplate, "{component}", request.component);
        ReplaceAll(urlTemplate, "{sha256}", sha256);
        return urlTemplate;
    }

    static std::vector<SourceUrl> BuildUrlTemplates()
    {
        const std::string remoteUrlTemplate = Config::GetRemoteUrlTemplate();
        if (remoteUrlTemplate.empty()) {
            return {
                { kKazeGithubTemplate, 0 }, { kKazeJsdelivrTemplate, 0 },
                { kUpstreamGithubTemplate, 1 }, { kUpstreamJsdelivrTemplate, 1 }
            };
        }

        if (!IsValidTemplate(remoteUrlTemplate)) {
            LOG_WARN("RemoteToml: remote.url_template must contain "
                     "{channel}, {component}, and {sha256}; remote fetch disabled");
            return {};
        }
        return { { remoteUrlTemplate, 0 } };
    }

    static std::string ReadCache(const fs::path& cachePath)
    {
        std::ifstream ifs(cachePath, std::ios::binary);
        if (!ifs) return {};
        return { std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>() };
    }

    static bool IsUsableToml(const std::string& body)
    {
        if (body.empty()) return false;
        try {
            return !toml::parse(body).empty();
        } catch (const toml::parse_error&) {
            return false;
        }
    }

    static bool WriteCache(const fs::path& cachePath, const std::string& body)
    {
        std::error_code ec;
        fs::create_directories(cachePath.parent_path(), ec);
        if (ec) return false;

        // A unique temporary file prevents a worker interrupted on process exit
        // from truncating the last known good cache entry.
        wchar_t tempName[MAX_PATH];
        if (!GetTempFileNameW(cachePath.parent_path().c_str(), L"ost", 0, tempName))
            return false;
        const fs::path tempPath(tempName);
        bool written = false;
        {
            std::ofstream ofs(tempPath, std::ios::binary | std::ios::trunc);
            if (ofs) {
                ofs.write(body.data(), static_cast<std::streamsize>(body.size()));
                ofs.close();
                written = ofs.good();
            }
        }
        if (!written) {
            fs::remove(tempPath, ec);
            return false;
        }
        if (!MoveFileExW(tempPath.c_str(), cachePath.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            fs::remove(tempPath, ec);
            return false;
        }
        return true;
    }

    struct DownloadResult {
        std::string body;
        std::string lastUrl;
        uint32_t status = 0;
    };

    static DownloadResult Download(const Request& request, const std::string& sha256,
                                   const std::vector<SourceUrl>& urlTemplates)
    {
        DownloadResult result;
        for (size_t i = 0; i < urlTemplates.size(); ++i) {
            const auto& sourceUrl = urlTemplates[i];
            result.lastUrl = ExpandTemplate(sourceUrl.urlTemplate, request, sha256);
            LOG_INFO("RemoteToml({}/{}): downloading {}",
                     request.channel, request.component, result.lastUrl);
            auto http = OSTPlatform::Http::Execute(L"GET", result.lastUrl.c_str(),
                                                    nullptr, 0, nullptr);
            result.status = http.status;
            if (http.ok && http.status == 200 && IsUsableToml(http.body)) {
                result.body = std::move(http.body);
                break;
            }
            if (http.ok && http.status == 200) {
                LOG_WARN("RemoteToml({}/{}): source returned invalid TOML: {}",
                         request.channel, request.component, result.lastUrl);
            }
            if (http.ok && http.status == 404) {
                LOG_WARN("RemoteToml({}/{}): source has no such file (HTTP 404): {}",
                         request.channel, request.component, result.lastUrl);
                // Mirrors for this source serve the same content. A different
                // source can still have this SHA (e.g. old Steam builds).
                while (i + 1 < urlTemplates.size() &&
                       urlTemplates[i + 1].source == sourceUrl.source) {
                    ++i;
                }
            } else if (i + 1 < urlTemplates.size()) {
                LOG_WARN("RemoteToml({}/{}): mirror failed ({} ok={} HTTP={}), trying next source URL",
                         request.channel, request.component, result.lastUrl, http.ok, http.status);
            }
        }
        return result;
    }
} // namespace

Result Fetch(const Request& request)
{
    Result out;
    const auto hashStart = std::chrono::steady_clock::now();
    out.sha256 = SteamDiagnostics::Sha256Of(request.dllPath);
    const auto hashMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - hashStart).count();
    if (out.sha256.empty()) {
        LOG_WARN("RemoteToml({}/{}): Sha256OfFile failed for {} ({} ms)",
                 request.channel, request.component, request.dllPath, hashMs);
        return out;
    }
    LOG_INFO("RemoteToml({}/{}): sha256 = {} ({} ms)",
             request.channel, request.component, out.sha256, hashMs);

    const fs::path cachePath = fs::path(request.dllPath).parent_path() /
        "opensteamtool" / request.channel / request.component / (out.sha256 + ".toml");
    const std::string cachePathText = cachePath.string();
    // Resolve config on the caller thread, before launching detached work.
    const std::vector<SourceUrl> urlTemplates = BuildUrlTemplates();

    std::string cached = ReadCache(cachePath);
    if (IsUsableToml(cached)) {
        out.body = cached;
        out.ok = true;
        out.fromCache = true;
        LOG_INFO("RemoteToml({}/{}): using local cache {}",
                 request.channel, request.component, cachePathText);
        if (!urlTemplates.empty()) {
            // All worker inputs are owned copies; no Config or loader access.
            std::thread([request, sha256 = out.sha256, cachePath,
                         cached = std::move(cached), urlTemplates]() {
                auto remote = Download(request, sha256, urlTemplates);
                if (!IsUsableToml(remote.body)) {
                    LOG_INFO("RemoteToml({}/{}): background refresh failed (last URL {} HTTP {})",
                             request.channel, request.component,
                             remote.lastUrl.empty() ? "<none>" : remote.lastUrl, remote.status);
                } else if (remote.body == cached) {
                    LOG_INFO("RemoteToml({}/{}): background refresh unchanged",
                             request.channel, request.component);
                } else if (WriteCache(cachePath, remote.body)) {
                    LOG_INFO("RemoteToml({}/{}): background refresh updated {} (next launch)",
                             request.channel, request.component, cachePath.string());
                } else {
                    LOG_WARN("RemoteToml({}/{}): background refresh failed to write {}",
                             request.channel, request.component, cachePath.string());
                }
            }).detach();
        }
        return out;
    }
    if (!cached.empty()) {
        LOG_WARN("RemoteToml({}/{}): invalid cache {}, trying remote",
                 request.channel, request.component, cachePathText);
    }

    // Without a usable cache, the hooks still require a synchronous download.
    auto remote = Download(request, out.sha256, urlTemplates);
    if (IsUsableToml(remote.body)) {
        if (WriteCache(cachePath, remote.body)) {
            LOG_INFO("RemoteToml({}/{}): cached to {}",
                     request.channel, request.component, cachePathText);
        } else {
            LOG_WARN("RemoteToml({}/{}): could not cache {}",
                     request.channel, request.component, cachePathText);
        }
        out.body = std::move(remote.body);
        out.ok = true;
        return out;
    }
    LOG_WARN("RemoteToml({}/{}): no source available (last URL: {} HTTP {})",
             request.channel, request.component,
             remote.lastUrl.empty() ? "<none>" : remote.lastUrl, remote.status);
    return out;
}

} // namespace RemoteToml
