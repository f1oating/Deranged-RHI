//
// Created by alan on 16/11/2026.
//

#include "Render/RenderGraph.h"

RenderGraph::RenderGraph(Device* device) {
    m_Device = device;
}

RenderGraph::~RenderGraph() {
    for (auto texture : m_Textures) {
        if (!texture.IsImported) {
            delete texture.NativePointer;
        }
    }
}

RGTextureHandle RenderGraph::CreateTexture(TextureDesc desc, RGTextureState initialState) {
    m_Textures.push_back({ m_Device->CreateTexture(desc), initialState, false });
    return m_Textures.size() - 1;
}

RGTextureHandle RenderGraph::ImportSwapChainTexture(Texture* texture, RGTextureState initialState) {
    m_Textures.push_back({ texture, initialState, true });
    m_SwapChainTexture = m_Textures.size() - 1;
    return m_Textures.size() - 1;
}

RGTexture RenderGraph::GetTexture(RGTextureHandle handle) {
    return m_Textures[handle];
}

void RenderGraph::AddPass(RGPass pass) {
    m_Passes.push_back(pass);
}

void RenderGraph::Compile() {
    int size = m_Passes.size();
    m_SortedPassIndexes.reserve(size);

    std::vector<std::vector<uint32_t>> adj(size);
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            if (j == i) continue;
            for (int k = 0; k < m_Passes[i].Input.size(); k++) {
                RGTextureHandle handle = m_Passes[i].Input[k].Handle;
                bool found = false;

                for (int l = 0; l < m_Passes[j].Output.size(); l++) {
                    if (m_Passes[j].Output[l].Handle == handle) {
                        adj[i].push_back(j);
                        found = true;
                    }

                    if (found) break;
                }

                if (found) break;
            }
        }
    }

    std::vector<uint32_t> sortedByDependencies;
    std::vector visited(size, false);
    std::vector onStack(size, false);

    for (int i = 0; i < adj.size(); i++) {
        if (!ProccessPass(i, adj, visited, onStack, sortedByDependencies)) {
            sortedByDependencies.clear();
            break;
        }
    }

    std::vector<uint32_t> distances(size, 0);
    uint32_t maxLevel = 0;

    for (auto node : sortedByDependencies) {
        for (auto dependency : adj[node]) {
            if (distances[dependency] < distances[node] + 1) {
                distances[dependency] = distances[node] + 1;
                maxLevel = maxLevel > distances[dependency] ? maxLevel : distances[dependency];
            }
        }
    }

    int level = maxLevel;
    do {
        for (auto index : sortedByDependencies) {
            if (distances[index] == level) {
                m_SortedPassIndexes.push_back(index);
            }
        }
    } while (level--);
}

void RenderGraph::Execute() {
    for (auto passIndex : m_SortedPassIndexes) {
        RGPass pass = m_Passes[passIndex];

        for (auto dependency : pass.Input) {
            if (dependency.DesiredState != m_Textures[dependency.Handle].CurrentState) {
                m_Device->GetCommandQueue()->Barrier(CalculatePipelineStage(m_Textures[dependency.Handle].CurrentState),
                    CalculatePipelineStage(dependency.DesiredState), {}, {
                        {
                            m_Textures[dependency.Handle].NativePointer,
                            CalculateTextureLayout(dependency.DesiredState),
                            CalculateAccessFlags(m_Textures[dependency.Handle].CurrentState),
                            CalculateAccessFlags(dependency.DesiredState)
                        }
                    });
                m_Textures[dependency.Handle].CurrentState = dependency.DesiredState;
            }
        }

        for (auto dependency : pass.Output) {
            if (dependency.DesiredState != m_Textures[dependency.Handle].CurrentState) {
                m_Device->GetCommandQueue()->Barrier(CalculatePipelineStage(m_Textures[dependency.Handle].CurrentState),
                    CalculatePipelineStage(dependency.DesiredState), {}, {
                        {
                            m_Textures[dependency.Handle].NativePointer,
                            CalculateTextureLayout(dependency.DesiredState),
                            CalculateAccessFlags(m_Textures[dependency.Handle].CurrentState),
                            CalculateAccessFlags(dependency.DesiredState)
                        }
                    });
                m_Textures[dependency.Handle].CurrentState = dependency.DesiredState;
            }
        }

        m_Passes[passIndex].Callback(this);
    }

    m_Device->GetCommandQueue()->Barrier(CalculatePipelineStage(m_Textures[m_SwapChainTexture].CurrentState), PIPELINE_STAGE_NONE, {},
        { { m_Textures[m_SwapChainTexture].NativePointer, TextureLayout::Present, CalculateAccessFlags(m_Textures[m_SwapChainTexture].CurrentState), ACCESS_NONE } });
}

