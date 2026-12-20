#pragma once

#include <functional>
#include <borealis/core/bind.hpp>
#include <borealis/core/box.hpp>

class ButtonClose;
namespace brls {
class Label;
class ScrollingFrame;
}  // namespace brls

enum class EnhanceZoneMode {
    SUPER_RESOLUTION,
    INTERPOLATION,
};

class EnhanceZoneSetting : public brls::Box {
public:
    EnhanceZoneSetting(EnhanceZoneMode mode, std::function<void()> onChanged = nullptr);
    ~EnhanceZoneSetting() override;

    bool isTranslucent() override;
    brls::View* getDefaultFocus() override;

private:
    void rebuildList();
    void notifyChanged();

    EnhanceZoneMode mode_;
    std::function<void()> onChanged_;

    BRLS_BIND(ButtonClose, closebtn, "button/close");
    BRLS_BIND(brls::Box, cancel, "enhance_zone/cancel");
    BRLS_BIND(brls::Label, titleLabel, "enhance_zone/title");
    BRLS_BIND(brls::ScrollingFrame, scrollFrame, "enhance_zone/scroll");
    BRLS_BIND(brls::Box, contentBox, "enhance_zone/content");
};
