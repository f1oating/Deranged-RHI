//
// Created by alan on 16/11/2026.
//

#ifndef DERANGED_RHI_RENDERGRAPH_H
#define DERANGED_RHI_RENDERGRAPH_H

#include <cstdint>
#include <vector>
#include "Device.h"
#include <string>
#include <functional>

using RGTextureHandle = std::uint64_t;

class RenderGraph;

using RGCallback = std::function<void(RenderGraph* renderGraph)>;

enum class RGTextureState {
    None,
    TransferRead,
    TransferWrite,
    VertexShaderRead,
    FragmentShaderRead,
    ComputeRead,
    ComputeReadWrite,
    DepthStencil,
    RenderTarget
};

struct RGTexture {
    Texture* NativePointer;
    RGTextureState CurrentState;
    bool IsImported;
};

struct RGPassTextureDependency {
    RGTextureHandle Handle;
    RGTextureState DesiredState;
};

struct RGPass {
    std::string Name;
    RGCallback Callback;
    std::vector<RGPassTextureDependency> Input;
    std::vector<RGPassTextureDependency> Output;
};

class RenderGraph {
public:
    RenderGraph(Device* device);
    ~RenderGraph();

    RGTextureHandle CreateTexture(TextureDesc desc, RGTextureState initialState);
    RGTextureHandle ImportSwapChainTexture(Texture* texture, RGTextureState initialState);

    RGTexture GetTexture(RGTextureHandle handle);

    void AddPass(RGPass pass);

    void Compile();
    void Execute();

private:
    bool ProccessPass(uint32_t index, std::vector<std::vector<uint32_t>>& adj, std::vector<bool>& visited,
        std::vector<bool>& onStack, std::vector<uint32_t>& sorted);

    uint32_t CalculateAccessFlags(RGTextureState state);
    uint32_t CalculatePipelineStage(RGTextureState state);
    TextureLayout CalculateTextureLayout(RGTextureState state);

private:
    Device* m_Device = nullptr;

    RGTextureHandle m_SwapChainTexture;
    std::vector<RGTexture> m_Textures;
    std::vector<RGPass> m_Passes;
    std::vector<uint32_t> m_SortedPassIndexes;

};

class RGPassBuilder {
public:
    RGPassBuilder& ReadTexture(RGTextureHandle handle, RGTextureState state);
    RGPassBuilder& WriteTexture(RGTextureHandle handle, RGTextureState state);

    RGPassBuilder& SetName(std::string name);
    RGPassBuilder& SetCallback(RGCallback callback);

    RGPass Bake();

private:
    RGPass m_Pass{};

};

#endif //DERANGED_RHI_RENDERGRAPH_H
