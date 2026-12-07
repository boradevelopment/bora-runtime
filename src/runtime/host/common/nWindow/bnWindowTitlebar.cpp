#include "bnWindowTitlebar.h"
#include "bnWindow.h"
#include "windowUtilities.h"
#include "nCommon/MemoryCommands.h"
#include "nGUI/skia/interfaces/font/IGUIFont.h"
#include "Utils.h"
#include "nGUI/elements/titlebar/titlebarElement.h"
#ifdef WIN32
#pragma comment(lib, "usp10.lib")
#endif

struct TitleBarCache {
    std::wstring lastTitle;
    float lastMinimizeAlpha = -1.0f;
    float lastMaximizeAlpha = -1.0f;
    float lastCloseAlpha = -1.0f;
    u8 lastSysButtons = 0;
    WindowRect lastRect;
    bnWindowTitlebar::CustomTitleBarPressedButton lastPressedButton;
    int width;
    int height;
};

TitleBarCache titleBarCache;

bnWindowTitlebar::bnWindowTitlebar(bnWindow& window, bnWindowTitlebarConfig& config) : window(window), config(config)
{
    // titleFont.Resolve(window.fontManager.getFont("Segoe UI", 16, {}));
    renderer = window.guiManager->createGPURenderer();
}

bnWindowTitlebar::~bnWindowTitlebar()
= default;


void bnWindowTitlebar::Release()
{
    renderer->finalizeResources();
    if (cachedLogo) {
        delete cachedLogo.release();
    }
    // u8* lastBuffer = titleBarImage.load();
    // if (lastBuffer) {
    //     delete[] lastBuffer;
    //     titleBarImage.store(nullptr);
    // }
}

// auto makePaint = [](Color4f color, bool aa = true, float strokeWidth = 0.0f, bool fill = true) {
//     GUIPaint p;
//     p.isAntiAlias = aa;
//     p.color = color;
//
//     if (fill) {
//         p.isStroke = false;
//     }
//     else {
//         p.isStroke = true;
//         p.strokeWidth = strokeWidth;
//     }
//     return p;
//     };
//
// struct TitlebarPopupItem {
//     const char* label;
//     bool separatorAfter = false;
//     bool enabled = true;
// };
//
// struct TitlebarPopupTheme {
//     Color4f bgColor;
//     Color4f outlineColor;
//     Color4f hoverColor;
//     Color4f textColor;
//     Color4f disabledTextColor;
//     Color4f separatorColor;
// };
// static Color4f ToNormalizedColor(const auto& c, float alpha = 1.0f) {
//     // Normalize 0..255 byte channels if needed; keep 0..1 values intact
//     float r = (c.r > 1.0f) ? (c.r / 255.0f) : static_cast<float>(c.r);
//     float g = (c.g > 1.0f) ? (c.g / 255.0f) : static_cast<float>(c.g);
//     float b = (c.b > 1.0f) ? (c.b / 255.0f) : static_cast<float>(c.b);
//     return Color4f{r, g, b, alpha};
// }
//
// static Color4f LiftDarkChannel(Color4f base, float delta) {
//     auto clamp01 = [](float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); };
//     return Color4f{
//         clamp01(base.red + delta),
//         clamp01(base.green + delta),
//         clamp01(base.blue + delta),
//         base.alpha
//     };
// }
//
// static TitlebarPopupTheme MakeDarkPopupTheme(const auto& config) {
//     // Use config.backgroundColor directly so dark titlebar colors stay dark
//     Color4f darkBg{
//         static_cast<float>(config.backgroundColor.r),
//         static_cast<float>(config.backgroundColor.g),
//         static_cast<float>(config.backgroundColor.b),
//         1.0f
//     };
//
//     return TitlebarPopupTheme{
//         .bgColor           = {0, 0, 0, 1},
//         .outlineColor      = Color4f{1.0f, 1.0f, 1.0f, 0.85f}, // crisp white outline
//         .hoverColor        = Color4f{1.0f, 1.0f, 1.0f, 0.12f}, // subtle dark-mode hover highlight
//         .textColor         = Color4f{1.0f, 1.0f, 1.0f, 1.0f},
//         .disabledTextColor = Color4f{1.0f, 1.0f, 1.0f, 0.45f},
//         .separatorColor    = Color4f{1.0f, 1.0f, 1.0f, 0.20f}
//     };
// }
//
// void RenderTitlebarPopupMenu(
//     IGUICanvas* canvas,
//     IGUIFont* font,
//     const auto& config,
//     Vec2 cursorPos,
//     float winWidth,
//     float winHeight,
//     bool isOpen)
// {
//     if (!canvas || !isOpen) return;
//
//     static const TitlebarPopupItem kItems[] = {
//         { "Restore",  false, true },
//         { "Move",     false, true },
//         { "Size",     false, true },
//         { "Minimize", false, true },
//         { "Maximize", true,  true },
//         { "Close",    false, true },
//     };
//
//     constexpr float itemHeight = 28.0f;
//     constexpr float sepHeight  = 9.0f;
//     constexpr float padY       = 4.0f;
//     constexpr float padX       = 12.0f;
//     constexpr float menuWidth  = 180.0f;
//     constexpr float cornerR    = 6.0f;
//
//     float totalHeight = padY * 2.0f;
//     for (const auto& item : kItems) {
//         totalHeight += itemHeight + (item.separatorAfter ? sepHeight : 0.0f);
//     }
//
//     // Position at current cursor coordinates each update, clamped to window bounds
//     float left = cursorPos.x;
//     float top  = cursorPos.y;
//     if (left + menuWidth > winWidth)  left = std::max(0.0f, winWidth - menuWidth);
//     if (top + totalHeight > winHeight) top = std::max(0.0f, winHeight - totalHeight);
//     if (left < 0.0f) left = 0.0f;
//     if (top < 0.0f)  top  = 0.0f;
//
//     UXRect menuRect{left, top, left + menuWidth, top + totalHeight};
//     TitlebarPopupTheme theme = MakeDarkPopupTheme(config);
//
//     canvas->Save();
//
//     // Inset by 0.5f so a 1.0f stroke sits cleanly inside menuRect
//     UXRect outlineRect{
//         menuRect.left   + 0.5f,
//         menuRect.top    + 1.5f,
//         menuRect.right  - 0.5f,
//         menuRect.bottom - 1.5f
//     };
//
//     canvas->DrawRoundRect(menuRect, cornerR, cornerR, makePaint(theme.outlineColor, true, 1.0f, true));
//     canvas->DrawRoundRect(outlineRect, cornerR, cornerR, makePaint(theme.bgColor, false, 1.0f, true));
//
//     float yCursor = top + padY;
//     for (const auto& item : kItems) {
//         UXRect rowRect{left + 4.0f, yCursor, left + menuWidth - 4.0f, yCursor + itemHeight};
//
//         bool hovered = item.enabled &&
//                        cursorPos.x >= rowRect.left && cursorPos.x <= rowRect.right &&
//                        cursorPos.y >= rowRect.top  && cursorPos.y <= rowRect.bottom;
//
//         if (hovered) {
//             canvas->DrawRoundRect(rowRect, 4.0f, 4.0f, makePaint(theme.hoverColor, true, 1.0f, true));
//         }
//
//         GUIPaint textPaint = makePaint(item.enabled ? theme.textColor : theme.disabledTextColor, true, 1.0f, true);
//         float textY = yCursor + itemHeight * 0.65f;
//
//         canvas->DrawTextString(item.label, font, Vec2{left + padX, textY}, textPaint);
//
//         yCursor += itemHeight;
//
//         if (item.separatorAfter) {
//             float sepY = yCursor + sepHeight * 0.5f;
//             canvas->DrawLine(
//                 Vec2{left + 8.0f, sepY},
//                 Vec2{left + menuWidth - 8.0f, sepY},
//                 makePaint(theme.separatorColor, false, 1.0f, false)
//             );
//             yCursor += sepHeight;
//         }
//     }
//
//     canvas->Restore();
// }

