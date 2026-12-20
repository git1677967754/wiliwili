#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>
#include <borealis/core/singleton.hpp>

enum class SuperResolutionType {
    DISABLE = 0,
    EFFICIENCY,
    QUALITY,
    FSRCNNX,
    CAS,
    FSR,
};

enum class FrameInterpolationType {
    DISABLE = 0,
    OVERSAMPLE,
    LINEAR,
    CATMULL_ROM,
    MITCHELL,
};

std::vector<SuperResolutionType> srAllTypes();
std::string srToName(SuperResolutionType type);
std::optional<SuperResolutionType> srFromName(const std::string& name);
std::string srLabel(SuperResolutionType type);
std::string srCompactLabel(SuperResolutionType type);
std::string srShortTag(SuperResolutionType type);

std::vector<FrameInterpolationType> interpAllTypes();
std::string interpToName(FrameInterpolationType type);
std::optional<FrameInterpolationType> interpFromName(const std::string& name);
std::string interpToTscale(FrameInterpolationType type);
std::string interpLabel(FrameInterpolationType type);
std::string interpCompactLabel(FrameInterpolationType type);

struct EnhanceMatchRule {
    std::optional<bool> isLive;
    std::vector<int> pgcTypes;
    std::vector<int> tids;
    std::vector<std::string> tnameKeywords;
    std::vector<int> liveParentAreaIds;
    std::vector<int> liveAreaIds;
};

struct EnhanceRuleCategory {
    std::string id;
    std::string label;
    SuperResolutionType defaultSuperResolution     = SuperResolutionType::DISABLE;
    FrameInterpolationType defaultInterpolation    = FrameInterpolationType::DISABLE;
    EnhanceMatchRule match;
};

struct EnhanceRulesConfig {
    int version = 1;
    std::vector<EnhanceRuleCategory> categories;
};

struct EnhanceMediaMetadata {
    bool isLive = false;
    std::optional<int> pgcType;
    std::optional<int> tid;
    std::string tname;
    std::optional<int> tidV2;
    std::string tnameV2;
    std::optional<int> liveParentAreaId;
    std::optional<int> liveAreaId;
};

struct EnhanceResolutionResult {
    std::string categoryId;
    std::string categoryLabel;
    SuperResolutionType superResolution  = SuperResolutionType::DISABLE;
    FrameInterpolationType interpolation = FrameInterpolationType::DISABLE;

    bool isFallback() const { return categoryId.empty(); }
};

class EnhanceRuleManager : public brls::Singleton<EnhanceRuleManager> {
public:
    static constexpr int MAX_SOURCE_EDGE_SCREEN_ADAPTIVE = -1;
    static constexpr int MAX_SOURCE_EDGE_UNLIMITED       = 0;
    static constexpr int MACROBLOCK_ALIGNMENT_TOLERANCE  = 32;

    static std::string getCustomRulesFilePath();

    void ensureLoaded();
    void reload();
    bool loadFromJsonString(const std::string& jsonStr, bool isCustomFile = false);

    bool isLoaded() const { return loaded_; }
    bool isUsingCustomFile() const { return isUsingCustomFile_; }
    const EnhanceRulesConfig& getConfig() const { return config_; }
    const std::vector<EnhanceRuleCategory>& getCategories() const { return config_.categories; }

    const EnhanceRuleCategory* matchCategory(const EnhanceMediaMetadata& media) const;

    EnhanceResolutionResult resolve(
        const EnhanceMediaMetadata& media,
        bool enableSR,
        bool enableInterp,
        const std::map<std::string, SuperResolutionType>& srZoneMap,
        const std::map<std::string, FrameInterpolationType>& interpZoneMap,
        SuperResolutionType srFallback,
        FrameInterpolationType interpFallback) const;

    static bool shouldSkipSuperResolutionForResolution(int sourceWidth, int sourceHeight, int maxSourceEdge,
                                                       int displayWidth, int displayHeight);

private:
    EnhanceRulesConfig config_;
    bool loaded_            = false;
    bool isUsingCustomFile_ = false;
};
