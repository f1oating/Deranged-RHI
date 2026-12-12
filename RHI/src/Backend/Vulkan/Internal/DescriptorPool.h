//
// Created by alan on 08/09/2026.
//

#ifndef DERANGED_RHI_DESCRIPTORPOOL_H
#define DERANGED_RHI_DESCRIPTORPOOL_H

#include <deque>
#include <vector>
#include <volk.h>
#include <memory>
#include <unordered_map>
#include <string>

namespace vk {

class DescriptorPool {
public:
    DescriptorPool(VkDevice device);
    ~DescriptorPool();
    DescriptorPool(const DescriptorPool& other) = delete;
    DescriptorPool& operator=(const DescriptorPool& other) = delete;
    DescriptorPool(DescriptorPool&& other) = delete;
    DescriptorPool& operator=(DescriptorPool&& other) = delete;

    VkDescriptorSet Allocate(VkDescriptorSetLayout layout);
    void Free(VkDescriptorSet set);

private:
    VkDevice m_Device = nullptr;
    VkDescriptorPool m_DescriptorPool = nullptr;
    uint32_t m_Size = 128;

};

} // vk

#endif //DERANGED_RHI_DESCRIPTORPOOL_H