void bnWindowTitlebar::Update()
{
    if (!config.enabled) return;

#ifdef WIN32
    if (llpMMI) {
        updateLPMMI(llpMMI);
        RECT clientRect;
        GetClientRect(window.handle, &clientRect);
        int width = clientRect.right;

        if (llpMMI->ptMinTrackSize.x > width) {
            // call resize
            DWORD style = GetWindowLong(window.handle, GWL_STYLE);
            DWORD exStyle = GetWindowLong(window.handle, GWL_EXSTYLE);
            RECT wndRect = { 0, 0, llpMMI->ptMinTrackSize.x, llpMMI->ptMinTrackSize.y };
            AdjustWindowRectEx(&wndRect, style, FALSE, exStyle);

            int newWidth = wndRect.right - wndRect.left;
            int newHeight = wndRect.bottom - wndRect.top;

            // Apply new size, keep top-left position
            SetWindowPos(window.handle, nullptr, 0, 0, newWidth, newHeight,
                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }

        llpMMI = nullptr;
    }
#else
    // updateLPMMI(llpMMI); - todo!
#endif

    if (tbElement) tbElement->update(gDeltaTimes[window.handle]);

    if (config.properties == HIDEUNFOCUS) {
        if (!dragging)
        {
            WindowPoint pt = windowUtilities::getCursorPositionFromWindowSpace(window.handle);
            WindowRect winRect = win32_titlebar_rect(true);
            atTop = windowUtilities::isPointInRect(&winRect, pt);
            auto now = std::chrono::steady_clock::now();

            if (atTop || !mouseLeft) {
                if (!cursorOnTop) {
                    cursorEnterTime = now;
                    cursorOnTop = true;
                }

                auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(now - cursorEnterTime).count();
                if (diff > 155) {
                    isHidden = false;
                }
            }
            else {
                if (cursorOnTop) {
                    cursorLeaveTime = now;
                    cursorOnTop = false;
                }

                auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(now - cursorLeaveTime).count();
                if (diff > 255) {
                    isHidden = true;
                }
            }
        }
    }
    else if (config.properties == HIDEALWAYS) {
        isHidden = true;
    }
    else if (config.properties == SHOWN) {
        isHidden = false;
    }

    UpdateHidePos();

    if (isHidden && hideOffset == 1.0f) {
        return; // Waste of resources
    }

    std::wstring title = window.configuration->title;
    // An application must be stable enough to not get the frozenProcess trigger
    // The text will stay for 5 more frames to ensure that the text won't disappear
    // If the application's still unstable.
    if (window.frozenProcess || framesAfterFrozen < 5) {
        framesAfterFrozen = 0;
        title.append(L" (Not Responding)");
    }
    if (!window.frozenProcess && framesAfterFrozen < 5) {
        framesAfterFrozen++;
    }

    windowUtilities::setTitle(window.handle, title.c_str());
    this->title = title;
    // SetWindowTextW(window.handle, title.c_str());
#ifdef WIN32
    auto crBorderColor = RGB(config.borderColor.r, config.borderColor.g, config.borderColor.b);
    DwmSetWindowAttribute(
        window.handle,
        DWMWA_BORDER_COLOR,
        &crBorderColor,
        sizeof(crBorderColor)
    );
#endif

    // HoverFadeState oldMin = minimizeFade;
    // HoverFadeState oldMax = maximizeFade;
    // HoverFadeState oldClose = closeFade;
    //
    // UpdateFade(minimizeFade);
    // UpdateFade(maximizeFade);
    // UpdateFade(closeFade);
    //
    // // if (!hasChanged()) return;
    // titleBarCache.lastRect = title_bar_rect;
    // titleBarCache.lastSysButtons = config.sysButtons;
    // lastLogoPtr = window.configuration->logo->getDataPtr()->data();
    // titleBarCache.lastTitle = title;
    // titleBarCache.lastMinimizeAlpha = minimizeFade.alpha;
    // titleBarCache.lastMaximizeAlpha = maximizeFade.alpha;
    // titleBarCache.lastCloseAlpha = closeFade.alpha;
    // titleBarCache.lastPressedButton = title_bar_pressed_button;

    WindowRect title_bar_rect = win32_titlebar_rect();
    UXRect titleBarUXRect = {(float)title_bar_rect.left, (float)title_bar_rect.top, (float)title_bar_rect.right, (float)title_bar_rect.bottom};
    auto surface = renderer->createFrameSurface(titleBarUXRect);
    auto canvas = surface->GetCanvas();
    if (!canvas) return;
    if (!tbElement) tbElement = std::make_unique<titlebarElement>(canvas, this);
    tbElement->changeCanvas(canvas);
    // if (!titlebarElements.contains(canvas))
    // {
    //     titlebarElements[canvas] = std::make_unique<titlebarElement>(canvas, this);
    // }
    // titlebarElements[canvas]->update(gDeltaTimes[window.handle]);
    // titlebarElements[canvas]->render();
    tbElement->render();
    // if (!canvas->hasElement("titlebar")) canvas->addIDElement<titlebarElement>("titlebar", this);

  //   Color4f title_bar_color(config.backgroundColor.r, config.backgroundColor.g, config.backgroundColor.b);
  //   Color4f title_bar_hover_color(config.buttonHoverColor.r, config.buttonHoverColor.g, config.buttonHoverColor.b);
  //   Color4f title_bar_hover_pressed_color(config.buttonPressedColor.r,  config.buttonPressedColor.g, config.buttonPressedColor.b);
  //
  //   canvas->DrawRect(titleBarUXRect, { { config.backgroundColor.r / 255, config.backgroundColor.g / 255, config.backgroundColor.b / 255, 1} });
  //   CustomTitleBarButtonRects button_rects = win32_get_title_bar_button_rects(&title_bar_rect);
  //
  //   uint dpi = windowUtilities::getDPIOfWindow(window.handle);
  //   int icon_dimension = win32_dpi_scale(10, dpi);
  //
  //   if (config.sysButtons & SysButtonFlags::MINIMIZE) {
  //       if (minimizeFade.alpha > 0.0f) {
  //           Color4f c = BlendColor(
  //               title_bar_pressed_button == CustomTitleBarPressedButton_Minimize
  //               ? title_bar_hover_pressed_color
  //               : title_bar_hover_color,
  //               minimizeFade.alpha);
  //
  //           UXRect r = {
  //               (float)button_rects.minimize.left,
  //               (float)button_rects.minimize.top,
  //               (float)button_rects.minimize.right,
  //               (float)button_rects.minimize.bottom
  //           };
  //
  //           canvas->DrawRect(r, makePaint(c));
  //       }
  //
  //       WindowRect icon_rect_min;
  //       icon_rect_min.right = icon_dimension;
  //       icon_rect_min.bottom = 1;
  //       win32_center_rect_in_rect(&icon_rect_min, &button_rects.minimize);
  //
  //       UXRect iconRect = {
  //           (float)icon_rect_min.left,
  //           (float)icon_rect_min.top,
  //           (float)icon_rect_min.right,
  //           (float)icon_rect_min.bottom
  //       };
  //
  //       Color4f textCol{1, 1,1};
  //       canvas->DrawRect(iconRect, makePaint(textCol));
  //   }
  //
  //
  //
  //   // Maximize button
  //   if (config.sysButtons & SysButtonFlags::MAXIMIZE) {
  //       if (maximizeFade.alpha > 0.0f) {
  //           Color4f c = BlendColor(
  //               title_bar_pressed_button == CustomTitleBarPressedButton_Maximize
  //               ? title_bar_hover_pressed_color
  //               : title_bar_hover_color,
  //               maximizeFade.alpha);
  //
  //           UXRect r = {
  //               (float)button_rects.maximize.left,
  //               (float)button_rects.maximize.top,
  //               (float)button_rects.maximize.right,
  //               (float)button_rects.maximize.bottom
  //           };
  //           canvas->DrawRect(r, makePaint(c));
  //       }
  //
  //       WindowRect icon_rect_max;
  //       icon_rect_max.right = icon_dimension;
  //       icon_rect_max.bottom = icon_dimension;
  //       win32_center_rect_in_rect(&icon_rect_max, &button_rects.maximize);
  //
  //       UXRect iconRect = {
  //           (float)icon_rect_max.left,
  //           (float)icon_rect_max.top,
  //           (float)icon_rect_max.right,
  //           (float)icon_rect_max.bottom
  //       };
  //
  //       if (win32_window_is_maximized()) {
  //           UXRect maxBtnRect{
  //               static_cast<float>(button_rects.maximize.left),
  //               static_cast<float>(button_rects.maximize.top),
  //               static_cast<float>(button_rects.maximize.right),
  //               static_cast<float>(button_rects.maximize.bottom)
  //           };
  //           canvas->Save();
  //           canvas->ClipRect(maxBtnRect); // Clip to fix bug where rect overlapped everything and looks out of place.
  //
  //           UXRect maximizedRect = UXRect::FromXYWH(
  //               (float)icon_rect_max.left + 2,
  //               (float)icon_rect_max.top - 2,
  //               (float)(icon_rect_max.right - icon_rect_max.left),
  //               (float)(icon_rect_max.bottom - icon_rect_max.top));
  //
  //           canvas->DrawRect(maximizedRect, makePaint({1,1,1}, false, 1.0f, false));
  //
  //           Color4f bColor2 = BlendColor(
  //               title_bar_hovered_button == CustomTitleBarHoveredButton_Maximize
  //               ? title_bar_hover_color
  //               : title_bar_color,
  //               1.0f);
  //
  //           Color4f fillCol = (title_bar_pressed_button == CustomTitleBarPressedButton_Maximize)
  //                            ? title_bar_hover_pressed_color : bColor2;
  //
  //           canvas->DrawRect(iconRect, makePaint(fillCol));
  //           canvas->Restore();
  //       }
  //
  //       if (title_bar_pressed_button == CustomTitleBarPressedButton_Maximize) {
  //           canvas->DrawRect(iconRect, makePaint({1,1,1}));
  //       }
  //
  //       canvas->DrawRect(iconRect, makePaint({1,1,1}, false, 1.0f, false));
  //   }
  //
  //   // Close button
  //   if (config.sysButtons & SysButtonFlags::CLOSE) {
  //       if (closeFade.alpha > 0.0f) {
  //           Color4f c = BlendColor(
  //               title_bar_pressed_button == CustomTitleBarPressedButton_Close
  //               ? Color4f{config.closeButtonPressedColor.r,
  //                   config.closeButtonPressedColor.g,
  //                   config.closeButtonPressedColor.b}
  //               : Color4f{config.closeButtonColor.r,
  //                   config.closeButtonColor.g,
  //                   config.closeButtonColor.b},
  //               closeFade.alpha);
  //
  //           UXRect r = {
  //               (float)button_rects.close.left,
  //               (float)button_rects.close.top,
  //               (float)button_rects.close.right,
  //               (float)button_rects.close.bottom
  //           };
  //
  //           canvas->DrawRect(r, makePaint(c));
  //       }
  //
  //       WindowRect icon_rect_close;
  //       icon_rect_close.right = icon_dimension;
  //       icon_rect_close.bottom = icon_dimension;
  //       win32_center_rect_in_rect(&icon_rect_close, &button_rects.close);
  //
  //       GUIPaint pen = makePaint({1,1,1}, true, 1.5f, false);
  //       canvas->DrawLine(
  //           {(float)icon_rect_close.left, (float)icon_rect_close.top},
  //           {(float)icon_rect_close.right, (float)icon_rect_close.bottom},
  //           pen);
  //
  //       canvas->DrawLine(
  //           {(float)icon_rect_close.left, (float)icon_rect_close.bottom},
  //           {(float)icon_rect_close.right, (float)icon_rect_close.top},
  //           pen);
  //   }
  //
  //   GUIPaint textPaint;
  //   textPaint.color = {1,1,1};
  //   textPaint.isAntiAlias = true;
  //
  //   int icon_right = !window.hIcon ? 5 : 5 + 32 + win32_dpi_scale(5, dpi);
  //   int button_left = button_rects.getFirstAvailable().left - win32_dpi_scale(5, dpi);
  //   if (button_left < 0) button_left = title_bar_rect.right - win32_dpi_scale(5, dpi);
  //   int logo_width = window.hIcon ? 32 + win32_dpi_scale(5, dpi) : 0;
  //   int text_left = 5 + logo_width;  // leave margin + logo
  //   int text_right = button_left;
  //   int available_width = text_right - text_left;
  //   int title_height = title_bar_rect.bottom - title_bar_rect.top;
  //
  //   // // Skia uses float for coordinates
  //   // SkRect textRect = SkRect::MakeLTRB(
  //   //     static_cast<float>(icon_right),
  //   //     static_cast<float>(title_bar_rect.top),
  //   //     static_cast<float>(button_left),
  //   //     static_cast<float>(title_bar_rect.bottom)
  //   // );
  //
  //   auto u16 = wstring_to_utf16(title);
  // //  if (textWidth > available_width) {
  //   if (titleFont->measureText(u16.c_str(), u16.size() * sizeof(char16_t), UXTextEncoding::kUTF16) > available_width) {
  //       // truncate
  //       float ellipsisWidth = titleFont->measureText(u"\u2026", sizeof(char16_t), UXTextEncoding::kUTF16);
  //       size_t len = u16.size();
  //       while (len > 0) {
  //           auto w = titleFont->measureText(u16.data(), len * sizeof(char16_t), UXTextEncoding::kUTF16);
  //           if (w + ellipsisWidth <= available_width) break;
  //           len--;
  //       }
  //
  //       // add ellipsis
  //       if (len > 0) {
  //           u16.resize(len);
  //           u16.push_back(u'\u2026');
  //       }
  //   }
  //  // }
  //
  //   UXRect bounds{};
  //   titleFont->measureText(u16.c_str(), u16.size(), UXTextEncoding::kUTF16, &bounds);
  //
  //   // Horizontal centering
  //   float textWidth = bounds.GetWidth();
  //   float x = !window.hIcon ? 4 : text_left + (available_width - textWidth) / 2.0f;
  //
  //   // Vertical centering
  //   float textHeight = bounds.GetHeight();
  //   float y = title_bar_rect.top + (title_height - textHeight) / 2.0f - bounds.top;
  //
  //   auto blob = window.fontManager.createTextBlob(
  //       u16.data(),
  //       u16.size() * sizeof(char16_t),
  //       titleFont,
  //       UXTextEncoding::kUTF16
  //   );
  //
  //   if (available_width > 15) {
  //       canvas->DrawTextBlob(blob, {x, y}, textPaint);
  //   }
  //   blob.Release();
  //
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
  //
  //   auto windowRect = UXRect::FromXYWH(0, 0, window.getWindowWidth(), window.getWindowHeight());
  //   auto surfaceWindow = renderer->createFrameSurface(windowRect);
  //   auto windowCanvas = surfaceWindow->GetCanvas();
  //
  //   WindowPoint pt = windowUtilities::getCursorPositionFromWindowSpace(window.handle);
  //   RenderTitlebarPopupMenu(windowCanvas, titleFont, config, {(float)pt.x, (float)pt.y}, window.getWindowWidth(), window.getWindowHeight(), true);

    // renderer->endframe();
  //
  //   if (renderingAsCPU)
  //   {
  //       pixelAddr = surface->GetRawPixels();
  //       pixelByteWidth = surface->GetRowBytes();
  //       pixelSize = surface->GetTotalByteSize();
  //   }

    //
    // titleBarBit.bmType = 0;  // 0 = device-independent bitmap
    // titleBarBit.bmWidth = (title_bar_rect.right - title_bar_rect.left);   // width of the bitmap
    // titleBarBit.bmHeight = (title_bar_rect.bottom - title_bar_rect.top); // height
    // titleBarBit.bmWidthBytes = rowBytes;
    // titleBarBit.bmPlanes = 1;
    // titleBarBit.bmBitsPixel = 32;
    // titleBarBit.bmBits = pixels.data();
    //
    // if (flickerEffect) {
    //     const size_t pixelCount = pixels.size() / 4; // 4 bytes per pixel
    //
    //     for (size_t i = 0; i < pixelCount; ++i) {
    //         size_t offset = i * 4;
    //         // Windows bitmaps are usually BGRA, adjust if needed
    //         pixels[offset + 0] = 255 - pixels[offset + 0]; // B
    //         pixels[offset + 1] = 255 - pixels[offset + 1]; // G
    //         pixels[offset + 2] = 255 - pixels[offset + 2]; // R
    //         // Alpha remains the same
    //         // pixels[offset + 3] = pixels[offset + 3];
    //     }
    // }
    //
    // UpdateBuffer(pixels.data(), pixels.size());

}

void bnWindowTitlebar::OnNCMouseMove()
{
    if (!config.enabled) return;
    mouseLeft = false;
    moveClickOnce = false;
    mouseOnBar = true;

    
    WindowPoint cursor_point = windowUtilities::getCursorPositionFromWindowSpace(window.handle);
    if (dragging)
    {// keep the cursor at the same position and change cursor to grab
        if (windowUtilities::isMaximized(window.handle)) windowUtilities::showWindow(window.handle);

        grabCursor = windowUtilities::createCursor(window.handle, SystemCursorShape::Hand);
        windowUtilities::setCursor(window.handle, grabCursor);
        WindowPoint currentCursorScreen = windowUtilities::getCursorPositionFromScreenSpace(window.handle);

        const long dx = static_cast<long>(currentCursorScreen.x - draggingLastPoint.x);
        const long dy = static_cast<long>(currentCursorScreen.y - draggingLastPoint.y);
        WindowRect newWindowRect = windowUtilities::getWindowRect(window.handle);
        newWindowRect.left   += dx;
        newWindowRect.top    += dy;
        newWindowRect.right  += dx;
        newWindowRect.bottom += dy;

        draggingLastPoint = currentCursorScreen;
        windowUtilities::moveWindow(window.handle, newWindowRect);
    } else
    {
        windowUtilities::setCursor(window.handle, {});
    }


    auto cursor = windowUtilities::createCursor(window.handle, SystemCursorShape::Arrow);
    windowUtilities::setCursor(window.handle, cursor);
    // HCURSOR hCursor = LoadCursor(nullptr, IDC_ARROW);
    // SetCursor(hCursor);

    WindowRect title_bar_rect = win32_titlebar_rect();
    CustomTitleBarButtonRects button_rects = win32_get_title_bar_button_rects(&title_bar_rect);

    CustomTitleBarHoveredButton new_hovered_button = CustomTitleBarHoveredButton_None;
    if (windowUtilities::isPointInRect(&button_rects.close, cursor_point)) {
        new_hovered_button = CustomTitleBarHoveredButton_Close;
    }
    else if (windowUtilities::isPointInRect(&button_rects.minimize, cursor_point)) {
        new_hovered_button = CustomTitleBarHoveredButton_Minimize;
    }
    else if (windowUtilities::isPointInRect(&button_rects.maximize, cursor_point)) {
        new_hovered_button = CustomTitleBarHoveredButton_Maximize;
    }

    // Update hover states for fade
    minimizeFade.hovered = (new_hovered_button == CustomTitleBarHoveredButton_Minimize);
    maximizeFade.hovered = (new_hovered_button == CustomTitleBarHoveredButton_Maximize);
    closeFade.hovered = (new_hovered_button == CustomTitleBarHoveredButton_Close);

    if (new_hovered_button != title_bar_hovered_button) {
            // InvalidateRect(window.handle, &button_rects.close, FALSE);
            // InvalidateRect(window.handle, &button_rects.minimize, FALSE);
            // InvalidateRect(window.handle, &button_rects.maximize, FALSE);

        title_bar_hovered_button = new_hovered_button;
    }
    window.tBarChanged = true;

    if (new_hovered_button != CustomTitleBarHoveredButton_None) {
        // TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE | TME_NONCLIENT, window.handle, 0 };
        // TrackMouseEvent(&tme);
    }

    // for (auto& element : titlebarElements | std::views::values)
    // {
    //     element->onMouseMove({static_cast<float>(cursor_point.x), static_cast<float>(cursor_point.y)});
    // }
    tbElement->onMouseMove({static_cast<float>(cursor_point.x), static_cast<float>(cursor_point.y)});
}

void bnWindowTitlebar::OnMouseMove()
{
    // for (auto& element : titlebarElements | std::views::values)
    // {
    //     element->onMouseLeave();
    // }
    tbElement->onMouseLeave();
    mouseLeft = true;
    if (dragging)
    {
        return OnNCMouseMove();
    }
    moveClickOnce = false;
    mouseOnBar = false;
    if (!config.enabled) return;

    if (title_bar_hovered_button != CustomTitleBarHoveredButton_None) {
        title_bar_hovered_button = CustomTitleBarHoveredButton_None;
        minimizeFade.hovered = false;
        maximizeFade.hovered = false;
        closeFade.hovered = false;
    }
    if (title_bar_pressed_button != CustomTitleBarPressedButton_None) {
        title_bar_pressed_button = CustomTitleBarPressedButton_None;
    }


}

void bnWindowTitlebar::OnMouseUp()
{
    if (dragging) dragging = false;
}

int bnWindowTitlebar::OnNCMouseButtonDown()
{
    if (!config.enabled) return 1;
    dragging = true;
    draggingLastPoint = windowUtilities::getCursorPositionFromScreenSpace(window.handle);
    if (title_bar_hovered_button != CustomTitleBarHoveredButton_None) {
        moveClickOnce = false;
        if (title_bar_hovered_button == CustomTitleBarHoveredButton_Close) {
            title_bar_pressed_button = CustomTitleBarPressedButton_Close;
        }
        if (title_bar_hovered_button == CustomTitleBarHoveredButton_Minimize) {
            title_bar_pressed_button = CustomTitleBarPressedButton_Minimize;
        }
        if (title_bar_hovered_button == CustomTitleBarHoveredButton_Maximize) {
            title_bar_pressed_button = CustomTitleBarPressedButton_Maximize;
        }
     
        return 0;
    } else
    {
        if (moveClickOnce)
        {
            if (windowUtilities::isMaximized(window.handle))
            {
                windowUtilities::showWindow(window.handle);
            }
            else windowUtilities::maximizeWindow(window.handle);

            moveClickOnce = false;
        } else moveClickOnce = true;
    }

    // InvalidateRect(window.handle, NULL, FALSE);
    title_bar_pressed_button = CustomTitleBarPressedButton_None;
    window.tBarChanged = true;
    return 1;
}

void bnWindowTitlebar::OnNCMouseButtonUp()
{
    if (!config.enabled) return;
    dragging = false;
    title_bar_pressed_button = CustomTitleBarPressedButton_None;
    window.firstFrame = true;
    // InvalidateRect(window.handle, NULL, FALSE);

    if (title_bar_hovered_button == CustomTitleBarHoveredButton_Close) {
        // PostMessageW(window.handle, WM_CLOSE, 0, 0);
        windowUtilities::SendMessage(window.handle, WindowMessages::MSG_CLOSE);
        return;
    }
    else if (title_bar_hovered_button == CustomTitleBarHoveredButton_Minimize) {
        windowUtilities::minimizeWindow(window.handle);
        // ShowWindow(window.handle, SW_MINIMIZE);
        return;
    }
    else if (title_bar_hovered_button == CustomTitleBarHoveredButton_Maximize) {
        // int mode = win32_window_is_maximized() ? SW_NORMAL : SW_MAXIMIZE;
        if (win32_window_is_maximized())
        {
            windowUtilities::showWindow(window.handle);
        } else
        {
            windowUtilities::maximizeWindow(window.handle);
        }

        // ShowWindow(window.handle, mode);
        return;
    }

}

void bnWindowTitlebar::OnNCRMouseButtonUp(i64 l_param)
{
    WindowPoint cursor_point = windowUtilities::getCursorPositionFromWindowSpace(window.handle);
    // for (auto& element : titlebarElements | std::views::values)
    // {
    //     element->onMouseRelease({static_cast<float>(cursor_point.x), static_cast<float>(cursor_point.y)}, 3);
    // }
    tbElement->onMouseRelease({static_cast<float>(cursor_point.x), static_cast<float>(cursor_point.y)}, 3);

    //
    // todo!
    // if (!config.enabled) return;
    // BOOL isMaximized = IsZoomed(window.handle);
    // MENUITEMINFO menu_item_info = {};
    // menu_item_info.cbSize = sizeof(menu_item_info);
    // menu_item_info.fMask = MIIM_STATE;
    //
    // HMENU sys_menu = GetSystemMenu(window.handle, false);
    //
    // // First, check if our item already exists by scanning for the label
    // const UINT_PTR customItemID = 1; // use a unique, harmless ID
    // MENUITEMINFOW mii = {};
    // mii.cbSize = sizeof(mii);
    // mii.fMask = MIIM_STRING;
    // wchar_t buffer[256];
    // mii.dwTypeData = buffer;
    // mii.cch = ARRAYSIZE(buffer);
    //
    // bool found = false;
    // for (int i = 0; GetMenuItemInfoW(sys_menu, i, TRUE, &mii); ++i) {
    //     if (wcscmp(buffer, L"--- BORA ---") == 0) {
    //         found = true;
    //         break;
    //     }
    // }
    //
    // if (!found) {
    //     InsertMenuW(sys_menu, 0, MF_BYPOSITION | MF_STRING | MF_DISABLED, customItemID, L"--- BORA ---");
    // }
    //
    // set_menu_item_state(sys_menu, &menu_item_info, SC_RESTORE, isMaximized);
    // set_menu_item_state(sys_menu, &menu_item_info, SC_MOVE, !isMaximized);
    // set_menu_item_state(sys_menu, &menu_item_info, SC_SIZE, !isMaximized);
    // set_menu_item_state(sys_menu, &menu_item_info, SC_MINIMIZE, (config.sysButtons & SysButtonFlags::MINIMIZE) != 0);
    // set_menu_item_state(sys_menu, &menu_item_info, SC_MAXIMIZE, (config.sysButtons & SysButtonFlags::MAXIMIZE) != 0 && !isMaximized);
    // set_menu_item_state(sys_menu, &menu_item_info, SC_CLOSE, (config.sysButtons & SysButtonFlags::CLOSE) != 0);
    // BOOL result = TrackPopupMenu(sys_menu, TPM_RETURNCMD, GET_X_PARAM(l_param), GET_Y_PARAM(l_param), 0, window.handle, NULL);
    // if (result != 0) {
    //     PostMessage(window.handle, WM_SYSCOMMAND, result, 0);
    // }
}

#if defined(_WIN32)

i64 bnWindowTitlebar::OnNCHitTest(i64 l_param)
{
    if (!config.enabled) return HTTRANSPARENT;
    if (title_bar_hovered_button == CustomTitleBarHoveredButton_Maximize) {
        return HTMAXBUTTON;
    }

    uint dpi = windowUtilities::getDPIOfWindow(window.handle);
    int frame_y = GetSystemMetricsForDpi(SM_CYFRAME, dpi);
    int padding = GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
    POINT cursor_point = { GET_X_PARAM(l_param), GET_Y_PARAM(l_param) };
    ScreenToClient(window.handle, &cursor_point);

    if (!win32_window_is_maximized() && cursor_point.y > 0 && cursor_point.y < frame_y + padding) {
        return HTTOP;
    }

    if (cursor_point.y < win32_titlebar_rect().bottom) {
        return HTCAPTION;
    }
    return HTCLIENT;
}


void bnWindowTitlebar::OnNCCalcResult(LPARAM l_param)
{
    //  if (!config.enabled) return;
    UINT dpi = GetDpiForWindow(window.handle);

    int frame_x = GetSystemMetricsForDpi(SM_CXFRAME, dpi);
    int frame_y = GetSystemMetricsForDpi(SM_CYFRAME, dpi);
    int padding = GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);

    NCCALCSIZE_PARAMS* params = (NCCALCSIZE_PARAMS*)l_param;
    RECT* requested_client_rect = params->rgrc;

    requested_client_rect->right -= frame_x + padding;
    requested_client_rect->left += frame_x + padding;
    requested_client_rect->bottom -= frame_y + padding;

    if (win32_window_is_maximized()) {
        requested_client_rect->top += padding;
    }
}
#elif defined(__linux__)
HitTestResult bnWindowTitlebar::OnNCHitTest(i64 lParam)
{
    if (!config.enabled) {
        return HitTestResult::Nowhere; // Equivalent to HTTRANSPARENT / pass-through
    }

    // On Linux, titlebar buttons are usually handled via standard mouse events,
    // but if you need a hit-test override for the maximize button:
    if (title_bar_hovered_button == CustomTitleBarHoveredButton_Maximize) {
        return HitTestResult::Caption; // Or handle as client/button event
    }


    int caption_height = win32_titlebar_rect().GetHeight();
    auto rect = windowUtilities::getWindowRect(window.handle);
    auto cursorPointer = windowUtilities::getCursorPositionFromScreenSpace(window.handle);
    return PerformHitTest(cursorPointer.x, cursorPointer.y, rect.GetWidth(), rect.GetHeight(), /*borderMargin=*/6, caption_height);
}

