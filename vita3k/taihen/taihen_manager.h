#pragma once

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace brokenvita::taihen {

struct PluginFlags {
    bool kubridge_enabled = true;
    bool repatch_enabled = true;
    bool fdfix_enabled = true;
    bool nonpdrm_enabled = true;
    bool syscall6_enabled = true;
    std::vector<std::string> suprx_plugins;
};

class TaihenManager {
public:
    static TaihenManager &instance() {
        static TaihenManager inst;
        return inst;
    }

    void load_config(const std::filesystem::path &vita_fs_path, const std::string &title_id) {
        flags_ = PluginFlags{};
        std::vector<std::filesystem::path> configs = {
            vita_fs_path / "ux0/tai/config.txt",
            vita_fs_path / "ur0/tai/config.txt"
        };

        for (const auto &cfg : configs) {
            if (std::filesystem::exists(cfg)) {
                parse_file(cfg, title_id);
                break;
            }
        }
    }

    std::filesystem::path resolve_repatch(const std::filesystem::path &vita_fs_path,
                                          const std::string &title_id,
                                          const std::string &rel_app_path) const {
        if (!flags_.repatch_enabled || title_id.empty())
            return {};
        const std::string prefix = "app/" + title_id + "/";
        if (rel_app_path.rfind(prefix, 0) == 0) {
            auto sub = rel_app_path.substr(prefix.size());
            auto candidate = vita_fs_path / "ux0/rePatch" / title_id / sub;
            if (std::filesystem::exists(candidate))
                return candidate;
        }
        return {};
    }

    // HLE-реализация kuKernelCpuUnrestrictedMemcpy из kubridge.skprx для патчинга .so в памяти
    static int ku_unrestricted_memcpy(void *dst, const void *src, size_t len) {
        if (!dst || !src)
            return -1;
        std::memcpy(dst, src, len);
        return 0;
    }

    // HLE-эмуляция модели консоли для kubridge (0x10000 = PCH-1000 OLED, 0x20000 = PCH-2000 Slim)
    static int ku_get_model() {
        return 0x10000;
    }

    const PluginFlags &flags() const { return flags_; }

private:
    PluginFlags flags_;

    static std::string trim(const std::string &s) {
        auto a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        auto b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    void parse_file(const std::filesystem::path &cfg, const std::string &title_id) {
        std::ifstream f(cfg);
        std::string line, sec;
        while (std::getline(f, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            if (line[0] == '*') {
                sec = line.substr(1);
                continue;
            }
            if (sec != "KERNEL" && sec != "ALL" && sec != "main" && sec != title_id) continue;

            std::string low = line;
            std::transform(low.begin(), low.end(), low.begin(), ::tolower);
            if (low.ends_with(".suprx")) {
                flags_.suprx_plugins.push_back(line);
            }
        }
    }
};

} // namespace brokenvita::taihen
