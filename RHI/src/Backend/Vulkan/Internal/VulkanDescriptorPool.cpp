//
// Created by alan on 08/09/2026.
//

#include "Backend/Vulkan/Internal/VulkanDescriptorPool.h"

namespace vk {

VulkanDescriptorPool::VulkanDescriptorPool(VkDevice device) {
    m_Device = device;

    VkDescriptorPoolSize sizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 60 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 120 },
        { VK_DESCRIPTOR_TYPE_SAMPLER, 80 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 80 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 80 }
    };

    VkDescriptorPoolCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
        .maxSets = m_Size,
        .poolSizeCount = sizeof(sizes) / sizeof(sizes[0]),
        .pPoolSizes = sizes
    };
    vkCreateDescriptorPool(m_Device, &createInfo, nullptr, &m_DescriptorPool);
}

VulkanDescriptorPool::~VulkanDescriptorPool() {
    if (m_DescriptorPool) {
        vkDestroyDescriptorPool(m_Device, m_DescriptorPool, nullptr);
    }
}

VkDescriptorSet VulkanDescriptorPool::Allocate(VkDescriptorSetLayout layout) {
    VkDescriptorSet descriptorSet = nullptr;

    VkDescriptorSetAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = m_DescriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &layout,
    };
    vkAllocateDescriptorSets(m_Device, &allocInfo, &descriptorSet);

    --m_Size;
    return descriptorSet;
}

void VulkanDescriptorPool::Free(VkDescriptorSet set) {
    vkFreeDescriptorSets(m_Device, m_DescriptorPool, 1, &set);
    ++m_Size;
}

} // vk