void bnWindowTitlebar::OnNCCalcResult(i64 l_param)
{
   return;
}

#endif

void bnWindowTitlebar::OnGetMaxInfo(i64 l_param)
{
    if (!config.enabled) return;

#ifdef WIN32
    LPMINMAXINFO lpMMI = (LPMINMAXINFO)l_param;
    updateLPMMI(lpMMI);

    llpMMI = lpMMI;
#endif
    //todo

    return;

}

void bnWindowTitlebar::OnNCMouseLeave()
{
    // if (auto surface = renderer->getLastFrameSurface())
    // {
    //     if (titlebarElements.contains(surface->GetCanvas()))
    //     {
    //         titlebarElements[surface->GetCanvas()]->onMouseLeave();
    //     }
    // }
    if (!config.enabled) return;
    if (title_bar_hovered_button != CustomTitleBarHoveredButton_None) {
        title_bar_hovered_button = CustomTitleBarHoveredButton_None;
        title_bar_pressed_button = CustomTitleBarPressedButton_None;
        window.updateAll = true;
        minimizeFade.hovered = false;
        maximizeFade.hovered = false;
        closeFade.hovered = false;
    }
    mouseLeft = true;
}

Color4f bnWindowTitlebar::BlendColor(Color4f baseColor, float alpha)
{
    return {baseColor.red, baseColor.green, baseColor.blue, alpha};
}

