//
// Created by alan on 08/08/2026.
//

#ifndef DERANGED_RHI_VULKANCOMMANDBUFFERPOOL_H
#define DERANGED_RHI_VULKANCOMMANDBUFFERPOOL_H

#include <deque>
#include <volk.h>

namespace vk {

class VulkanCommandBufferPool {
public:
    VulkanCommandBufferPool(VkDevice device, uint32_t queueFamily);
    ~VulkanCommandBufferPool();
    VulkanCommandBufferPool(const VulkanCommandBufferPool& other) = delete;
    VulkanCommandBufferPool& operator=(const VulkanCommandBufferPool& other) = delete;
    VulkanCommandBufferPool(VulkanCommandBufferPool&& other) = delete;
    VulkanCommandBufferPool& operator=(VulkanCommandBufferPool&& other) = delete;

    VkCommandBuffer AcquireCommandBuffer();
    void ReleaseCommandBuffer(VkCommandBuffer commandBuffer, uint64_t value);

    void Poll(uint64_t value);

private:
    VkDevice m_Device = nullptr;
    VkCommandPool m_CommandPool = nullptr;
    std::deque<VkCommandBuffer> m_AcquireBuffers;
    std::deque<std::pair<VkCommandBuffer, uint64_t>> m_ReleaseBuffers;

};

} // vk

#endif //DERANGED_RHI_VULKANCOMMANDBUFFERPOOL_H
