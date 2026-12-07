// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "titlebarElement.h"
#include "nWindow/bnWindowTitlebar.h"
#include <algorithm>

#include "nGUI/skia/common/UXUtilities.h"
#include "nGUI/skia/interfaces/font/IGUIFont.h"

titlebarElement::titlebarElement(IGUICanvas* canvas, bnWindowTitlebar* titlebar)
    : IGUIElement(canvas), titlebar_(titlebar) {
    if (!titlebar_) {
        return;
    }

    font_.Resolve(titlebar_->window.fontManager.getFont("Segoe UI", 16, {}));
    contextMenu_ = std::make_unique<UXContextMenu>(canvas, font_.Get());
    if (contextMenu_) {
        contextMenu_->close();
    }
}

bool titlebarElement::onMouseMove(const Vec2& vec2)
{
    IGUIElement::onMouseMove(vec2);
    if (contextMenu_->isOpen())
    {
        return contextMenu_->onMouseMove(vec2);
    }

    return false;
}

bool titlebarElement::onMouseClick(const Vec2& vec2, int button)
{
    IGUIElement::onMouseClick(vec2, button);
    if (contextMenu_->isOpen())
    {
        return contextMenu_->onMouseClick(vec2, button);
    }

    return false;
}

bool titlebarElement::onMouseRelease(const Vec2& pos, int button) {
    if (!visible || !enabled || !titlebar_) {
        return false;
    }

    // Right-click opens context menu at cursor
    if (button == 3 && contextMenu_) {
        contextMenu_->openAt(pos);
        return true;
    }

    if (titlebar_->atTop) {
        return true;
    }

    return false;
}

void titlebarElement::onMouseLeave()
{
    IGUIElement::onMouseLeave();
}

void titlebarElement::update(float dt) {
    IGUIElement::update(dt);
    if (!titlebar_) {
        return;
    }

    // Update button fade states in update() rather than const render()
    titlebar_->UpdateFade(titlebar_->minimizeFade);
    titlebar_->UpdateFade(titlebar_->maximizeFade);
    titlebar_->UpdateFade(titlebar_->closeFade);

    WindowRect titleRect = titlebar_->win32_titlebar_rect();
    bounds = UXRect{
        static_cast<float>(titleRect.left),
        static_cast<float>(titleRect.top),
        static_cast<float>(titleRect.right),
        static_cast<float>(titleRect.bottom)
    };

    if (!contextMenu_) {
        return;
    }

    if (contextMenu_->isOpen())
    {
        titlebar_->mouseLeft = false;
    }

    float winW = static_cast<float>(titlebar_->window.getWindowWidth());
    float winH = static_cast<float>(titlebar_->window.getWindowHeight());
    contextMenu_->setViewportSize(winW, winH);

    if (windowUtilities::isMaximized(titlebar_->window.handle)) {
        contextMenu_->setItems({
            { "Restore", 1, false, true, [this]() {
                windowUtilities::showWindow(titlebar_->window.handle);
            }}
        });
    } else {
        contextMenu_->setItems({
            { "Maximize", 1, false, true, [this]() {
                windowUtilities::maximizeWindow(titlebar_->window.handle);
            }}
        });
    }

    contextMenu_->update(dt);
}