WindowRect bnWindowTitlebar::win32_fake_shadow_rect(SysHandle handle)
{
    // wtf is the point of this?
    // WindowRect rect = windowUtilities::getWindowRect(handle);
    // rect.bottom = rect.top + WIN32_FAKE_SHADOW_HEIGHT;
    // return rect;

    return {};
}

// void bnWindowTitlebar::set_menu_item_state(HMENU menu, MENUITEMINFO* menuItemInfo, UINT item, bool enabled)
// {
//     menuItemInfo->fState = enabled ? MF_ENABLED : MF_DISABLED;
//     SetMenuItemInfo(menu, item, false, menuItemInfo);
// }

void bnWindowTitlebar::UpdateFade(HoverFadeState& state, const float speed)
{
    if (state.hovered) {
        if (state.alpha < 1.0f)
            state.alpha = std::min(1.0f, state.alpha + (speed * gDeltaTimes[window.handle]));
    }
    else {
        if (state.alpha > 0.0f)
            state.alpha = std::max(0.0f, state.alpha - (speed * gDeltaTimes[window.handle]));
    }

    return;
}

int bnWindowTitlebar::win32_dpi_scale(int value, uint dpi)
{
    return (int)((float)value * dpi / 96);
}

void bnWindowTitlebar::win32_center_rect_in_rect(WindowRect* to_center, const WindowRect* outer_rect)
{
    int to_width = to_center->right - to_center->left;
    int to_height = to_center->bottom - to_center->top;
    int outer_width = outer_rect->right - outer_rect->left;
    int outer_height = outer_rect->bottom - outer_rect->top;

    int padding_x = (outer_width - to_width) / 2;
    int padding_y = (outer_height - to_height) / 2;

    to_center->left = outer_rect->left + padding_x;
    to_center->top = outer_rect->top + padding_y;
    to_center->right = to_center->left + to_width;
    to_center->bottom = to_center->top + to_height;
}

