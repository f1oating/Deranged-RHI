//
// Created by alan on 08/08/2026.
//

#ifndef DERANGED_RHI_SWAPCHAIN_H
#define DERANGED_RHI_SWAPCHAIN_H

#include "Resource.h"

struct WindowInfo {
#ifdef WIN32
    void* Window;
    void* Instance;
#else
    union {
        struct {
            uint32_t Window;
            void* Connection;
        } Xcb;
        struct {
            void* Display;
            void* Surface;
        } Wayland;
    };
#endif
};

struct SwapchainDesc {
    WindowInfo Window;
    uint8_t BindFlags = TEXTURE_BIND_RENDER_TARGET;
};

class Swapchain {
public:
    virtual ~Swapchain() = default;

    virtual void Resize() = 0;

    virtual Texture* GetCurrentBackBuffer() = 0;
    virtual SwapchainDesc GetDesc() = 0;

    virtual void Present() = 0;

};

#endif //DERANGED_RHI_SWAPCHAIN_H
