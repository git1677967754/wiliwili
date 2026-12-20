#include "fragment/enhance_zone_setting.hpp"

#include <fmt/format.h>
#include <borealis/core/application.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/core/touch/tap_gesture.hpp>
#include <borealis/views/header.hpp>
#include <borealis/views/label.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/cells/cell_radio.hpp>

#include "utils/config_helper.hpp"
#include "utils/enhance_rule_manager.hpp"
#include "view/button_close.hpp"
#include "view/grid_dropdown.hpp"
#include "view/mpv_core.hpp"

using namespace brls::literals;

EnhanceZoneSetting::EnhanceZoneSetting(EnhanceZoneMode mode, std::function<void()> onChanged)
    : mode_(mode), onChanged_(std::move(onChanged)) {
    this->inflateFromXMLRes("xml/fragment/enhance_zone_setting.xml");

    titleLabel->setText(mode_ == EnhanceZoneMode::SUPER_RESOLUTION
                            ? "wiliwili/player/setting/enhance/sr_zones_title"_i18n
                            : "wiliwili/player/setting/enhance/interp_zones_title"_i18n);

    rebuildList();

    this->registerAction("hints/cancel"_i18n, brls::BUTTON_B, [](...) {
        brls::Application::popActivity();
        return true;
    });

    cancel->registerClickAction([](...) {
        brls::Application::popActivity();
        return true;
    });
    cancel->addGestureRecognizer(new brls::TapGestureRecognizer(cancel));

    closebtn->registerClickAction([](...) {
        brls::Application::popActivity();
        return true;
    });
}

EnhanceZoneSetting::~EnhanceZoneSetting() = default;

bool EnhanceZoneSetting::isTranslucent() { return true; }

brls::View* EnhanceZoneSetting::getDefaultFocus() { return scrollFrame->getDefaultFocus(); }

void EnhanceZoneSetting::notifyChanged() {
    MPVCore::instance().applyEnhanceConfig();
    if (onChanged_) onChanged_();
}

