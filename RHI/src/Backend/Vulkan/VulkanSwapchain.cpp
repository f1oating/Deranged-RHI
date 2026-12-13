//
// Created by alan on 08/08/2026.
//

#include "Backend/Vulkan/VulkanSwapchain.h"
#include "Backend/Vulkan/VulkanDevice.h"
#include "Debug.h"
#include <vector>

namespace vk {

VulkanSwapchain::VulkanSwapchain(SwapchainDesc desc, VulkanCommandQueue* queue, VulkanDevice* device) {
    m_Queue = queue;
    m_Device = device;
    m_Desc = desc;

    CreateSurface();
    CheckQueueSupport();
    CreateSwapchain();
    CreateSync();

    m_Fence = new VulkanFence(m_Device);
    m_FrameFenceValues.resize(3);
    for (uint32_t i = 0; i < 3; i++) {
        m_FrameFenceValues[i] = 0;
    }

    m_Fence->Wait(m_FrameFenceValues[m_CurrentFrame]);
    AcquireImage();
}

VulkanSwapchain::~VulkanSwapchain() {
    vkDeviceWaitIdle(m_Device->GetVkDevice());
    if (m_Fence) {
        delete m_Fence;
    }
    DestroySync();
    DestroySwapchain();
    DestroySurface();
}

void VulkanSwapchain::Resize() {
    m_Queue->Flush();
    vkDeviceWaitIdle(m_Device->GetVkDevice());
    DestroySync();
    DestroySwapchain();
    CreateSwapchain();
    CreateSync();
    AcquireImage();
}

Texture* VulkanSwapchain::GetCurrentBackBuffer() {
    return m_Textures[m_ImageIndex];
}

SwapchainDesc VulkanSwapchain::GetDesc() {
    return m_Desc;
}

void VulkanSwapchain::Present() {
    m_FrameFenceValues[m_CurrentFrame] = ++m_FenceValue;

    m_Queue->AddSignalSemaphore(m_RenderSemaphores[m_ImageIndex]);
    m_Queue->Signal(m_Fence, m_FenceValue);
    m_Queue->Flush();

    VkPresentInfoKHR presentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &m_RenderSemaphores[m_ImageIndex],
        .swapchainCount = 1,
        .pSwapchains = &m_SwapChain,
        .pImageIndices = &m_ImageIndex
    };
    VkResult res = vkQueuePresentKHR(m_Queue->GetVkQueue(), &presentInfo);

    if (res == VK_ERROR_OUT_OF_DATE_KHR) {
        vkDeviceWaitIdle(m_Device->GetVkDevice());
        DestroySync();
        DestroySwapchain();
        CreateSwapchain();
        CreateSync();
    }

    m_CurrentFrame = (m_CurrentFrame + 1) % 3;
    m_Fence->Wait(m_FrameFenceValues[m_CurrentFrame]);
    AcquireImage();
}

void VulkanSwapchain::AcquireImage() {
    VkResult res = vkAcquireNextImageKHR(m_Device->GetVkDevice(), m_SwapChain,
        UINT64_MAX, m_AcquireSemaphores[m_CurrentFrame], nullptr, &m_ImageIndex);

    if (res == VK_ERROR_OUT_OF_DATE_KHR) {
        vkDeviceWaitIdle(m_Device->GetVkDevice());
        DestroySync();
        DestroySwapchain();
        CreateSwapchain();
        CreateSync();
        AcquireImage();
        return;
    }

    m_Queue->AddWaitSemaphore(m_AcquireSemaphores[m_CurrentFrame]);
}

void VulkanSwapchain::CreateSurface() {
#ifdef WIN32
    VkWin32SurfaceCreateInfoKHR createInfo = {
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = static_cast<HINSTANCE>(m_Desc.Window.Instance),
        .hwnd = static_cast<HWND>(m_Desc.Window.Window)
    };
    vkCreateWin32SurfaceKHR(m_Device->GetVkInstance(), &createInfo, nullptr, &m_Surface);
#else
    if (m_Device->GetDesc().WindowProtocol == DisplayServerProtocol::DISPLAY_SERVER_PROTOCOL_WAYLAND) {
        VkWaylandSurfaceCreateInfoKHR waylandCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
            .display = static_cast<wl_display*>(m_Desc.Window.Wayland.Display),
            .surface = static_cast<wl_surface*>(m_Desc.Window.Wayland.Surface)
        };
        vkCreateWaylandSurfaceKHR(m_Device->GetVkInstance(), &waylandCreateInfo, nullptr, &m_Surface);
    } else {
        VkXcbSurfaceCreateInfoKHR xcbCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
            .connection = static_cast<xcb_connection_t*>(m_Desc.Window.Xcb.Connection),
            .window = m_Desc.Window.Xcb.Window
        };
        vkCreateXcbSurfaceKHR(m_Device->GetVkInstance(), &xcbCreateInfo, nullptr, &m_Surface);
    }
