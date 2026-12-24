#pragma once
#include <string>
#include <cstdio>
#include <memory>
#include <array>

const std::string CURRENT_VERSION = "v1.0";
const std::string PROXY_URL = "http://10.86.68.2:3128";
const std::string GITHUB_API = "https://api.github.com/repos/David378-id/gro5-v1/releases/latest";

// Stahne nejnovejsi tag verze z GitHub API pres proxy
inline std::string CheckForUpdates() {
    std::string cmd = "curl -s --max-time 4 -x " + PROXY_URL + " " + GITHUB_API +
                      " | grep '\"tag_name\":' | sed -E 's/.*\"([^\"]+)\".*/\\1/'";

    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "Chyba kontroly";

    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }

    // Odstrani konec radku
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }

    if (result.empty()) return "Aktualni (zadny release)";
    if (result == CURRENT_VERSION) return "Mas nejnovejsi verzi (" + CURRENT_VERSION + ")";
    return "Nova verze dostupna: " + result;
}
