//
// Created by alan on 08/09/2026.
//

#ifndef DERANGED_RHI_VULKANDESCRIPTORPOOL_H
#define DERANGED_RHI_VULKANDESCRIPTORPOOL_H

#include <volk.h>

namespace vk {

class VulkanDescriptorPool {
public:
    VulkanDescriptorPool(VkDevice device);
    ~VulkanDescriptorPool();
    VulkanDescriptorPool(const VulkanDescriptorPool& other) = delete;
    VulkanDescriptorPool& operator=(const VulkanDescriptorPool& other) = delete;
    VulkanDescriptorPool(VulkanDescriptorPool&& other) = delete;
    VulkanDescriptorPool& operator=(VulkanDescriptorPool&& other) = delete;

    VkDescriptorSet Allocate(VkDescriptorSetLayout layout);
    void Free(VkDescriptorSet set);

private:
    VkDevice m_Device = nullptr;
    VkDescriptorPool m_DescriptorPool = nullptr;
    uint32_t m_Size = 128;

};

} // vk

#endif //DERANGED_RHI_VULKANDESCRIPTORPOOL_H
