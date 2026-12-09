//
// Created by alan on 08/08/2026.
//

#include "Backend/Vulkan/VulkanDevice.h"
#include <vector>
#include "Backend/Vulkan/VulkanSwapchain.h"
#include "Backend/Vulkan/VulkanResource.h"
#include "Backend/Vulkan/VulkanPipeline.h"
#include "Debug.h"
#include <algorithm>
#include <sstream>

namespace vk {

VulkanDevice::VulkanDevice(DeviceDesc desc) {
    m_Desc = desc;

    CreateInstance();
    PickPhysicalDevice();
    FindQueueFamilyIndex();
    CreateLogicalDevice();
    m_RingBuffer = std::make_unique<RingBuffer>(m_Device, m_PhysicalDevice);
    m_Queue = new VulkanCommandQueue(m_QueueFamily.value(), this);
}

VulkanDevice::~VulkanDevice() {
    vkDeviceWaitIdle(m_Device);
    delete m_Queue;
    m_RingBuffer.reset();
    DestroyLogicalDevice();
    DestroyInstance();
}

void VulkanDevice::EndFrame() {
    ReleaseResource(new RingBufferReleaseResource(m_RingBuffer.get(), m_RingBuffer->GetHead()));
    m_Queue->EndFrame();
}

CommandQueue* VulkanDevice::GetCommandQueue() {
    return m_Queue;
}

Swapchain* VulkanDevice::CreateSwapchain(SwapchainDesc desc) {
    return new VulkanSwapchain(desc, m_Queue, this);
}

GraphicsShaderProgram* VulkanDevice::CreateGraphicsShaderProgram(GraphicsShaderProgramDesc desc) {
    return new VulkanGraphicsShaderProgram(desc, this);
}

ComputeShaderProgram* VulkanDevice::CreateComputeShaderProgram(ComputeShaderProgramDesc desc) {
    return new VulkanComputeShaderProgram(desc, this);
}

GraphicsPipelineState* VulkanDevice::CreateGraphicsPipelineState(GraphicsPipelineDesc desc) {
    return new VulkanGraphicsPipelineState(desc, this);
}

ComputePipelineState* VulkanDevice::CreateComputePipelineState(ComputePipelineDesc desc) {
    return new VulkanComputePipelineState(desc, this);
}

Texture* VulkanDevice::CreateTexture(TextureDesc desc) {
    return new VulkanTexture(desc, this);
}

TextureView* VulkanDevice::CreateTextureView(TextureViewDesc desc) {
    return new VulkanTextureView(desc, this);
}

Buffer* VulkanDevice::CreateBuffer(BufferDesc desc) {
    return new VulkanBuffer(desc, this);
}

Sampler* VulkanDevice::CreateSampler(SamplerDesc desc) {
    return new VulkanSampler(desc, this);
}

DeviceDesc VulkanDevice::GetDesc() {
    return m_Desc;
}

void VulkanDevice::ReleaseResource(ReleaseResourceBase *resource) {
    m_Queue->ReleaseResource(new ReleaseResourceWrapper(resource, 1));
}

uint32_t VulkanDevice::FindMemoryTypeIndex(uint32_t memoryTypeBits, uint32_t propertyFlags) {
    VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;
    vkGetPhysicalDeviceMemoryProperties(m_PhysicalDevice, &physicalDeviceMemoryProperties);

    uint32_t memoryTypeIndex = 0;
    for (int i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
        if (!(memoryTypeBits & ( 1U << i))) continue;

        if ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & propertyFlags) != propertyFlags) {
            continue;
        }

        memoryTypeIndex = i;
        break;
    }

    return memoryTypeIndex;
}

void VulkanDevice::CreateInstance() {
    volkInitialize();
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = nullptr,
        .pApplicationName = "RHI",
        .applicationVersion = VK_MAKE_API_VERSION(1, 1, 0, 0),
        .pEngineName = "Deranged",
        .engineVersion = VK_MAKE_API_VERSION(1, 1, 0, 0),
        .apiVersion = VK_API_VERSION_1_3
    };

    std::vector<const char*> layers = {
        "VK_LAYER_KHRONOS_validation"
    };

    std::vector<const char*> extensions = {
        "VK_KHR_surface",
    };

#ifdef WIN32
    extensions.push_back("VK_KHR_win32_surface");
