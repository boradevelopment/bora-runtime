// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: titlebarElement.h
 * Purpose: ?
*/
#pragma once
#include "nGUI/elements/UXContextMenu.h"
#include "nGUI/skia/interfaces/IGUIElement.h"

class bnWindowTitlebar;

class titlebarElement : public IGUIElement
{
public:
    titlebarElement(IGUICanvas* canvas, bnWindowTitlebar* titlebar);

    // Unused for now since we are using information from the bnWindowTitlebar class directly
    bool onMouseMove(const Vec2& /*pos*/)override;
    bool onMouseClick(const Vec2& /*pos*/, int /*button*/) override;
    bool onMouseRelease(const Vec2& /*pos*/, int button) override;
    void onMouseLeave() override;

    void update(float dt) override;
    void render() override;

    void changeCanvas(IGUICanvas* canvas) override;
private:
    ResourceHandle<IGUIFont> font_;
    bnWindowTitlebar* titlebar_;
    sUniquePointer<UXContextMenu> contextMenu_;
};