void titlebarElement::render() {
    if (!visible || !canvas_ || !titlebar_) {
        return;
    }

    const auto& config = titlebar_->config;
    WindowRect title_bar_rect = titlebar_->win32_titlebar_rect();
    UXRect titleBarUXRect{
        static_cast<float>(title_bar_rect.left),
        static_cast<float>(title_bar_rect.top),
        static_cast<float>(title_bar_rect.right),
        static_cast<float>(title_bar_rect.bottom)
    };

    canvas_->Save();

    Color4f title_bar_color{
        config.backgroundColor.r / 255.0f,
        config.backgroundColor.g / 255.0f,
        config.backgroundColor.b / 255.0f,
        1.0f
    };
    canvas_->DrawRect(titleBarUXRect, UXUtilities::makePaint(title_bar_color, true, 1.0f, true));

    bnWindowTitlebar::CustomTitleBarButtonRects button_rects =
        titlebar_->win32_get_title_bar_button_rects(&title_bar_rect);
    uint dpi = windowUtilities::getDPIOfWindow(titlebar_->window.handle);
    int icon_dimension = titlebar_->win32_dpi_scale(10, dpi);

    Color4f title_bar_hover_color{
        config.buttonHoverColor.r / 255.0f,
        config.buttonHoverColor.g / 255.0f,
        config.buttonHoverColor.b / 255.0f,
        1.0f
    };
    Color4f title_bar_hover_pressed_color{
        config.buttonPressedColor.r / 255.0f,
        config.buttonPressedColor.g / 255.0f,
        config.buttonPressedColor.b / 255.0f,
        1.0f
    };

    // Minimize button
    if (config.sysButtons & SysButtonFlags::MINIMIZE) {
        if (titlebar_->minimizeFade.alpha > 0.0f) {
            Color4f base = (titlebar_->title_bar_pressed_button == bnWindowTitlebar::CustomTitleBarPressedButton_Minimize)
                ? title_bar_hover_pressed_color
                : title_bar_hover_color;
            Color4f c = titlebar_->BlendColor(base, titlebar_->minimizeFade.alpha);
            UXRect r{
                static_cast<float>(button_rects.minimize.left),
                static_cast<float>(button_rects.minimize.top),
                static_cast<float>(button_rects.minimize.right),
                static_cast<float>(button_rects.minimize.bottom)
            };
            canvas_->DrawRect(r, UXUtilities::makePaint(c, true, 1.0f, true));
        }

        WindowRect icon_rect_min{};
        icon_rect_min.right = icon_dimension;
        icon_rect_min.bottom = 1;
        bnWindowTitlebar::win32_center_rect_in_rect(&icon_rect_min, &button_rects.minimize);

        canvas_->DrawRect(
            UXRect{
                static_cast<float>(icon_rect_min.left),
                static_cast<float>(icon_rect_min.top),
                static_cast<float>(icon_rect_min.right),
                static_cast<float>(icon_rect_min.bottom)
            },
            UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, true, 1.0f, true)
        );
    }

    // Maximize / Restore button
    if (config.sysButtons & SysButtonFlags::MAXIMIZE) {
        if (titlebar_->maximizeFade.alpha > 0.0f) {
            Color4f base = (titlebar_->title_bar_pressed_button == bnWindowTitlebar::CustomTitleBarPressedButton_Maximize)
                ? title_bar_hover_pressed_color
                : title_bar_hover_color;
            Color4f c = titlebar_->BlendColor(base, titlebar_->maximizeFade.alpha);
            UXRect r{
                static_cast<float>(button_rects.maximize.left),
                static_cast<float>(button_rects.maximize.top),
                static_cast<float>(button_rects.maximize.right),
                static_cast<float>(button_rects.maximize.bottom)
            };
            canvas_->DrawRect(r, UXUtilities::makePaint(c, true, 1.0f, true));
        }

        WindowRect icon_rect_max{};
        icon_rect_max.right = icon_dimension;
        icon_rect_max.bottom = icon_dimension;
        bnWindowTitlebar::win32_center_rect_in_rect(&icon_rect_max, &button_rects.maximize);

        UXRect iconRect{
            static_cast<float>(icon_rect_max.left),
            static_cast<float>(icon_rect_max.top),
            static_cast<float>(icon_rect_max.right),
            static_cast<float>(icon_rect_max.bottom)
        };

        if (titlebar_->win32_window_is_maximized()) {
            UXRect maxBtnRect{
                static_cast<float>(button_rects.maximize.left),
                static_cast<float>(button_rects.maximize.top),
                static_cast<float>(button_rects.maximize.right),
                static_cast<float>(button_rects.maximize.bottom)
            };
            canvas_->Save();
            canvas_->ClipRect(maxBtnRect);

            UXRect maximizedRect = UXRect::FromXYWH(
                static_cast<float>(icon_rect_max.left) + 2.0f,
                static_cast<float>(icon_rect_max.top) - 2.0f,
                static_cast<float>(icon_rect_max.right - icon_rect_max.left),
                static_cast<float>(icon_rect_max.bottom - icon_rect_max.top)
            );
            canvas_->DrawRect(maximizedRect, UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, false, 1.0f, false));

            Color4f bColor2 = titlebar_->BlendColor(
                (titlebar_->title_bar_hovered_button == bnWindowTitlebar::CustomTitleBarHoveredButton_Maximize)
                    ? title_bar_hover_color
                    : title_bar_color,
                1.0f
            );
            Color4f fillCol = (titlebar_->title_bar_pressed_button == bnWindowTitlebar::CustomTitleBarPressedButton_Maximize)
                ? title_bar_hover_pressed_color
                : bColor2;
            canvas_->DrawRect(iconRect, UXUtilities::makePaint(fillCol, true, 1.0f, true));
            canvas_->Restore();
        }

        if (titlebar_->title_bar_pressed_button == bnWindowTitlebar::CustomTitleBarPressedButton_Maximize) {
            canvas_->DrawRect(iconRect, UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, true, 1.0f, true));
        }

        canvas_->DrawRect(iconRect, UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, false, 1.0f, false));
    }

    // Close button
    if (config.sysButtons & SysButtonFlags::CLOSE) {
        if (titlebar_->closeFade.alpha > 0.0f) {
            Color4f base = (titlebar_->title_bar_pressed_button == bnWindowTitlebar::CustomTitleBarPressedButton_Close)
                ? Color4f{
                    config.closeButtonPressedColor.r / 255.0f,
                    config.closeButtonPressedColor.g / 255.0f,
                    config.closeButtonPressedColor.b / 255.0f,
                    1.0f
                  }
                : Color4f{
                    config.closeButtonColor.r / 255.0f,
                    config.closeButtonColor.g / 255.0f,
                    config.closeButtonColor.b / 255.0f,
                    1.0f
                  };
            Color4f c = titlebar_->BlendColor(base, titlebar_->closeFade.alpha);
            UXRect r{
                static_cast<float>(button_rects.close.left),
                static_cast<float>(button_rects.close.top),
                static_cast<float>(button_rects.close.right),
                static_cast<float>(button_rects.close.bottom)
            };
            canvas_->DrawRect(r, UXUtilities::makePaint(c, true, 1.0f, true));
        }

        WindowRect icon_rect_close{};
        icon_rect_close.right = icon_dimension;
        icon_rect_close.bottom = icon_dimension;
        bnWindowTitlebar::win32_center_rect_in_rect(&icon_rect_close, &button_rects.close);

        GUIPaint pen = UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, true, 1.5f, false);
        canvas_->DrawLine(
            Vec2{static_cast<float>(icon_rect_close.left), static_cast<float>(icon_rect_close.top)},
            Vec2{static_cast<float>(icon_rect_close.right), static_cast<float>(icon_rect_close.bottom)},
            pen
        );
        canvas_->DrawLine(
            Vec2{static_cast<float>(icon_rect_close.left), static_cast<float>(icon_rect_close.bottom)},
            Vec2{static_cast<float>(icon_rect_close.right), static_cast<float>(icon_rect_close.top)},
            pen
        );
    }

    // Centered window title with ellipsis truncation
    int button_left = button_rects.getFirstAvailable().left - titlebar_->win32_dpi_scale(5, dpi);
    if (button_left < 0) {
        button_left = title_bar_rect.right - titlebar_->win32_dpi_scale(5, dpi);
    }
    int logo_width = titlebar_->window.hIcon
        ? (32 + titlebar_->win32_dpi_scale(5, dpi))
        : 0;
    int text_left = 5 + logo_width;
    int text_right = button_left;
    int available_width = text_right - text_left;
    int title_height = title_bar_rect.bottom - title_bar_rect.top;

    auto u16 = wstring_to_utf16(titlebar_->title);
    if (font_->measureText(u16.c_str(), u16.size() * sizeof(char16_t), UXTextEncoding::kUTF16) > available_width) {
        float ellipsisWidth = font_->measureText(u"\u2026", sizeof(char16_t), UXTextEncoding::kUTF16);
        size_t len = u16.size();
        while (len > 0) {
            float w = font_->measureText(u16.data(), len * sizeof(char16_t), UXTextEncoding::kUTF16);
            if (w + ellipsisWidth <= available_width) {
                break;
            }
            --len;
        }
        if (len > 0) {
            u16.resize(len);
            u16.push_back(u'\u2026');
        }
    }

    UXRect textBounds{};
    font_->measureText(u16.c_str(), u16.size() * sizeof(char16_t), UXTextEncoding::kUTF16, &textBounds);

    float textWidth = textBounds.GetWidth();
    float x = !titlebar_->window.hIcon
        ? 4.0f
        : static_cast<float>(text_left) + (static_cast<float>(available_width) - textWidth) * 0.5f;
    float textHeight = textBounds.GetHeight();
    float y = static_cast<float>(title_bar_rect.top) +
              (static_cast<float>(title_height) - textHeight) * 0.5f - textBounds.top;

    auto blob = titlebar_->window.fontManager.createTextBlob(
        u16.data(),
        u16.size() * sizeof(char16_t),
        font_,
        UXTextEncoding::kUTF16
    );

    if (available_width > 15) {
        GUIPaint textPaint = UXUtilities::makePaint(Color4f{1.0f, 1.0f, 1.0f, 1.0f}, true, 1.0f, true);
        canvas_->DrawTextBlob(blob, Vec2{x, y}, textPaint);
    }
    blob.Release();

    //   if (window.configuration->logo != nullptr && window.configuration->logo->getState() == 1) {
    //       if (cachedLogoSource != window.configuration->logo) {
    //           // Delete old cached image
    //           delete cachedLogo.release();
    //
    //
    //           // Load new image from memory
    //           cachedLogo = LoadImageFromMemory(
    //               window.configuration->logo->getData().data(),
    //               window.configuration->logo->getData().size()
    //           );
    //
    //           cachedLogoSource = window.configuration->logo; // update cached source
    //       }
    //
    //       if (cachedLogo) { // unsupported, keep this in the codebase
    //           //graphics.DrawImage(cachedLogo, 5, 3, 32, 32);
    //           SkSamplingOptions sampling(SkCubicResampler::Mitchell());
    //           float size = title_bar_rect.bottom - title_bar_rect.top;
    //           float wh = std::min(size, 32.0f);
    //
    //           // canvas->DrawImageRect(
    //           //     cachedLogo,
    //           //     SkRect::MakeXYWH(5, 0, wh, wh),
    //           //     sampling,
    //           //     nullptr
    //           // );
    //       }
    //   }
    //   else {
    //      // printf("Unsupported Image Format!");
    //   }

    canvas_->Restore();
    contextMenu_->render();
}

void titlebarElement::changeCanvas(IGUICanvas* canvas)
{
    IGUIElement::changeCanvas(canvas);
    contextMenu_->changeCanvas(canvas);
}