#else
    if (m_Desc.WindowProtocol == DeviceDesc::DISPLAY_SERVER_PROTOCOL_XCB) {
        extensions.push_back("VK_KHR_xcb_surface");
    } else {
        extensions.push_back("VK_KHR_wayland_surface");
    }
#endif

    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = nullptr,
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = (uint32_t)layers.size(),
        .ppEnabledLayerNames = layers.data(),
        .enabledExtensionCount = (uint32_t)extensions.size(),
        .ppEnabledExtensionNames = extensions.data()
    };

    VkResult res = vkCreateInstance(&createInfo, nullptr, &m_Instance);
    volkLoadInstance(m_Instance);

    LogInstanceInfo(createInfo);
}

void VulkanDevice::PickPhysicalDevice() {
    uint32_t deviceCount = 0;
    std::vector<VkPhysicalDevice> physicalDevices;
    vkEnumeratePhysicalDevices(m_Instance, &deviceCount, nullptr);
    physicalDevices.resize(deviceCount);
    vkEnumeratePhysicalDevices(m_Instance, &deviceCount, physicalDevices.data());

    for (uint32_t i = 0; i < deviceCount; i++) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(physicalDevices[i], &props);

        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            m_PhysicalDevice = physicalDevices[i];
            LogPhysDeviceInfo(props);
            break;
        }
    }
}

void VulkanDevice::FindQueueFamilyIndex() {
    uint32_t familyCount = 0;
    std::vector<VkQueueFamilyProperties> queueFamilies;
    vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &familyCount, nullptr);
    queueFamilies.resize(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &familyCount, queueFamilies.data());

    for (int i = 0; i < queueFamilies.size(); i++) {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            m_QueueFamily = i;
            break;
        }
    }
}

void VulkanDevice::CreateLogicalDevice() {
    float priority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = m_QueueFamily.value(),
        .queueCount = 1,
        .pQueuePriorities = &priority
    };

    std::vector<const char*> extensions = {
        "VK_KHR_swapchain"
    };

    VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES,
        .dynamicRendering = true
    };

    VkPhysicalDeviceTimelineSemaphoreFeatures timelineSemaphoreFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES,
        .pNext = &dynamicRenderingFeatures,
        .timelineSemaphore = true
    };

    VkPhysicalDeviceFeatures deviceFeatures = {
        .geometryShader = true
    };

    VkDeviceCreateInfo deviceInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &timelineSemaphoreFeatures,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queueCreateInfo,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = nullptr,
        .enabledExtensionCount = (uint32_t)extensions.size(),
        .ppEnabledExtensionNames = extensions.data(),
        .pEnabledFeatures = &deviceFeatures
    };

    VkResult res = vkCreateDevice(m_PhysicalDevice, &deviceInfo, nullptr, &m_Device);
}

void VulkanDevice::DestroyInstance() {
    if (m_Instance) {
        vkDestroyInstance(m_Instance, nullptr);
    }
}

void VulkanDevice::DestroyLogicalDevice() {
    if (m_Instance) {
        vkDestroyDevice(m_Device, nullptr);
    }
}

void VulkanDevice::LogInstanceInfo(const VkInstanceCreateInfo& instance) {
    Debug::LogInfo("Instance Info:");
    std::stringstream layers{};
    std::ranges::for_each(instance.ppEnabledLayerNames,
        instance.ppEnabledLayerNames + instance.enabledLayerCount, [&layers](const char* layer) {
        layers << std::string(layer);
        layers << ",";
    });
    Debug::LogInfo(std::format(
        "\tLayers: [{0}]", layers.str()
    ));
    std::stringstream extensions{};
    std::ranges::for_each(instance.ppEnabledExtensionNames,
        instance.ppEnabledExtensionNames + instance.enabledExtensionCount, [&extensions](const char* extension) {
        extensions << std::string(extension);
        extensions << ",";
    });
    Debug::LogInfo(std::format(
        "\tExtensions: [{0}]", extensions.str()
    ));
}

void VulkanDevice::LogPhysDeviceInfo(const VkPhysicalDeviceProperties& props) {
    Debug::LogInfo("Physical Device Info:");
    Debug::LogInfo(std::format(
        "\tName: {0}", props.deviceName
    ));
}


} // vk