void EnhanceZoneSetting::rebuildList() {
    contentBox->clearViews(true);

    auto& conf        = ProgramConfig::instance();
    auto& ruleManager = EnhanceRuleManager::instance();
    ruleManager.ensureLoaded();
    auto theme = brls::Application::getTheme();

    // 1. Category overrides
    auto* zoneHeader = new brls::Header();
    zoneHeader->setTitle("wiliwili/player/setting/enhance/zones_header"_i18n);
    zoneHeader->setMarginBottom(0);
    contentBox->addView(zoneHeader);

    auto* zoneBox = new brls::Box();
    zoneBox->setAxis(brls::Axis::COLUMN);
    zoneBox->setMarginBottom(24);
    contentBox->addView(zoneBox);

    if (mode_ == EnhanceZoneMode::SUPER_RESOLUTION) {
        auto zoneMap = conf.getSuperResolutionZoneMap();
        auto allSr   = srAllTypes();
        for (const auto& cat : ruleManager.getCategories()) {
            auto* cell = new brls::DetailCell();
            cell->setText(cat.label);
            cell->title->setFontSize(18);
            cell->title->setSingleLine(true);
            cell->detail->setFontSize(17);
            cell->detail->setSingleLine(true);
            cell->detail->setMaxWidth(200);
            auto it       = zoneMap.find(cat.id);
            bool isCustom = it != zoneMap.end();
            auto current  = isCustom ? it->second : cat.defaultSuperResolution;
            if (isCustom) {
                cell->setDetailText(fmt::format(fmt::runtime("wiliwili/player/setting/enhance/custom_fmt"_i18n),
                                                srCompactLabel(current)));
                cell->setDetailTextColor(theme["brls/list/listItem_value_color"]);
            } else {
                cell->setDetailText(fmt::format(fmt::runtime("wiliwili/player/setting/enhance/default_fmt"_i18n),
                                                srCompactLabel(current)));
                cell->setDetailTextColor(theme["brls/text_disabled"]);
            }

            std::string catId    = cat.id;
            std::string catLabel = cat.label;
            auto catDefault      = cat.defaultSuperResolution;
            cell->registerClickAction([this, allSr, catId, catLabel, catDefault](...) {
                auto latestMap = ProgramConfig::instance().getSuperResolutionZoneMap();
                auto found     = latestMap.find(catId);
                auto cur       = found != latestMap.end() ? found->second : catDefault;
                int selected   = 0;
                std::vector<std::string> options;
                options.reserve(allSr.size());
                for (size_t i = 0; i < allSr.size(); ++i) {
                    std::string lbl = srLabel(allSr[i]);
                    if (allSr[i] == catDefault) {
                        lbl += "wiliwili/player/setting/enhance/default_suffix"_i18n;
                    }
                    options.push_back(std::move(lbl));
                    if (allSr[i] == cur) selected = static_cast<int>(i);
                }
                std::string title = fmt::format(fmt::runtime("wiliwili/player/setting/enhance/zone_picker_title"_i18n),
                                                catLabel, srLabel(catDefault));
                BaseDropdown::text(
                    title, options,
                    [this, allSr, catId, catDefault](int idx) {
                        if (idx < 0 || static_cast<size_t>(idx) >= allSr.size()) return;
                        ProgramConfig::instance().setSuperResolutionZoneOverride(catId, allSr[idx], catDefault);
                        notifyChanged();
                        rebuildList();
                    },
                    selected);
                return true;
            });
            zoneBox->addView(cell);
        }
    } else {
        auto zoneMap = conf.getInterpolationZoneMap();
        auto allInt  = interpAllTypes();
        for (const auto& cat : ruleManager.getCategories()) {
            auto* cell = new brls::DetailCell();
            cell->setText(cat.label);
            cell->title->setFontSize(18);
            cell->title->setSingleLine(true);
            cell->detail->setFontSize(17);
            cell->detail->setSingleLine(true);
            cell->detail->setMaxWidth(200);
            auto it       = zoneMap.find(cat.id);
            bool isCustom = it != zoneMap.end();
            auto current  = isCustom ? it->second : cat.defaultInterpolation;
            if (isCustom) {
                cell->setDetailText(fmt::format(fmt::runtime("wiliwili/player/setting/enhance/custom_fmt"_i18n),
                                                interpCompactLabel(current)));
                cell->setDetailTextColor(theme["brls/list/listItem_value_color"]);
            } else {
                cell->setDetailText(fmt::format(fmt::runtime("wiliwili/player/setting/enhance/default_fmt"_i18n),
                                                interpCompactLabel(current)));
                cell->setDetailTextColor(theme["brls/text_disabled"]);
            }

            std::string catId    = cat.id;
            std::string catLabel = cat.label;
            auto catDefault      = cat.defaultInterpolation;
            cell->registerClickAction([this, allInt, catId, catLabel, catDefault](...) {
                auto latestMap = ProgramConfig::instance().getInterpolationZoneMap();
                auto found     = latestMap.find(catId);
                auto cur       = found != latestMap.end() ? found->second : catDefault;
                int selected   = 0;
                std::vector<std::string> options;
                options.reserve(allInt.size());
                for (size_t i = 0; i < allInt.size(); ++i) {
                    std::string lbl = interpLabel(allInt[i]);
                    if (allInt[i] == catDefault) {
                        lbl += "wiliwili/player/setting/enhance/default_suffix"_i18n;
                    }
                    options.push_back(std::move(lbl));
                    if (allInt[i] == cur) selected = static_cast<int>(i);
                }
                std::string title = fmt::format(fmt::runtime("wiliwili/player/setting/enhance/zone_picker_title"_i18n),
                                                catLabel, interpLabel(catDefault));
                BaseDropdown::text(
                    title, options,
                    [this, allInt, catId, catDefault](int idx) {
                        if (idx < 0 || static_cast<size_t>(idx) >= allInt.size()) return;
                        ProgramConfig::instance().setInterpolationZoneOverride(catId, allInt[idx], catDefault);
                        notifyChanged();
                        rebuildList();
                    },
                    selected);
                return true;
            });
            zoneBox->addView(cell);
        }
    }

    // 2. Global fallback
    auto* fbHeader = new brls::Header();
    fbHeader->setTitle("wiliwili/player/setting/enhance/fallback_header"_i18n);
    fbHeader->setMarginBottom(0);
    contentBox->addView(fbHeader);

    auto* fbCell = new brls::DetailCell();
    fbCell->setText("wiliwili/player/setting/enhance/fallback_item"_i18n);
    fbCell->title->setFontSize(18);
    fbCell->title->setSingleLine(true);
    fbCell->detail->setFontSize(17);
    fbCell->detail->setSingleLine(true);
    fbCell->detail->setMaxWidth(200);
    fbCell->setMarginBottom(24);
    if (mode_ == EnhanceZoneMode::SUPER_RESOLUTION) {
        auto fb    = conf.getSuperResolutionFallback();
        bool isDef = fb == SuperResolutionType::DISABLE;
        fbCell->setDetailText(fmt::format(fmt::runtime(isDef ? "wiliwili/player/setting/enhance/default_fmt"_i18n
                                                             : "wiliwili/player/setting/enhance/custom_fmt"_i18n),
                                          srCompactLabel(fb)));
        fbCell->setDetailTextColor(isDef ? theme["brls/text_disabled"] : theme["brls/list/listItem_value_color"]);
        auto allSr = srAllTypes();
        fbCell->registerClickAction([this, allSr](...) {
            auto cur     = ProgramConfig::instance().getSuperResolutionFallback();
            int selected = 0;
            std::vector<std::string> options;
            options.reserve(allSr.size());
            for (size_t i = 0; i < allSr.size(); ++i) {
                std::string lbl = srLabel(allSr[i]);
                if (allSr[i] == SuperResolutionType::DISABLE) {
                    lbl += "wiliwili/player/setting/enhance/default_suffix"_i18n;
                }
                options.push_back(std::move(lbl));
                if (allSr[i] == cur) selected = static_cast<int>(i);
            }
            BaseDropdown::text(
                "wiliwili/player/setting/enhance/fallback_header"_i18n, options,
                [this, allSr](int idx) {
                    if (idx < 0 || static_cast<size_t>(idx) >= allSr.size()) return;
                    ProgramConfig::instance().setSuperResolutionFallback(allSr[idx]);
                    notifyChanged();
                    rebuildList();
                },
                selected);
            return true;
        });
    } else {
        auto fb    = conf.getInterpolationFallback();
        bool isDef = fb == FrameInterpolationType::OVERSAMPLE;
        fbCell->setDetailText(fmt::format(fmt::runtime(isDef ? "wiliwili/player/setting/enhance/default_fmt"_i18n
                                                             : "wiliwili/player/setting/enhance/custom_fmt"_i18n),
                                          interpCompactLabel(fb)));
        fbCell->setDetailTextColor(isDef ? theme["brls/text_disabled"] : theme["brls/list/listItem_value_color"]);
        auto allInt = interpAllTypes();
        fbCell->registerClickAction([this, allInt](...) {
            auto cur     = ProgramConfig::instance().getInterpolationFallback();
            int selected = 0;
            std::vector<std::string> options;
            options.reserve(allInt.size());
            for (size_t i = 0; i < allInt.size(); ++i) {
                std::string lbl = interpLabel(allInt[i]);
                if (allInt[i] == FrameInterpolationType::OVERSAMPLE) {
                    lbl += "wiliwili/player/setting/enhance/default_suffix"_i18n;
                }
                options.push_back(std::move(lbl));
                if (allInt[i] == cur) selected = static_cast<int>(i);
            }
            BaseDropdown::text(
                "wiliwili/player/setting/enhance/fallback_header"_i18n, options,
                [this, allInt](int idx) {
                    if (idx < 0 || static_cast<size_t>(idx) >= allInt.size()) return;
                    ProgramConfig::instance().setInterpolationFallback(allInt[idx]);
                    notifyChanged();
                    rebuildList();
                },
                selected);
            return true;
        });
    }
    contentBox->addView(fbCell);

    // 3. Rule file status & actions
    auto* fileHeader = new brls::Header();
    fileHeader->setTitle("wiliwili/player/setting/enhance/rule_file_header"_i18n);
    fileHeader->setMarginBottom(0);
    contentBox->addView(fileHeader);

    auto* statusLabel = new brls::Label();
    statusLabel->setText(ruleManager.isUsingCustomFile()
                             ? "wiliwili/player/setting/enhance/rule_file_custom"_i18n
                             : "wiliwili/player/setting/enhance/rule_file_builtin"_i18n);
    statusLabel->setFontSize(14);
    statusLabel->setMargins(6, 0, 2, 16);
    statusLabel->setTextColor(theme["brls/text"]);
    contentBox->addView(statusLabel);

    auto* pathLabel = new brls::Label();
    pathLabel->setText(fmt::format(fmt::runtime("wiliwili/player/setting/enhance/rule_file_path"_i18n),
                                   EnhanceRuleManager::getCustomRulesFilePath()));
    pathLabel->setFontSize(12);
    pathLabel->setMargins(0, 0, 10, 16);
    pathLabel->setTextColor(theme.getColor("font/grey"));
    contentBox->addView(pathLabel);

    auto* reloadCell = new brls::RadioCell();
    reloadCell->title->setText("wiliwili/player/setting/enhance/reload_rules"_i18n);
    reloadCell->registerClickAction([this](...) {
        EnhanceRuleManager::instance().reload();
        brls::Application::notify(EnhanceRuleManager::instance().isUsingCustomFile()
                                      ? "wiliwili/player/setting/enhance/reloaded_custom"_i18n
                                      : "wiliwili/player/setting/enhance/reloaded_builtin"_i18n);
        notifyChanged();
        rebuildList();
        return true;
    });
    contentBox->addView(reloadCell);

    auto* resetCell = new brls::RadioCell();
    resetCell->title->setText("wiliwili/player/setting/enhance/reset_defaults"_i18n);
    resetCell->registerClickAction([this](...) {
        if (mode_ == EnhanceZoneMode::SUPER_RESOLUTION) {
            ProgramConfig::instance().resetSuperResolutionConfig();
        } else {
            ProgramConfig::instance().resetInterpolationConfig();
        }
        brls::Application::notify("wiliwili/player/setting/enhance/reset_done"_i18n);
        notifyChanged();
        rebuildList();
        return true;
    });
    contentBox->addView(resetCell);
}
