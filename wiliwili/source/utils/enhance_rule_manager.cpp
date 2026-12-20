#include "utils/enhance_rule_manager.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/core/logger.hpp>
#ifdef USE_LIBROMFS
#include <romfs/romfs.hpp>
#endif

#include "utils/config_helper.hpp"

using namespace brls::literals;

namespace {

std::string asciiLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string trimAndLower(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return asciiLower(s.substr(start, end - start));
}

bool containsInt(const std::vector<int>& vec, int val) {
    return std::find(vec.begin(), vec.end(), val) != vec.end();
}

std::vector<int> parseIntList(const nlohmann::json& j, const char* key) {
    std::vector<int> out;
    auto it = j.find(key);
    if (it == j.end() || !it->is_array()) return out;
    for (const auto& item : *it) {
        if (item.is_number_integer()) {
            out.push_back(item.get<int>());
        } else if (item.is_number()) {
            out.push_back(static_cast<int>(item.get<double>()));
        }
    }
    return out;
}

std::vector<std::string> parseStringListLower(const nlohmann::json& j, const char* key) {
    std::vector<std::string> out;
    auto it = j.find(key);
    if (it == j.end() || !it->is_array()) return out;
    for (const auto& item : *it) {
        if (item.is_string()) {
            std::string v = trimAndLower(item.get<std::string>());
            if (!v.empty()) out.push_back(std::move(v));
        }
    }
    return out;
}

EnhanceMatchRule parseMatchRule(const nlohmann::json& j) {
    EnhanceMatchRule rule;
    if (!j.is_object()) return rule;
    if (auto it = j.find("isLive"); it != j.end() && it->is_boolean()) {
        rule.isLive = it->get<bool>();
    }
    rule.pgcTypes          = parseIntList(j, "pgcTypes");
    rule.tids              = parseIntList(j, "tids");
    rule.tnameKeywords     = parseStringListLower(j, "tnameKeywords");
    rule.liveParentAreaIds = parseIntList(j, "liveParentAreaIds");
    rule.liveAreaIds       = parseIntList(j, "liveAreaIds");
    return rule;
}

}  // namespace

std::vector<SuperResolutionType> srAllTypes() {
    return {
        SuperResolutionType::DISABLE,
        SuperResolutionType::EFFICIENCY,
        SuperResolutionType::QUALITY,
        SuperResolutionType::FSRCNNX,
        SuperResolutionType::CAS,
        SuperResolutionType::FSR,
    };
}

std::string srToName(SuperResolutionType type) {
    switch (type) {
        case SuperResolutionType::EFFICIENCY:
            return "efficiency";
        case SuperResolutionType::QUALITY:
            return "quality";
        case SuperResolutionType::FSRCNNX:
            return "fsrcnnx";
        case SuperResolutionType::CAS:
            return "cas";
        case SuperResolutionType::FSR:
            return "fsr";
        case SuperResolutionType::DISABLE:
        default:
            return "disable";
    }
}

std::optional<SuperResolutionType> srFromName(const std::string& name) {
    if (name == "disable") return SuperResolutionType::DISABLE;
    if (name == "efficiency" || name == "anime4k") return SuperResolutionType::EFFICIENCY;
    if (name == "quality") return SuperResolutionType::QUALITY;
    if (name == "fsrcnnx") return SuperResolutionType::FSRCNNX;
    if (name == "cas") return SuperResolutionType::CAS;
    if (name == "fsr") return SuperResolutionType::FSR;
    return std::nullopt;
}

std::string srLabel(SuperResolutionType type) {
    switch (type) {
        case SuperResolutionType::EFFICIENCY:
            return "wiliwili/player/setting/enhance/sr_efficiency"_i18n;
        case SuperResolutionType::QUALITY:
            return "wiliwili/player/setting/enhance/sr_quality"_i18n;
        case SuperResolutionType::FSRCNNX:
            return "wiliwili/player/setting/enhance/sr_fsrcnnx"_i18n;
        case SuperResolutionType::CAS:
            return "wiliwili/player/setting/enhance/sr_cas"_i18n;
        case SuperResolutionType::FSR:
            return "wiliwili/player/setting/enhance/sr_fsr"_i18n;
        case SuperResolutionType::DISABLE:
        default:
            return "wiliwili/player/setting/enhance/off"_i18n;
    }
}

