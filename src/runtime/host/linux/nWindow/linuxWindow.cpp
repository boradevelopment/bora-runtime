// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
#include "linuxWindow.h"

void linuxWindow::SendMessage(SysHandle handle, unsigned int msg, long long wParam, long long lParam)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::SendMessage(handle, msg, wParam, lParam);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::SendMessage(handle, msg, wParam, lParam);
    }
}

void linuxWindow::ReceiveMessages(SysHandle handle)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::ReceiveMessages(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::ReceiveMessages(handle);
    }
}

WindowRect linuxWindow::getWindowRect(ConstSysHandle handle)
{
    if (handle == nullptr) return {0,0,0,0};
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::getWindowRect(handle);
    }
    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::getWindowRect(handle);
    }

    return {0, 0,0,0};
}

WindowPoint linuxWindow::getCursorPositionFromWindowSpace(ConstSysHandle handle)
{
    if (handle == nullptr) return {0,0};
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::getCursorPositionFromWindowSpace(handle);
    }
    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::getCursorPositionFromWindowSpace(handle);
    }

    return {0,0};
}

WindowPoint linuxWindow::getCursorPositionFromScreenSpace(ConstSysHandle handle)
{
    if (handle == nullptr) return {0,0};
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::getCursorPositionFromScreenSpace(handle);
    }
    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::getCursorPositionFromScreenSpace(handle);
    }

    return {0,0};
}

void linuxWindow::setCursorPositionFromWindowSpace(ConstSysHandle handle, WindowPoint position)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {

    }

    if (handle->type == DisplayServerType::X11)
    {
        x11LinuxWindow::setCursorPositionFromWindowSpace(handle, position);
    }
}

void linuxWindow::setCursorPositionFromScreenSpace(ConstSysHandle handle, WindowPoint position)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {

    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setCursorPositionFromScreenSpace(handle, position);
    }
}

bool linuxWindow::confineCursor(SysHandle handle, const WindowRect& bounds, ConfinedCursor& cCursor,
    const WindowCursor& cursor)
{
    if (handle == nullptr) return false;
    if (handle->type == DisplayServerType::Wayland)
    {

    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::confineCursor(handle, bounds, cCursor, cursor);
    }

    return false;
}

void linuxWindow::unconfineCursor(SysHandle handle, ConfinedCursor& cCursor)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {

    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::unconfineCursor(handle, cCursor);
    }
}

u8 linuxWindow::getDPIOfWindow(ConstSysHandle handle)
{
    if (handle == nullptr) return 0;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::getDPIOfWindow(handle);
    }
    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::getDPIOfWindow(handle);
    }

    return 0;
}

long linuxWindow::getScreenWidth(SysHandle handle)
{
    if (handle == nullptr)
    {
        return x11LinuxWindow::getScreenWidth(handle);
    } else
    {
        if (handle->type == DisplayServerType::Wayland)
        {
            return waylandLinuxWindow::getScreenWidth(handle);
        }
        if (handle->type == DisplayServerType::X11)
        {
            return x11LinuxWindow::getScreenWidth(handle);
        }

        return 0;
    }
}

long linuxWindow::getScreenHeight(SysHandle handle)
{
    if (handle == nullptr)
    {
        return x11LinuxWindow::getScreenHeight(handle);
    } else
    {
        if (handle->type == DisplayServerType::Wayland)
        {
            return waylandLinuxWindow::getScreenHeight(handle);
        }

        if (handle->type == DisplayServerType::X11)
        {
            return x11LinuxWindow::getScreenHeight(handle);
        }

        return 0;
    }
}

void linuxWindow::setTitle(ConstSysHandle handle, const wchar_t* c_str)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::setTitle(handle, c_str);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setTitle(handle, c_str);
    }
}

void linuxWindow::setCursor(SysHandle handle, const WindowCursor& cursor)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::setCursor(handle, cursor);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setCursor(handle, cursor);
    }
}

WindowCursor linuxWindow::createCursor(SysHandle handle, SystemCursorShape shape)
{
    if (handle == nullptr) return {};
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::createCursor(handle, shape);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::createCursor(handle, shape);
    }

    return {};
}

void linuxWindow::maximizeWindow(ConstSysHandle handle)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::maximizeWindow(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::maximizeWindow(handle);
    }
}

void linuxWindow::minimizeWindow(SysHandle handle)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::minimizeWindow(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::minimizeWindow(handle);
    }
}

void linuxWindow::showWindow(SysHandle handle)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::showWindow(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::showWindow(handle);
    }
}

void linuxWindow::hideWindow(SysHandle handle)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::hideWindow(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::hideWindow(handle);
    }
}

void linuxWindow::setIcon(ConstSysHandle handle, const u8* data, size_t size)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::setIcon(handle, data, size);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setIcon(handle, data, size);
    }
}

void linuxWindow::SetMoveResize(SysHandle handle, WindowEvent* event)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::setMoveResize(handle, event);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setMoveResize(handle, event);
    }
}

void linuxWindow::setLPMMI(ConstSysHandle handle, const WindowMinMaxInfo& info)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::setLPMMI(handle, info);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::setLPMMI(handle, info);
    }
}

void linuxWindow::resizeWindow(ConstSysHandle handle, long width, long height)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::resizeWindow(handle, width, height);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::resizeWindow(handle, width, height);
    }
}

void linuxWindow::moveWindow(SysHandle handle, const WindowRect& rect)
{
    if (handle == nullptr) return;
    if (handle->type == DisplayServerType::Wayland)
    {

    }

    if (handle->type == DisplayServerType::X11)
    {
        x11LinuxWindow::moveWindow(handle, rect);
    }
}

bool linuxWindow::isMaximized(ConstSysHandle handle)
{
    if (handle == nullptr) return false;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::isMaximized(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::isMaximized(handle);
    }

    return false;
}

bool linuxWindow::isIconic(ConstSysHandle handle)
{
    if (handle == nullptr) return false;
    if (handle->type == DisplayServerType::Wayland)
    {
        return waylandLinuxWindow::isIconic(handle);
    }

    if (handle->type == DisplayServerType::X11)
    {
        return x11LinuxWindow::isIconic(handle);
    }

    return false;
}
