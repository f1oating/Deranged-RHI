//
// Created by alan on 08/09/2026.
//

#include "Backend/Vulkan/Internal/DescriptorPool.h"

namespace vk {

DescriptorPool::DescriptorPool(VkDevice device) {
    m_Device = device;

    VkDescriptorPoolSize sizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 8 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8 }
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

DescriptorPool::~DescriptorPool() {
    if (m_DescriptorPool) {
        vkDestroyDescriptorPool(m_Device, m_DescriptorPool, nullptr);
    }
}

VkDescriptorSet DescriptorPool::Allocate(VkDescriptorSetLayout layout) {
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

void DescriptorPool::Free(VkDescriptorSet set) {
    vkFreeDescriptorSets(m_Device, m_DescriptorPool, 1, &set);
    ++m_Size;
}

DescriptorManager::DescriptorManager(VkDevice device) {
    m_Device = device;
    m_DescriptorPool = std::make_unique<DescriptorPool>(m_Device);
}

DescriptorManager::~DescriptorManager() {
    m_DescriptorPool.reset();
}

void DescriptorManager::WriteAndBind(VkCommandBuffer commandBuffer, VkPipelineBindPoint bind, VkPipelineLayout layout,
        std::unordered_map<uint32_t, VkDescriptorSetLayout> descriptorSetLayouts,
        std::unordered_map<std::string, Descriptor> state, uint64_t frame) {
    std::vector<VkDescriptorSet> descriptorSets;
    std::unordered_map<uint32_t, VkDescriptorSet> mapDescriptorSets;
    for (auto [set, layout] : descriptorSetLayouts) {
        VkDescriptorSet vkDescriptorSet = m_DescriptorPool->Allocate(layout);
        descriptorSets.push_back(vkDescriptorSet);
        mapDescriptorSets[set] = vkDescriptorSet;
    }

    std::vector<VkWriteDescriptorSet> writes;

    for (auto& [name, descriptor] : state) {
        VkWriteDescriptorSet writeDescriptorSet{};
        writeDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeDescriptorSet.descriptorCount = 1;
        writeDescriptorSet.dstBinding = descriptor.Binding;
        writeDescriptorSet.dstSet = mapDescriptorSets[descriptor.Set];
        writeDescriptorSet.dstArrayElement = 0;
        writeDescriptorSet.descriptorType = descriptor.Type;

        if (descriptor.Type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            writeDescriptorSet.pBufferInfo = &descriptor.BufferInfo;
        }

        if (descriptor.Type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
            writeDescriptorSet.pImageInfo = &descriptor.ImageInfo;
        }

        if (descriptor.Type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
            writeDescriptorSet.pImageInfo = &descriptor.ImageInfo;
        }

        if (descriptor.Type == VK_DESCRIPTOR_TYPE_SAMPLER) {
            writeDescriptorSet.pImageInfo = &descriptor.ImageInfo;
        }

        writes.push_back(writeDescriptorSet);
    }

    vkUpdateDescriptorSets(m_Device, writes.size(), writes.data(), 0, nullptr);

    vkCmdBindDescriptorSets(commandBuffer, bind, layout, 0,
        descriptorSets.size(), descriptorSets.data(), 0, nullptr);

    for (auto descriptorSet : descriptorSets) {
        m_ReleaseQueue.emplace_back(descriptorSet, frame);
    }
}

void DescriptorManager::Free(uint64_t frame) {
    while (!m_ReleaseQueue.empty()) {
        const auto& [set, value] = m_ReleaseQueue.front();
        if (value <= frame) {
            m_DescriptorPool->Free(set);
            m_ReleaseQueue.pop_front();
            continue;
        }
        break;
    }
}

} // vk