std::string srCompactLabel(SuperResolutionType type) {
    switch (type) {
        case SuperResolutionType::EFFICIENCY:
            return "wiliwili/player/setting/enhance/sr_compact_efficiency"_i18n;
        case SuperResolutionType::QUALITY:
            return "wiliwili/player/setting/enhance/sr_compact_quality"_i18n;
        case SuperResolutionType::FSRCNNX:
            return "FSRCNNX";
        case SuperResolutionType::CAS:
            return "CAS";
        case SuperResolutionType::FSR:
            return "FSR";
        case SuperResolutionType::DISABLE:
        default:
            return "wiliwili/player/setting/enhance/off"_i18n;
    }
}

std::string srShortTag(SuperResolutionType type) {
    switch (type) {
        case SuperResolutionType::EFFICIENCY:
            return "A4K";
        case SuperResolutionType::QUALITY:
            return "A4K+";
        case SuperResolutionType::FSRCNNX:
            return "X2";
        case SuperResolutionType::CAS:
            return "CAS";
        case SuperResolutionType::FSR:
            return "FSR";
        case SuperResolutionType::DISABLE:
        default:
            return "";
    }
}

std::vector<FrameInterpolationType> interpAllTypes() {
    return {
        FrameInterpolationType::DISABLE,
        FrameInterpolationType::OVERSAMPLE,
        FrameInterpolationType::LINEAR,
        FrameInterpolationType::CATMULL_ROM,
        FrameInterpolationType::MITCHELL,
    };
}

std::string interpToName(FrameInterpolationType type) {
    switch (type) {
        case FrameInterpolationType::OVERSAMPLE:
            return "oversample";
        case FrameInterpolationType::LINEAR:
            return "linear";
        case FrameInterpolationType::CATMULL_ROM:
            return "catmull_rom";
        case FrameInterpolationType::MITCHELL:
            return "mitchell";
        case FrameInterpolationType::DISABLE:
        default:
            return "disable";
    }
}

std::optional<FrameInterpolationType> interpFromName(const std::string& name) {
    if (name == "disable") return FrameInterpolationType::DISABLE;
    if (name == "oversample") return FrameInterpolationType::OVERSAMPLE;
    if (name == "linear") return FrameInterpolationType::LINEAR;
    if (name == "catmull_rom" || name == "catmullRom") return FrameInterpolationType::CATMULL_ROM;
    if (name == "mitchell" || name == "bicubic") return FrameInterpolationType::MITCHELL;
    return std::nullopt;
}

std::string interpToTscale(FrameInterpolationType type) {
    switch (type) {
        case FrameInterpolationType::OVERSAMPLE:
            return "oversample";
        case FrameInterpolationType::LINEAR:
            return "linear";
        case FrameInterpolationType::CATMULL_ROM:
            return "catmull_rom";
        case FrameInterpolationType::MITCHELL:
            return "mitchell";
        case FrameInterpolationType::DISABLE:
        default:
            return "";
    }
}

std::string interpLabel(FrameInterpolationType type) {
    switch (type) {
        case FrameInterpolationType::OVERSAMPLE:
            return "wiliwili/player/setting/enhance/interp_oversample"_i18n;
        case FrameInterpolationType::LINEAR:
            return "wiliwili/player/setting/enhance/interp_linear"_i18n;
        case FrameInterpolationType::CATMULL_ROM:
            return "wiliwili/player/setting/enhance/interp_catmull_rom"_i18n;
        case FrameInterpolationType::MITCHELL:
            return "wiliwili/player/setting/enhance/interp_mitchell"_i18n;
        case FrameInterpolationType::DISABLE:
        default:
            return "wiliwili/player/setting/enhance/off"_i18n;
    }
}

std::string interpCompactLabel(FrameInterpolationType type) {
    switch (type) {
        case FrameInterpolationType::OVERSAMPLE:
            return "oversample";
        case FrameInterpolationType::LINEAR:
            return "linear";
        case FrameInterpolationType::CATMULL_ROM:
            return "catmull_rom";
        case FrameInterpolationType::MITCHELL:
            return "mitchell";
        case FrameInterpolationType::DISABLE:
        default:
            return "wiliwili/player/setting/enhance/off"_i18n;
    }
}

std::string EnhanceRuleManager::getCustomRulesFilePath() {
    return ProgramConfig::instance().getConfigDir() + "/enhance_rules.json";
}