bool bnWindowTitlebar::hasChanged()
{
    bool needsRedraw =  false;
    WindowRect title_bar_rect = win32_titlebar_rect();
    std::wstring title = window.configuration->title;
    if (window.frozenProcess) {
        title.append(L" (Not Responding)");
    }

    if(title_bar_pressed_button != titleBarCache.lastPressedButton) needsRedraw = true;
    if (title_bar_rect != titleBarCache.lastRect) needsRedraw = true;
    if (title != titleBarCache.lastTitle) needsRedraw = true;
    if (lastLogoPtr != window.configuration->logo->getDataPtr()->data()) needsRedraw = true;
    if (minimizeFade.alpha != titleBarCache.lastMinimizeAlpha) needsRedraw = true;
    if (maximizeFade.alpha != titleBarCache.lastMaximizeAlpha) needsRedraw = true;
    if (closeFade.alpha != titleBarCache.lastCloseAlpha) needsRedraw = true;
    if (config.sysButtons != titleBarCache.lastSysButtons) needsRedraw = true;
    if (hideOffset > 0 && hideOffset < 1) needsRedraw = true;
    if (window.updateAll) needsRedraw = true;

    changed = needsRedraw;

    return needsRedraw;
}

inline bnWindowTitlebar::CustomTitleBarButtonRects bnWindowTitlebar::win32_get_title_bar_button_rects(const WindowRect* title_bar_rect)
{
    //UINT dpi = GetDpiForWindow(window.handle);
    //CustomTitleBarButtonRects button_rects;
    //int button_width = win32_dpi_scale(47, dpi);
    //button_rects.close = *title_bar_rect;
    //button_rects.close.top += WIN32_FAKE_SHADOW_HEIGHT;

    //button_rects.close.left = button_rects.close.right - button_width;
    //button_rects.maximize = button_rects.close;
    //button_rects.maximize.left -= button_width;
    //button_rects.maximize.right -= button_width;
    //button_rects.minimize = button_rects.maximize;
    //button_rects.minimize.left -= button_width;
    //button_rects.minimize.right -= button_width;
    //return button_rects;

    uint dpi = windowUtilities::getDPIOfWindow(window.handle);
    CustomTitleBarButtonRects button_rects{};
    int button_width = win32_dpi_scale(47, dpi);

    // Start at the right edge of the title bar
    WindowRect current = *title_bar_rect;
    current.top += 1; //WIN32_FAKE_SHADOW_HEIGHT;
    current.left = current.right - button_width;

    // Helper lambda to assign and move left
    auto assign_button = [&](WindowRect& dest) {
        dest = current;
        // Move one button left
        current.right -= button_width;
        current.left -= button_width;
        };

    
    if (config.sysButtons & SysButtonFlags::CLOSE) {
        assign_button(button_rects.close);
    }
    if (config.sysButtons & SysButtonFlags::MAXIMIZE) {
        assign_button(button_rects.maximize);
    }
    if (config.sysButtons & SysButtonFlags::MINIMIZE) {
        assign_button(button_rects.minimize);
    }

    return button_rects;
}