bool RenderGraph::ProccessPass(uint32_t index, std::vector<std::vector<uint32_t>>& adj, std::vector<bool>& visited,
        std::vector<bool>& onStack, std::vector<uint32_t>& sorted) {
    if (onStack[index]) return false;
    if (visited[index]) return true;

    visited[index] = true;
    onStack[index] = true;

    for (int i = 0; i < adj[index].size(); i++) {
        ProccessPass(adj[index][i], adj, visited, onStack, sorted);
    }

    sorted.push_back(index);
    onStack[index] = false;

    return true;
}

uint32_t RenderGraph::CalculateAccessFlags(RGTextureState state) {
    switch (state) {
        case RGTextureState::None:
            return ACCESS_NONE;
        case RGTextureState::TransferRead:
            return ACCESS_TRANSFER_READ;
        case RGTextureState::TransferWrite:
            return ACCESS_TRANSFER_WRITE;
        case RGTextureState::VertexShaderRead:
        case RGTextureState::FragmentShaderRead:
        case RGTextureState::ComputeRead:
            return ACCESS_SHADER_READ;
        case RGTextureState::ComputeReadWrite:
            return ACCESS_STORAGE;
        case RGTextureState::DepthStencil:
            return ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE | ACCESS_DEPTH_STENCIL_ATTACHMENT_READ;
        case RGTextureState::RenderTarget:
            return ACCESS_COLOR_ATTACHMENT_WRITE | ACCESS_COLOR_ATTACHMENT_READ;
    }
}

uint32_t RenderGraph::CalculatePipelineStage(RGTextureState state) {
    switch (state) {
        case RGTextureState::None:
            return PIPELINE_STAGE_NONE;
        case RGTextureState::TransferRead:
        case RGTextureState::TransferWrite:
            return PIPELINE_STAGE_TRANSFER;
        case RGTextureState::VertexShaderRead:
            return PIPELINE_STAGE_VERTEX_SHADER;
        case RGTextureState::FragmentShaderRead:
            return PIPELINE_STAGE_FRAGMENT_SHADER;
        case RGTextureState::ComputeRead:
        case RGTextureState::ComputeReadWrite:
            return PIPELINE_STAGE_COMPUTE_SHADER;
        case RGTextureState::DepthStencil:
            return PIPELINE_STAGE_DEPTH_STENCIL;
        case RGTextureState::RenderTarget:
            return PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT;
    }
}

TextureLayout RenderGraph::CalculateTextureLayout(RGTextureState state) {
    switch (state) {
        case RGTextureState::None:
            return TextureLayout::Undefined;
        case RGTextureState::TransferRead:
            return TextureLayout::TransferSRC;
        case RGTextureState::TransferWrite:
            return TextureLayout::TransferDST;
        case RGTextureState::VertexShaderRead:
            return TextureLayout::ShaderResource;
        case RGTextureState::FragmentShaderRead:
        case RGTextureState::ComputeRead:
            return TextureLayout::ShaderResource;
        case RGTextureState::ComputeReadWrite:
            return TextureLayout::Storage;
        case RGTextureState::DepthStencil:
            return TextureLayout::DepthStencil;
        case RGTextureState::RenderTarget:
            return TextureLayout::RenderTarget;
    }
}

RGPassBuilder& RGPassBuilder::ReadTexture(RGTextureHandle handle, RGTextureState state) {
    m_Pass.Input.push_back({ handle, state });
    return *this;
}

RGPassBuilder& RGPassBuilder::WriteTexture(RGTextureHandle handle, RGTextureState state) {
    m_Pass.Output.push_back({ handle, state });
    return *this;
}

RGPassBuilder& RGPassBuilder::SetName(std::string name) {
    m_Pass.Name = name;
    return *this;
}

RGPassBuilder& RGPassBuilder::SetCallback(RGCallback callback) {
    m_Pass.Callback = callback;
    return *this;
}

RGPass RGPassBuilder::Bake() {
    return m_Pass;
}