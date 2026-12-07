// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: linuxWindow.h
 * Purpose: Does the heavy lifting for native linux based window code
*/
#pragma once
// check if theres wayland/x11 support in build
#include <cstdlib>
#include "nWindow/bnWindowAbstracts.h"
#include "wayland/waylandLinuxWindow.h"
#include "x11/x11LinuxWindow.h"
#include "linuxAbstracts.h"

class linuxWindow
{
public:
 template <typename T>
    static SysHandle createWindow(T* object, bnWindowConstructorStruct* configuration, bool isChild = false) {
     auto logger = LogManager::instance().getLogger("bora.graphics.window");
        #ifndef BORA_LINUX_WINDOW_SUPPORT
        LOG_ERROR(logger) << "BORA was not built for window support!";
        return nullptr;
        #else
        SysHandle handle{};
        // if (waylandLinuxWindow::supported())
        // {
        //     handle = waylandLinuxWindow::createWindow(object, configuration, isChild);
        // }

        if (handle == nullptr)
        { // try x11
            if (!x11LinuxWindow::supported()) return nullptr;
            return x11LinuxWindow::createWindow(object, configuration, isChild);
        }

        handle->id = StringUtils::wstringToUtf8(configuration->id);
        handles.push_back(handle);
        return handle;
        #endif
    }

    static void paintBasedOnConfig(const bnWindowConstructorStruct* configuration, SysHandle handle);

    static void SendMessage(SysHandle handle, unsigned int msg, long long wParam = 0, long long lParam = 0);
    static void ReceiveMessages(SysHandle handle);

    // Gets
    static WindowRect getWindowRect(ConstSysHandle handle);
    static WindowPoint getCursorPositionFromWindowSpace(ConstSysHandle handle);
    static WindowPoint getCursorPositionFromScreenSpace(ConstSysHandle handle);

    static void setCursorPositionFromWindowSpace(ConstSysHandle handle, WindowPoint position);
    static void setCursorPositionFromScreenSpace(ConstSysHandle handle, WindowPoint position);

    static bool confineCursor(SysHandle handle, const WindowRect& bounds, ConfinedCursor& cCursor, const WindowCursor& cursor = {});
    static void unconfineCursor(SysHandle handle, ConfinedCursor& cCursor);

    static u8 getDPIOfWindow(ConstSysHandle handle);
    static long getScreenWidth(SysHandle handle);
    static long getScreenHeight(SysHandle handle);

    static void setTitle(ConstSysHandle handle, const wchar_t* c_str);
    static void setCursor(SysHandle handle, const WindowCursor& cursor);
    static WindowCursor createCursor(SysHandle handle, SystemCursorShape shape);
    static void maximizeWindow(ConstSysHandle handle);
    static void minimizeWindow(SysHandle handle);
    static void showWindow(SysHandle handle);
    static void hideWindow(SysHandle handle);
    static void setIcon(ConstSysHandle handle, const u8* data, size_t size);
    static void SetMoveResize(SysHandle handle, WindowEvent* event);
    static void setLPMMI(ConstSysHandle handle, const WindowMinMaxInfo& info);
    static void resizeWindow(ConstSysHandle handle, long width, long height);
    static void moveWindow(SysHandle handle, const WindowRect& rect);


 // Conversions
    // static WindowPoint convertFromWin32Point(const POINT point);
    // static POINT convertToWin32Point(const WindowPoint point);
    // static WindowRect convertFromWin32Rect(const RECT point);
    // static RECT convertToWin32Rect(const WindowRect point);
    // static WindowSize convertFromWin32Size(const SIZE point);
    // static SIZE convertToWin32Size(const SIZE point);

    // static bool isPointInRect(const WindowRect* rect, const WindowPoint point);
    static bool isMaximized(ConstSysHandle handle);
    static bool isIconic(ConstSysHandle handle);
};

