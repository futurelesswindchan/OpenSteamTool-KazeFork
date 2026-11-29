#pragma once
#include <string>

namespace RemoteToml {

    struct Request {
        std::string channel;    // "pattern" or "ipc"
        std::string component;  // "steamclient" or "steamui"
        std::string dllPath;
    };

    struct Result {
        bool        ok        = false;
        bool        fromCache = false;
        std::string body;
        std::string sha256;
    };

    // Use the exact SHA cache immediately; refresh it in the background for the next launch.
    // Without a usable cache, fetch synchronously so hooks can still be installed.
    Result Fetch(const Request& request);

} // namespace RemoteToml