void EnhanceRuleManager::ensureLoaded() {
    if (loaded_) return;

    // 1. Custom override file in user config directory
    const std::string customPath = getCustomRulesFilePath();
    {
        std::ifstream customFile(customPath);
        if (customFile) {
            std::string raw((std::istreambuf_iterator<char>(customFile)), std::istreambuf_iterator<char>());
            if (loadFromJsonString(raw, true)) {
                brls::Logger::info("EnhanceRuleManager: loaded custom rules ({} categories) from {}",
                                   config_.categories.size(), customPath);
                return;
            }
            brls::Logger::warning("EnhanceRuleManager: failed parsing custom rules {}, falling back to built-in",
                                  customPath);
        }
    }

    // 2. Built-in default rules
    std::string raw;
#ifdef USE_LIBROMFS
    try {
        auto res = romfs::get("enhance/enhance_rules.json");
        raw.assign(reinterpret_cast<const char*>(res.string().data()), res.size());
    } catch (const std::exception& e) {
        brls::Logger::error("EnhanceRuleManager: missing romfs enhance/enhance_rules.json: {}", e.what());
    }
#else
    const std::string builtinPath = std::string(BRLS_RESOURCES) + "enhance/enhance_rules.json";
    std::ifstream builtinFile(builtinPath);
    if (builtinFile) {
        raw.assign((std::istreambuf_iterator<char>(builtinFile)), std::istreambuf_iterator<char>());
    } else {
        brls::Logger::error("EnhanceRuleManager: cannot open built-in rules {}", builtinPath);
    }
#endif

    if (!raw.empty() && loadFromJsonString(raw, false)) {
        brls::Logger::info("EnhanceRuleManager: loaded built-in rules ({} categories)", config_.categories.size());
    } else {
        loaded_            = true;
        isUsingCustomFile_ = false;
    }
}

void EnhanceRuleManager::reload() {
    loaded_ = false;
    ensureLoaded();
}

bool EnhanceRuleManager::loadFromJsonString(const std::string& jsonStr, bool isCustomFile) {
    try {
        auto decoded = nlohmann::json::parse(jsonStr);
        if (!decoded.is_object()) return false;

        EnhanceRulesConfig next;
        if (auto it = decoded.find("version"); it != decoded.end() && it->is_number()) {
            next.version = it->get<int>();
        }
        if (auto it = decoded.find("categories"); it != decoded.end() && it->is_array()) {
            for (const auto& item : *it) {
                if (!item.is_object()) continue;
                auto idIt = item.find("id");
                if (idIt == item.end() || !idIt->is_string()) continue;

                EnhanceRuleCategory cat;
                cat.id = idIt->get<std::string>();
                if (auto labelIt = item.find("label"); labelIt != item.end() && labelIt->is_string()) {
                    cat.label = labelIt->get<std::string>();
                } else {
                    cat.label = cat.id;
                }
                if (auto srIt = item.find("defaultSuperResolution"); srIt != item.end() && srIt->is_string()) {
                    cat.defaultSuperResolution =
                        srFromName(srIt->get<std::string>()).value_or(SuperResolutionType::DISABLE);
                }
                if (auto interpIt = item.find("defaultInterpolation");
                    interpIt != item.end() && interpIt->is_string()) {
                    cat.defaultInterpolation =
                        interpFromName(interpIt->get<std::string>()).value_or(FrameInterpolationType::DISABLE);
                }
                if (auto matchIt = item.find("match"); matchIt != item.end()) {
                    cat.match = parseMatchRule(*matchIt);
                }
                next.categories.push_back(std::move(cat));
            }
        }

        config_            = std::move(next);
        isUsingCustomFile_ = isCustomFile;
        loaded_            = true;
        return true;
    } catch (const std::exception& e) {
        brls::Logger::error("EnhanceRuleManager: JSON parse error: {}", e.what());
        return false;
    }
}

