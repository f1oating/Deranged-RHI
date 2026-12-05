//
// Created by alan on 08/08/2026.
//

#ifndef DERANGED_RHI_COMMANDQUEUE_H
#define DERANGED_RHI_COMMANDQUEUE_H

#include "Fence.h"
#include "Pipeline.h"
#include "Resource.h"
#include <vector>
#include <string>

struct Viewport {
    float TopLeftX;
    float TopLeftY;
    float Width;
    float Height;
    float MinDepth;
    float MaxDepth;
};

struct Scissor {
    int Left;
    int Top;
    int Right;
    int Bottom;
};

class CommandQueue {
public:
    virtual ~CommandQueue() = default;

    virtual void Wait(Fence* fence, uint64_t value) = 0;
    virtual void Signal(Fence* fence, uint64_t value) = 0;

    virtual void SetGraphicsPipelineState(GraphicsPipelineState* graphicsPipelineState) = 0;
    virtual void SetComputePipelineState(ComputePipelineState* computePipelineState) = 0;

    virtual void SetViewport(Viewport viewport) = 0;
    virtual void SetScissor(Scissor scissor) = 0;

    virtual void SetRenderTargets(std::vector<TextureView*> rtvs) = 0;
    virtual void SetDepthStencil(TextureView* dsv) = 0;

    virtual void ClearRenderTargets(float r, float g, float b, float a) = 0;
    virtual void ClearDepthStencil(float depth, uint8_t stencil) = 0;

    virtual void SetVertexBuffer(Buffer* buffer) = 0;
    virtual void SetIndexBuffer(Buffer* buffer) = 0;

    virtual void SetConstantBuffer(std::string name, Buffer* buffer, bool graphics = true) = 0;
    virtual void SetTexture(std::string name, TextureView* textureView, bool graphics = true) = 0;
    virtual void SetSampler(std::string name, Sampler* sampler, bool graphics = true) = 0;

    virtual void DrawInstanced(uint32_t vertexCount, uint32_t instanceCount = 1,
        uint32_t startVertex = 0, uint32_t startInstance = 0) = 0;
    virtual void DrawIndexedInstanced(uint32_t indexCount, uint32_t instanceCount = 1,
        uint32_t startIndex = 0, uint32_t vertexOffset = 0, uint32_t startInstance = 0) = 0;

    virtual void Dispatch(uint32_t x, uint32_t y, uint32_t z) = 0;

    virtual void Barrier(uint32_t srcStage, uint32_t dstStage,
        std::vector<BufferBarrier> bufBarriers, std::vector<TextureBarrier> texBarriers) = 0;

    virtual void CopyToBuffer(Buffer* dst, uint64_t size, void* data) = 0;
    virtual void CopyToTexture(Texture* dst, uint64_t size, void* data, TextureSubresourceLayers subresource) = 0;
    virtual void CopyToTexture(Texture* dst, Texture* src, TextureSubresourceLayers subresource) = 0;

    virtual void Flush() = 0;

};

#endif //DERANGED_RHI_COMMANDQUEUE_H
