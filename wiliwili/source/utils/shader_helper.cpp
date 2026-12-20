//
// Created by fang on 2024/1/10.
//

#include <unistd.h>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <borealis/core/singleton.hpp>
#include <borealis/core/application.hpp>
#include <borealis/core/util.hpp>
#include <utility>
#include <pystring.h>
#include <cpr/filesystem.h>
#ifdef USE_LIBROMFS
#include <romfs/romfs.hpp>
#endif
#include "utils/config_helper.hpp"
#include "utils/shader_helper.hpp"
#include "view/mpv_core.hpp"

std::string ShaderProfile::getShaderString() {
#ifdef _WIN32
    std::string separator = ";";
#else
    std::string separator = ":";
#endif
    std::vector<std::string> res;
    res.reserve(shaders.size());
    for (auto& s : shaders) {
        res.emplace_back("~~/shaders/" + s);
    }
    return pystring::join(separator, res);
}

ShaderHelper::ShaderHelper() { this->load(); }

void ShaderHelper::setShaderPack(const ShaderPack& data) { this->pack = data; }

ShaderPack ShaderHelper::getShaderPack() { return this->pack; }

void ShaderHelper::setShader(size_t index, bool showHint) {
    MPVCore::instance().setShader(getProfileNameByIndex(index), getProfileShaderByIndex(index),
                                  getByProfileSettingByIndex(index), showHint);
}

void ShaderHelper::clearShader(bool showHint) { MPVCore::instance().clearShader(showHint); }

void ShaderHelper::setProfile(size_t sid, size_t profileIndex) {
    if (!isAvailable()) return;
    if (profileIndex >= pack.profiles.size()) return;
    for (auto& anime : pack.animeList) {
        if (anime.anime == sid) {
            // 修改已有配置
            anime.profile = pack.profiles[profileIndex].name;
            this->save();
            return;
        }
    }

    // 新配置
    pack.animeList.emplace_back(sid, pack.profiles[profileIndex].name);
    this->save();
}

void ShaderHelper::clearProfile(size_t sid) {
    if (!isAvailable()) return;
    auto iter = this->pack.animeList.end();
    for (auto i = this->pack.animeList.begin(); i != this->pack.animeList.end(); i++) {
        if (i->anime == sid) {
            iter = i;
            break;
        }
    }
    if (iter != this->pack.animeList.end()) {
        this->pack.animeList.erase(iter);
    }
    this->save();
}

std::string ShaderHelper::getProfileBySeason(size_t sid) {
    if (!isAvailable()) return "";
    for (auto& anime : pack.animeList) {
        if (anime.anime == sid) {
            return getProfileByName(anime.profile);
        }
    }
    return "";
}

std::string ShaderHelper::getProfileByName(const std::string& name) {
    if (!isAvailable()) return "";
    for (auto& profile : pack.profiles) {
        if (profile.name == name) {
            return profile.getShaderString();
        }
    }
    return "";
}

std::string ShaderHelper::getProfileNameByIndex(size_t index) {
    if (!isAvailable()) return "";
    if (index >= pack.profiles.size()) return "";
    return pack.profiles[index].name;
}

std::string ShaderHelper::getProfileShaderByIndex(size_t index) {
    if (!isAvailable()) return "";
    if (index >= pack.profiles.size()) return "";
    return pack.profiles[index].getShaderString();
}

std::vector<std::vector<std::string>> ShaderHelper::getByProfileSettingByIndex(size_t index) {
    if (!isAvailable()) return {};
    if (index >= pack.profiles.size()) return {};
    return pack.profiles[index].settings;
}

size_t ShaderHelper::getProfileIndexBySeason(size_t sid) {
    if (!isAvailable()) return -1;
    for (auto& anime : pack.animeList) {
        if (anime.anime == sid) {
            return getProfileIndexByName(anime.profile);
        }
    }
    return -1;
}

size_t ShaderHelper::getProfileIndexByName(const std::string& name) {
    if (!isAvailable()) return -1;
    size_t index = 0;
    for (auto& profile : pack.profiles) {
        if (profile.name == name) {
            return index;
        }
        index++;
    }
    return -1;
}

std::vector<std::string> ShaderHelper::getProfileList() {
    std::vector<std::string> list;
    for (auto& p : pack.profiles) {
        list.emplace_back(p.name);
    }
    return list;
}

[[nodiscard]] bool ShaderHelper::isAvailable() const { return !pack.profiles.empty(); }

void ShaderHelper::load() {
    const std::string path = ProgramConfig::instance().getConfigDir() + "/pack.json";

    std::ifstream readFile(path);
    if (readFile) {
        try {
            nlohmann::json content;
            readFile >> content;
            readFile.close();
            this->setShaderPack(content.get<ShaderPack>());
        } catch (const std::exception& e) {
            brls::Logger::error("ShaderHelper::load: {}", e.what());
            brls::Application::notify("Load custom shader pack failed\n" + std::string(e.what()));
        }
        brls::Logger::info("Load custom shader pack from: {}", path);
    } else {
        brls::Logger::warning("Cannot find custom shader pack, (Searched at: {})", path);
    }
}

