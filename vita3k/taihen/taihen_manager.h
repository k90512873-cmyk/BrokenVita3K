#pragma once

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

namespace brokenvita::taihen {

struct PluginFlags {
    bool kubridge_enabled = false;   // Для Android-портов (GTA, Bully, Cuphead и др.)
    bool repatch_enabled = false;    // Для модов, русификаторов и патчей (ux0:rePatch)
    bool fdfix_enabled = false;      // Фикс утечки файловых дескрипторов в портах
    bool nonpdrm_enabled = false;    // Обход лицензий / дампов
    bool syscall6_enabled = false;   // Снятие ограничений прошивки (0syscall6)
    std::vector<std::string> suprx_plugins; // Пользовательские .suprx плагины (VitaGrafix, читы)
};

class TaihenManager {
public:
    static TaihenManager& instance() {
        static TaihenManager inst;
        return inst;
    }

    // Сканирует ur0:tai/config.txt и ux0:tai/config.txt для текущей игры
    void load_config(const std::filesystem::path& pref_path, const std::string& title_id) {
        flags_ = PluginFlags{}; // Сброс перед загрузкой

        std::vector<std::filesystem::path> configs = {
            pref_path / "ux0/tai/config.txt",
            pref_path / "ur0/tai/config.txt"
        };

        bool config_found = false;
        for (const auto& cfg_path : configs) {
            if (std::filesystem::exists(cfg_path)) {
                parse_file(cfg_path, title_id);
                config_found = true;
                break; // Приоритет у ux0:tai/config.txt, как на реальной PS Vita
            }
        }

        // Режим BrokenVita3K "Всё сразу": если конфига нет, авто-детектим порты и моды!
        if (!config_found) {
            auto_detect_mods(pref_path, title_id);
        }
    }

    // Резолвит путь для rePatch (подмена файлов из ux0:rePatch/<TITLE_ID>/)
    std::filesystem::path resolve_repatch_path(const std::filesystem::path& pref_path,
                                               const std::string& title_id,
                                               const std::string& relative_file) const {
        if (!flags_.repatch_enabled || title_id.empty()) {
            return {};
        }
        auto mod_file = pref_path / "ux0/rePatch" / title_id / relative_file;
        if (std::filesystem::exists(mod_file)) {
            return mod_file;
        }
        return {};
    }

    const PluginFlags& flags() const { return flags_; }

private:
    PluginFlags flags_;

    static std::string trim(const std::string& s) {
        auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    static std::string to_lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }

    void parse_file(const std::filesystem::path& cfg_path, const std::string& title_id) {
        std::ifstream file(cfg_path);
        std::string line;
        std::string current_section = "";

        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            if (line[0] == '*') {
                current_section = line.substr(1);
                continue;
            }

            // Проверяем, подходит ли секция (*KERNEL, *ALL, *main или *<TITLE_ID>)
            bool is_active_section = (current_section == "KERNEL" ||
                                      current_section == "ALL" ||
                                      current_section == "main" ||
                                      current_section == title_id);
            if (!is_active_section) continue;

            std::string lower_line = to_lower(line);
            if (lower_line.find("kubridge.skprx") != std::string::npos) flags_.kubridge_enabled = true;
            if (lower_line.find("repatch.skprx") != std::string::npos) flags_.repatch_enabled = true;
            if (lower_line.find("fd_fix.skprx") != std::string::npos) flags_.fdfix_enabled = true;
            if (lower_line.find("nonpdrm.skprx") != std::string::npos) flags_.nonpdrm_enabled = true;
            if (lower_line.find("0syscall6.skprx") != std::string::npos) flags_.syscall6_enabled = true;

            if (lower_line.ends_with(".suprx")) {
                flags_.suprx_plugins.push_back(line);
            }
        }
    }

    void auto_detect_mods(const std::filesystem::path& pref_path, const std::string& title_id) {
        // Если есть папка ux0:rePatch/<TITLE_ID>, включаем rePatch автоматически
        if (!title_id.empty() && std::filesystem::exists(pref_path / "ux0/rePatch" / title_id)) {
            flags_.repatch_enabled = true;
        }
        // По умолчанию в BrokenVita3K включаем совместимость с портами
        flags_.kubridge_enabled = true;
        flags_.fdfix_enabled = true;
        flags_.nonpdrm_enabled = true;
        flags_.syscall6_enabled = true;
    }
};

} // namespace brokenvita::taihen
