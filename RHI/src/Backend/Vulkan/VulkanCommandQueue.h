//
// Created by alan on 08/08/2026.
//

#ifndef DERANGED_RHI_VULKANCOMMANDQUEUE_H
#define DERANGED_RHI_VULKANCOMMANDQUEUE_H

#include <volk.h>
#include "CommandQueue.h"
#include "Backend/Vulkan/Internal/VulkanCommandBufferPool.h"
#include <vector>
#include "Backend/Vulkan/VulkanFence.h"
#include "ReleaseManager.h"
#include "Backend/Vulkan/VulkanPipeline.h"
#include "Backend/Vulkan/VulkanResource.h"
#include "Backend/Vulkan/Internal/VulkanDescriptorPool.h"
#include <memory>

namespace vk {

class VulkanDevice;

class VulkanCommandQueue : public CommandQueue {
public:
    VulkanCommandQueue(uint32_t queueIndex, VulkanDevice* device);
    ~VulkanCommandQueue() override;

    void Wait(Fence* fence, uint64_t value) override;
    void Signal(Fence* fence, uint64_t value) override;

    void SetGraphicsPipelineState(PipelineState* graphicsPipelineState) override;
    void SetComputePipelineState(PipelineState* computePipelineState) override;

    void SetViewport(Viewport viewport) override;
    void SetScissor(Scissor scissor) override;

    void SetRenderTargets(std::vector<TextureView*> rtvs) override;
    void SetDepthStencil(TextureView* dsv) override;

    void ClearRenderTargets(float r, float g, float b, float a) override;
    void ClearDepthStencil(float depth, uint8_t stencil) override;

    void SetVertexBuffer(Buffer* buffer) override;
    void SetIndexBuffer(Buffer* buffer) override;

    void SetShaderResources(ShaderResourceBinding* shaderResources, bool graphics = true) override;

    void DrawInstanced(uint32_t vertexCount, uint32_t instanceCount,
        uint32_t startVertex, uint32_t startInstance) override;
    void DrawIndexedInstanced(uint32_t indexCount, uint32_t instanceCount,
        uint32_t startIndex, uint32_t vertexOffset, uint32_t startInstance) override;

    void Dispatch(uint32_t x, uint32_t y, uint32_t z) override;

    void Barrier(uint32_t srcStage, uint32_t dstStage,
        std::vector<BufferBarrier> bufBarriers, std::vector<TextureBarrier> texBarriers) override;

    void CopyToBuffer(Buffer* dst, uint64_t size, void* data) override;
    void CopyToTexture(Texture* dst, uint64_t size, void* data, TextureSubresourceLayers subresource) override;
    void CopyToTexture(Texture* dst, Texture* src, TextureSubresourceLayers subresource) override;

    void Flush() override;

    void AddWaitSemaphore(VkSemaphore waitSemaphore, uint64_t value = 1);
    void AddSignalSemaphore(VkSemaphore signalSemaphore, uint64_t value = 1);

    void ReleaseResource(ReleaseResourceWrapper* releaseResourceWrapper);
    void EndFrame();

    uint32_t GetQueueFamilyIndex() const { return m_QueueIndex; }
    VkQueue GetVkQueue() const { return m_Queue; }

private:
    void AcquireCommandBuffer();
    void SubmitCommandBuffer();

    void MarkResourcesDirty();
    void BoundDirtyResources();

    void BeginRendering();
    void EndRendering();

    void ClearDirtyAttachmentsIfInsideRendering();

    void WriteAndBindDescriptorSets(VulkanPipelineState* pipeline, VulkanShaderResourceBinding* binding);

private:
    VulkanDevice* m_Device;
    VkQueue m_Queue = nullptr;
    uint32_t m_QueueIndex = 0;

    ReleaseManager m_ReleaseManager;

    std::unique_ptr<VulkanCommandBufferPool> m_CommandBufferPool = nullptr;
    VkCommandBuffer m_CommandBuffer = nullptr;
    uint64_t m_CommandBufferNumber = 0;

    VulkanFence* m_Fence = nullptr;
    std::vector<VkSemaphore> m_WaitSemaphores;
    std::vector<uint64_t> m_WaitSemaphoresValues;
    std::vector<VkSemaphore> m_SignalSemaphores;
    std::vector<uint64_t> m_SignalSemaphoresValues;

    std::unique_ptr<VulkanDescriptorPool> m_DescriptorPool = nullptr;

    VulkanShaderResourceBinding* m_GraphicsShaderResources = nullptr;
    bool m_GraphicsShaderResourcesBound = false;
    VulkanShaderResourceBinding* m_ComputeShaderResources = nullptr;
    bool m_ComputeShaderResourcesBound = false;

    VulkanPipelineState* m_GraphicsPipeline = nullptr;
    bool m_GraphicsPipelineBound = false;
    Viewport m_Viewport;
    bool m_ViewportBound = false;
    Scissor m_Scissor;
    bool m_ScissorBound = false;
    VulkanBuffer* m_VertexBuffer = nullptr;
    bool m_VertexBufferBound = false;
    VulkanBuffer* m_IndexBuffer = nullptr;
    bool m_IndexBufferBound = false;

    std::vector<VulkanTextureView*> m_RTVs;
    VkClearColorValue m_RTVsClearValue;
    bool m_ShouldClearRTVs = false;
    VulkanTextureView* m_DSV = nullptr;
    VkClearDepthStencilValue m_DSVClearValue;
    bool m_ShouldClearDSV = false;
    bool m_InsideRendering = false;

    VulkanPipelineState* m_ComputePipeline = nullptr;
    bool m_ComputePipelineBound = false;

};

struct DescriptorSetReleaseResource : ReleaseResourceBase {
    VulkanDescriptorPool* Pool;
    VkDescriptorSet Set;

    DescriptorSetReleaseResource(VulkanDescriptorPool* pool, VkDescriptorSet set)
        : Pool(pool), Set(set) {}

    void Destroy() override {
        Pool->Free(Set);
    }

};

} // vk

#endif //DERANGED_RHI_VULKANCOMMANDQUEUE_H