bool bnWindowTitlebar::win32_window_is_maximized()
{
    return windowUtilities::isMaximized(window.handle);
    // WINDOWPLACEMENT placement = { 0 };
    // placement.length = sizeof(WINDOWPLACEMENT);
    // if (GetWindowPlacement(window.handle, &placement)) {
    //     return placement.showCmd == SW_SHOWMAXIMIZED;
    // }
    return false;
}

WindowRect bnWindowTitlebar::win32_titlebar_rect(bool noHideOffset)
{
#ifdef WIN32
    WindowSize title_bar_size = win32Window::getThemePartSize(window.handle, L"WINDOW", WP_CAPTION, CS_ACTIVE);
#else
    WindowSize title_bar_size = {
        .cx = 0, // Fits window width automatically
        .cy = 32
    };
#endif

    u8 dpi = windowUtilities::getDPIOfWindow(window.handle);
    const int top_and_bottom_borders = 2;
    int height = win32_dpi_scale(title_bar_size.cy, dpi) + top_and_bottom_borders;

    WindowRect rect = windowUtilities::getWindowRect(window.handle);


    const long originX = rect.left;
    const long originY = rect.top;

    rect.left = 0;
    rect.top = 0;
    rect.right -= originX;

    if (noHideOffset) {
        rect.bottom = height;
    } else {
        const int offset = static_cast<int>(height * hideOffset);
        rect.bottom = height - offset;
    }


    
    return rect;
}