void ShaderHelper::save() {
    const std::string path = ProgramConfig::instance().getConfigDir() + "/pack.json";
    // fs is defined in cpr/cpr.h
#ifndef IOS
    cpr::fs::create_directories(ProgramConfig::instance().getConfigDir());
#endif
    nlohmann::json content(pack);
    std::ofstream writeFile(path);
    if (!writeFile) {
        brls::Logger::error("Cannot write shader pack to: {}", path);
        return;
    }
    writeFile << content.dump(2);
    writeFile.close();
    brls::Logger::info("Write shader pack to: {}", path);
}

std::string ShaderHelper::joinShaders(const std::vector<std::string>& lists) {
#ifdef _WIN32
    const std::string separator = ";";
#else
    const std::string separator = ":";
#endif
    std::vector<std::string> nonEmpty;
    for (const auto& item : lists) {
        if (!item.empty()) nonEmpty.push_back(item);
    }
    return pystring::join(separator, nonEmpty);
}

std::string ShaderHelper::getBuiltinSuperResolutionShaders(SuperResolutionType type) {
    std::vector<std::string> names;
    switch (type) {
        case SuperResolutionType::DISABLE:
            return "";
        case SuperResolutionType::EFFICIENCY:
            names = {
                "Anime4K_Clamp_Highlights.glsl",
                "Anime4K_Restore_CNN_M.glsl",
                "Anime4K_Restore_CNN_S.glsl",
                "Anime4K_Upscale_CNN_x2_M.glsl",
                "Anime4K_AutoDownscalePre_x2.glsl",
                "Anime4K_AutoDownscalePre_x4.glsl",
                "Anime4K_Upscale_CNN_x2_S.glsl",
            };
            break;
        case SuperResolutionType::QUALITY:
            names = {
                "Anime4K_Clamp_Highlights.glsl",
                "Anime4K_Restore_CNN_VL.glsl",
                "Anime4K_Upscale_CNN_x2_VL.glsl",
                "Anime4K_AutoDownscalePre_x2.glsl",
                "Anime4K_AutoDownscalePre_x4.glsl",
                "Anime4K_Upscale_CNN_x2_M.glsl",
            };
            break;
        case SuperResolutionType::FSRCNNX:
            names = {"FSRCNNX_x2_8-0-4-1.glsl"};
            break;
        case SuperResolutionType::CAS:
            names = {"CAS-scaled.glsl"};
            break;
        case SuperResolutionType::FSR:
            names = {"FSR.glsl"};
            break;
    }

    const std::string outDir = ProgramConfig::instance().getConfigDir() + "/builtin_shaders";
#ifndef IOS
    try {
        cpr::fs::create_directories(outDir);
    } catch (const std::exception& e) {
        brls::Logger::error("ShaderHelper: failed to create {}: {}", outDir, e.what());
        return "";
    }
#endif

    std::vector<std::string> mpvPaths;
    mpvPaths.reserve(names.size());
    for (const auto& name : names) {
        std::string data;
#ifdef USE_LIBROMFS
        try {
            auto res = romfs::get("mpv_shaders/" + name);
            data.assign(reinterpret_cast<const char*>(res.string().data()), res.size());
        } catch (const std::exception& e) {
            brls::Logger::error("ShaderHelper: missing romfs shader {}: {}", name, e.what());
            continue;
        }
#else
        std::string srcPath = std::string(BRLS_RESOURCES) + "mpv_shaders/" + name;
        std::ifstream src(srcPath, std::ios::binary);
        if (!src) {
            brls::Logger::error("ShaderHelper: cannot read shader {}", srcPath);
            continue;
        }
        data.assign((std::istreambuf_iterator<char>(src)), std::istreambuf_iterator<char>());
#endif
        if (data.empty()) {
            brls::Logger::error("ShaderHelper: shader {} is empty", name);
            continue;
        }

        const std::string dstPath = outDir + "/" + name;
        bool needWrite            = true;
        {
            std::ifstream check(dstPath, std::ios::binary | std::ios::ate);
            if (check && static_cast<size_t>(check.tellg()) == data.size()) {
                needWrite = false;
            }
        }
        if (needWrite) {
            std::ofstream dst(dstPath, std::ios::binary | std::ios::trunc);
            if (!dst) {
                brls::Logger::error("ShaderHelper: cannot write shader {}", dstPath);
                continue;
            }
            dst.write(data.data(), static_cast<std::streamsize>(data.size()));
            dst.close();
            if (!dst) {
                brls::Logger::error("ShaderHelper: failed writing shader {}", dstPath);
                continue;
            }
            brls::Logger::info("ShaderHelper: extracted builtin shader {}", dstPath);
        }
        mpvPaths.emplace_back("~~/builtin_shaders/" + name);
    }

    return joinShaders(mpvPaths);
}

std::string ShaderHelper::getBuiltinSuperResolutionShaders(const std::string& mode) {
    return getBuiltinSuperResolutionShaders(srFromName(mode).value_or(SuperResolutionType::FSR));
}
