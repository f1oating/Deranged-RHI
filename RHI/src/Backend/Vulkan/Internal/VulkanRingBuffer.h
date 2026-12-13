//
// Created by alan on 13/08/2026.
//

#ifndef DERANGED_RHI_VULKANRINGBUFFER_H
#define DERANGED_RHI_VULKANRINGBUFFER_H

#include <volk.h>

namespace vk {

inline uint64_t AlignUp(uint64_t size, uint64_t alignment) {
    return (size + (alignment - 1)) / alignment * alignment;
}

class VulkanRingBuffer {
public:
    VulkanRingBuffer(VkDevice device, VkPhysicalDevice physDevice, uint64_t size = 512 * 512 * 4);
    ~VulkanRingBuffer();
    VulkanRingBuffer(const VulkanRingBuffer& other) = delete;
    VulkanRingBuffer& operator=(const VulkanRingBuffer& other) = delete;
    VulkanRingBuffer(VulkanRingBuffer&& other) = delete;
    VulkanRingBuffer& operator=(VulkanRingBuffer&& other) = delete;

    uint64_t Allocate(uint64_t size);

    void SetTail(uint64_t tail) { m_Tail = tail; }
    VkDeviceMemory GetMemory() const { return m_Memory; }
    uint64_t GetHead() const { return m_Head; }
    void* GetMapped() const { return m_Mapped; }

private:
    VkDevice m_Device = nullptr;
    VkPhysicalDevice m_PhysDevice = nullptr;
    VkDeviceMemory m_Memory = nullptr;
    uint64_t m_Size = 0;
    uint64_t m_Head = 0;
    uint64_t m_Tail = 0;
    void* m_Mapped = nullptr;

};

} // vk

#endif //DERANGED_RHI_VULKANRINGBUFFER_H