float EaseInOut(float t) {
    return t * t * (3.0f - 2.0f * t); // smoothstep
}

float EaseInOutOpposite(float t) {
    return 1.0f - EaseInOut(1.0f - t);
}


void bnWindowTitlebar::UpdateHidePos()
{
    float target = isHidden ? 1.0f : 0.0f;

    // Move progress toward target
    if (isHidden && animProgress < 1.0f) {
        animProgress = std::min(animProgress + gDeltaTimes[window.handle] / animDuration, 1.0f);
        hideOffset = EaseInOut(animProgress);
    }
    else if (!isHidden && animProgress > 0.0f) {
        animProgress = std::max((float)(animProgress - gDeltaTimes[window.handle] / animDuration * 1.5), 0.0f);
        hideOffset = EaseInOutOpposite(animProgress);
    }

    // Apply easing curve
  
}
#ifdef WIN32
void bnWindowTitlebar::updateLPMMI(LPMINMAXINFO lpMMI)
{
    auto titleRect = win32_titlebar_rect();

    if (!lpMMI) return;

    lpMMI->ptMinTrackSize.y = (titleRect.bottom - titleRect.top) * 2;

    CustomTitleBarButtonRects button_rects = win32_get_title_bar_button_rects(&titleRect);

    if ((config.sysButtons & SysButtonFlags::MAXIMIZE) == 0) {
        lpMMI->ptMinTrackSize.x = window.configuration->width;
        lpMMI->ptMinTrackSize.y = window.configuration->height;
        lpMMI->ptMaxTrackSize.x = window.configuration->width;
        lpMMI->ptMaxTrackSize.y = window.configuration->height;
    }
    else {

        int pHValue = 80 * button_rects.totalAvailable();
        int pTValue = 60 * button_rects.totalAvailable();

        // Set minimum size
        if (window.hIcon != nullptr) lpMMI->ptMinTrackSize.x = pHValue; // Texts go in reverse beyond this limit, and it may glitch with the ICON with the ICON, so i added a limit
        else if (window.configuration->title.empty()) lpMMI->ptMinTrackSize.x = pTValue;
        else {
            SIZE textSize = {};
            HDC hdc = GetDC(window.handle);
            LOGFONT logical_font;
            SystemParametersInfoForDpi(SPI_GETICONTITLELOGFONT, sizeof(logical_font), &logical_font, false, GetDpiForWindow(window.handle));

            HFONT theme_font = CreateFontIndirect(&logical_font);
            HFONT hFontOld = (HFONT)SelectObject(hdc, theme_font);

            sWstring titleCut = window.configuration->title;
            if (titleCut.length() > 15) {
                titleCut = titleCut.substr(0, 15); // keep only first 15 chars
            }

            GetTextExtentPoint32(hdc, titleCut.c_str(), (int)titleCut.length(), &textSize);
            SelectObject(hdc, hFontOld);
            ReleaseDC(window.handle, hdc);

            int padding = 241;

            lpMMI->ptMinTrackSize.x = textSize.cx + padding;

            if (lpMMI->ptMinTrackSize.x < 241) {
                lpMMI->ptMinTrackSize.x = 241;
            }
        }
    }
}
#else
void bnWindowTitlebar::updateLPMMI(WindowMinMaxInfo info)
{
#ifdef __linux__
 linuxWindow::setLPMMI(window.handle, info);
#endif
}
#endif
//
// void bnWindowTitlebar::RenderFrame(bnGraphics* graphics, GraphicsAdvanced* advanced, GraphicAdvancedCommandList* list,
//     ResourceHandle<IInputLayout>* inputLayout,
//     ResourceHandle<ISamplerState>* samplerState,
//     ResourceHandle<IBlendState>* blending,
//     ResourceHandle<IRasterizerState>* rast,
//     ResourceHandle<IDepthStencilState>* depth,ResourceHandle<ICommandPool>* copyTexturePool,
//     ResourceHandle<IShader>* vertexShader,
//     ResourceHandle<IShader>* pixelShader, ResourceHandle<IViewPort>* viewport,
//     ResourceHandle<IDescriptorPool>* dPool,
//     ResourceHandle<IDescriptorSetLayout>* dSetLayout
// )
// {
//     graphics->PushGroup("Title Bar Render");
//     bool changed = this->changed;
//
//     if (changed) {
//         graphics->ReleaseTexture(&titleBarTexture);
//         graphics->ReleaseBuffer(&titleBarVertice);
//     }
//
//     auto title_bar_rect = win32_titlebar_rect();
//
//     if (title_bar_rect.GetWidth() == 0) return;
//
//     if (config.enabled) {
//     bool exists = titleBarTexture.Exists();
//     if (!exists && changed) {
//         TextureDesc tbDesc;
//         tbDesc.format = window.choice == VULKAN ? TextureFormat::BGRA8_UNorm_SRGB : TextureFormat::BGRA8_UNorm;
//         tbDesc.width = title_bar_rect.GetWidth();
//         tbDesc.height = title_bar_rect.GetHeight();
//         tbDesc.widthBytes = pixelByteWidth;
//         tbDesc.CpuAccessWrite = true;
//
//         graphics->CreateTexture(tbDesc, nullptr, &titleBarTexture);
//
//     }
//
//
//         if (!titleBarVertice.Exists() && changed) {
//             WindowRect rect = windowUtilities::getWindowRect(window.handle);
//
//             float aspectRatio = (float)title_bar_rect.GetHeight() / ((rect.bottom - rect.top) - (float)(title_bar_rect.bottom - title_bar_rect.top));
//             float titlebarRatio = (float)title_bar_rect.GetHeight() / ((rect.bottom - rect.top) - (float)(title_bar_rect.bottom - title_bar_rect.top));
//
//             Vertex vertices[] = {
//                 { -1.0f, 1.0f,                          0.0f, 0.0f, 0.0f }, // top-left
//                 {  1.0f, 1.0f,                          0.0f, 1.0f, 0.0f }, // top-right
//                 { -1.0f, (1.0f - 2.0f * titlebarRatio), 0.0f, 0.0f, 1.0f }, // bottom-left
//                 {  1.0f, (1.0f - 2.0f * titlebarRatio), 0.0f, 1.0f, 1.0f }, // bottom-right
//             };
//
//             BufferDesc tbBufferDesc;
//             tbBufferDesc.type = BufferType::Vertex;
//             tbBufferDesc.size = std::size(vertices);
//             tbBufferDesc.byteWidth = sizeof(Vertex) * std::size(vertices);
//             tbBufferDesc.stride = sizeof(Vertex);
//             tbBufferDesc.dynamic = false;
//
//             graphics->CreateBuffer(tbBufferDesc, &vertices, &titleBarVertice);
//         }
//
//     }
//
//
//     if (changed) {
//         BufferDesc stagingDesc = {};
//         stagingDesc.size = pixelByteWidth * title_bar_rect.GetHeight() * 4;
//         stagingDesc.type = BufferType::Staging;
//
//         if (!stagingBuffer.Exists()) graphics->CreateBuffer(stagingDesc, nullptr, &stagingBuffer);
//         advanced->MapBufferMemory(&stagingBuffer, &data);
//
//         for (int y = 0; y < title_bar_rect.GetHeight(); ++y) {
//             MemoryCommands::Copy(advanced->getCommands(),
//                 &data,
//                 pixelAddr + y * pixelByteWidth,
//                 pixelByteWidth,
//                 y * pixelByteWidth);
//         }
//
//         advanced->UnmapBufferMemory(&stagingBuffer);
//
//         BufferImageCopyDesc region{};
//         region.imageSubresource.aspectMask = IMAGE_ASPECT_COLOR_BIT;
//         region.imageSubresource.layerCount = 1;
//
//         region.imageOffset = { 0, 0, 0 };
//         region.imageExtent = {
//             static_cast<uint32_t>(title_bar_rect.GetWidth()),
//             static_cast<uint32_t>(title_bar_rect.GetHeight()),
//             1
//         };
//
//         auto poolCommand = advanced->BeginSingleTimeCommands(copyTexturePool);
//         advanced->CopyBufferToImage(poolCommand, &stagingBuffer, &titleBarTexture, region);
//         advanced->EndSingleTimeCommands(poolCommand);
//         graphics->ReleaseBuffer(&stagingBuffer);
//     }
//
//     if (!pipeline || !set) {
//         auto builderObj = advanced->CreatePipelineBuilder();
//         auto builder = builderObj->Get();
//
//         advanced->BuilderAddShader(builderObj, pixelShader);
//         advanced->BuilderAddShader(builderObj, vertexShader);
//         advanced->BuilderSetBlendState(builderObj, blending);
//         advanced->BuilderSetInputLayout(builderObj, inputLayout);
//         advanced->BuilderSetRasterizer(builderObj, rast);
//         advanced->BuilderSetDepthStencil(builderObj, depth);
//         advanced->BuilderSetDescriptorPool(builderObj, dPool);
//         advanced->BuilderSetDescriptorSetLayout(builderObj, dSetLayout);
//
//         pipeline = advanced->CreatePipeline(builderObj);
//         set = advanced->CreateDescriptorSet(pipeline);
//
//         changed = true;
//     }
//
//     if (changed) {
//         advanced->SetDescriptorSetTexture(set, &titleBarTexture);
//         advanced->SetDescriptorSetSamplerState(set, samplerState);
//         advanced->UpdateDescriptorSet(set);
//     }
//
//
//     list->BindViewPort(viewport);
//     list->BindScissor(viewport);
//     list->BindPipeline(pipeline);
//     list->BindDescriptorSet(set);
//     list->BindBuffer(&titleBarVertice);
//     list->Draw(PrimitiveType::TriangleStrip, 4);
//     graphics->PopGroup();
//
// }
//
// void bnWindowTitlebar::ReleaseRenderVars(IGraphicsDevice* graphics)
// {
//     if (pipeline) {
//         pipeline->Get()->Release();
//         set->DestroyHandle();
//         pipeline->DestroyHandle();
//         set = nullptr;
//         pipeline = nullptr;
//     }
//     graphics->ReleaseBuffer(titleBarVertice);
//     graphics->ReleaseTexture(titleBarTexture);
// }