#endif
}

void VulkanSwapchain::CheckQueueSupport() {
    VkBool32 support;
    vkGetPhysicalDeviceSurfaceSupportKHR(m_Device->GetVkPhysicalDevice(),
        m_Queue->GetQueueFamilyIndex(), m_Surface, &support);
}

void VulkanSwapchain::CreateSwapchain() {
    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_Device->GetVkPhysicalDevice(), m_Surface, &surfaceCapabilities);

    uint32_t surfaceFormatCount;
    std::vector<VkSurfaceFormatKHR> surfaceFormats;
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_Device->GetVkPhysicalDevice(), m_Surface, &surfaceFormatCount, nullptr);
    surfaceFormats.resize(surfaceFormatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_Device->GetVkPhysicalDevice(), m_Surface, &surfaceFormatCount, surfaceFormats.data());

    int surfaceFormatIndex = -1;
    for (int i = 0; i < surfaceFormatCount; i++) {
        if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_UNORM) {
            surfaceFormatIndex = i;
        }
    }
    Debug::Assert(surfaceFormatIndex >= 0, "No suitable Swapchain surface format found");

    VkSwapchainCreateInfoKHR swapchainCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = m_Surface,
        .minImageCount = surfaceCapabilities.minImageCount,
        .imageFormat = surfaceFormats[surfaceFormatIndex].format,
        .imageColorSpace = surfaceFormats[surfaceFormatIndex].colorSpace,
        .imageExtent = surfaceCapabilities.currentExtent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = surfaceCapabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR,
        .clipped = true
    };

    VkResult res = vkCreateSwapchainKHR(m_Device->GetVkDevice(), &swapchainCreateInfo, nullptr, &m_SwapChain);

    uint32_t imageCount;
    std::vector<VkImage> swapchainImages;
    vkGetSwapchainImagesKHR(m_Device->GetVkDevice(), m_SwapChain, &imageCount, nullptr);
    swapchainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(m_Device->GetVkDevice(), m_SwapChain, &imageCount, swapchainImages.data());

    m_Textures.resize(imageCount);
    for (int i = 0; i < imageCount; i++) {
        TextureDesc desc = {
            .Width = surfaceCapabilities.currentExtent.width,
            .Height = surfaceCapabilities.currentExtent.height,
            .MipLevels = 1,
            .ArrayLayers = 1,
            .Samples = 1,
            .Format = TextureFormat::B8G8R8A8_UNORM,
            .BindFlags = TEXTURE_BIND_RENDER_TARGET || TEXTURE_BIND_TRANSFER_DST
        };
        m_Textures[i] = new VulkanTexture(desc, m_Device, swapchainImages[i]);
    }
}

void VulkanSwapchain::CreateSync() {
    VkSemaphoreCreateInfo semaphoreCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
    };
    m_AcquireSemaphores.resize(3);
    for (size_t i = 0; i < 3; i++) {
        VkResult res = vkCreateSemaphore(m_Device->GetVkDevice(), &semaphoreCreateInfo, nullptr, &m_AcquireSemaphores[i]);
    }
    m_RenderSemaphores.resize(m_Textures.size());
    for (size_t i = 0; i < m_RenderSemaphores.size(); i++) {
        VkResult res = vkCreateSemaphore(m_Device->GetVkDevice(), &semaphoreCreateInfo, nullptr, &m_RenderSemaphores[i]);
    }
}

void VulkanSwapchain::DestroySync() {
    for (size_t i = 0; i < 3; i++) {
        vkDestroySemaphore(m_Device->GetVkDevice(), m_AcquireSemaphores[i], nullptr);
    }
    for (size_t i = 0; i < m_RenderSemaphores.size(); i++) {
        vkDestroySemaphore(m_Device->GetVkDevice(), m_RenderSemaphores[i], nullptr);
    }
}

void VulkanSwapchain::DestroySwapchain() {
    for (auto texture : m_Textures) {
        delete texture;
    }
    if (m_SwapChain) {
        vkDestroySwapchainKHR(m_Device->GetVkDevice(), m_SwapChain, nullptr);
    }
}

void VulkanSwapchain::DestroySurface() {
    if (m_Surface) {
        vkDestroySurfaceKHR(m_Device->GetVkInstance(), m_Surface, nullptr);
    }
}

} // vk