const EnhanceRuleCategory* EnhanceRuleManager::matchCategory(const EnhanceMediaMetadata& media) const {
    std::vector<const EnhanceRuleCategory*> candidates;
    candidates.reserve(config_.categories.size());
    for (const auto& c : config_.categories) {
        if (!c.match.isLive.has_value() || *c.match.isLive == media.isLive) {
            candidates.push_back(&c);
        }
    }

    if (media.isLive) {
        if (media.liveAreaId.has_value()) {
            for (const auto* c : candidates) {
                if (containsInt(c->match.liveAreaIds, *media.liveAreaId)) return c;
            }
        }
        if (media.liveParentAreaId.has_value()) {
            for (const auto* c : candidates) {
                if (containsInt(c->match.liveParentAreaIds, *media.liveParentAreaId)) return c;
            }
        }
        if (media.liveAreaId.has_value() || media.liveParentAreaId.has_value()) {
            for (const auto* c : candidates) {
                if (c->match.isLive.has_value() && *c->match.isLive && c->match.liveAreaIds.empty() &&
                    c->match.liveParentAreaIds.empty()) {
                    return c;
                }
            }
        }
        return nullptr;
    }

    if (media.pgcType.has_value()) {
        for (const auto* c : candidates) {
            if (containsInt(c->match.pgcTypes, *media.pgcType)) return c;
        }
    }

    if (media.tid.has_value() || media.tidV2.has_value()) {
        for (const auto* c : candidates) {
            if ((media.tid.has_value() && containsInt(c->match.tids, *media.tid)) ||
                (media.tidV2.has_value() && containsInt(c->match.tids, *media.tidV2))) {
                return c;
            }
        }
    }

    std::vector<std::string> tnames;
    if (!media.tname.empty()) tnames.push_back(asciiLower(media.tname));
    if (!media.tnameV2.empty()) tnames.push_back(asciiLower(media.tnameV2));
    if (!tnames.empty()) {
        for (const auto* c : candidates) {
            for (const auto& keyword : c->match.tnameKeywords) {
                for (const auto& tname : tnames) {
                    if (tname.find(keyword) != std::string::npos) return c;
                }
            }
        }
    }

    return nullptr;
}

EnhanceResolutionResult EnhanceRuleManager::resolve(
    const EnhanceMediaMetadata& media,
    bool enableSR,
    bool enableInterp,
    const std::map<std::string, SuperResolutionType>& srZoneMap,
    const std::map<std::string, FrameInterpolationType>& interpZoneMap,
    SuperResolutionType srFallback,
    FrameInterpolationType interpFallback) const {
    const EnhanceRuleCategory* category = matchCategory(media);
    EnhanceResolutionResult out;
    if (category) {
        out.categoryId    = category->id;
        out.categoryLabel = category->label;
    } else {
        out.categoryLabel = "wiliwili/player/setting/enhance/fallback_label"_i18n;
    }

    // Avoid briefly applying VOD fallback to a live stream before area IDs arrive
    const bool waitingLiveArea =
        media.isLive && category == nullptr && !media.liveAreaId.has_value() && !media.liveParentAreaId.has_value();

    if (!enableSR || waitingLiveArea) {
        out.superResolution = SuperResolutionType::DISABLE;
    } else if (category) {
        auto it             = srZoneMap.find(category->id);
        out.superResolution = it != srZoneMap.end() ? it->second : category->defaultSuperResolution;
    } else {
        out.superResolution = srFallback;
    }

    if (!enableInterp || waitingLiveArea) {
        out.interpolation = FrameInterpolationType::DISABLE;
    } else if (category) {
        auto it           = interpZoneMap.find(category->id);
        out.interpolation = it != interpZoneMap.end() ? it->second : category->defaultInterpolation;
    } else {
        out.interpolation = interpFallback;
    }

    return out;
}

bool EnhanceRuleManager::shouldSkipSuperResolutionForResolution(int sourceWidth, int sourceHeight, int maxSourceEdge,
                                                                int displayWidth, int displayHeight) {
    if (maxSourceEdge == MAX_SOURCE_EDGE_UNLIMITED) return false;
    if (sourceWidth <= 0 || sourceHeight <= 0) return false;

    const int srcShort = (std::min)(sourceWidth, sourceHeight);
    const int srcLong  = (std::max)(sourceWidth, sourceHeight);

    if (maxSourceEdge < 0) {
        if (displayWidth <= 0 || displayHeight <= 0) return false;
        const int dispShort = (std::min)(displayWidth, displayHeight);
        const int dispLong  = (std::max)(displayWidth, displayHeight);
        return srcShort > dispShort + MACROBLOCK_ALIGNMENT_TOLERANCE ||
               srcLong > dispLong + MACROBLOCK_ALIGNMENT_TOLERANCE;
    }

    return srcShort > maxSourceEdge;
}
