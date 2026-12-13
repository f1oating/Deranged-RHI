//
// Created by alan on 18/09/2026.
//

#ifndef DERANGED_RHI_RENDERER_H
#define DERANGED_RHI_RENDERER_H

#include "Device.h"
#include <vector>
#include "Render/Camera.h"
#include "Render/Scene.h"

#ifdef RENDERING_BACKEND_DX12
#define SYSTEM_FIX_MATRIX glm::scale(glm::mat4(1.0f), { 1.0f, 1.0f, 1.0f })
#else
#define SYSTEM_FIX_MATRIX glm::scale(glm::mat4(1.0f), { 1.0f, -1.0f, 1.0f })
#endif

class MeshRenderer {
public:
    MeshRenderer(Device* device);
    ~MeshRenderer();

    void RenderColor(std::vector<Model*>& models, Camera* camera, double elapsedTime);
    void RenderDepth(std::vector<Model*>& models, double elapsedTime);
    void RenderDebugTBN(std::vector<Model*>& models, Camera* camera);
    void RenderDebugNormalMap(std::vector<Model*>& models, Camera* camera);

private:
    void CreateCBuffers();
    void CreateSampler();
    void CreatePipelines();

private:
    Device* m_Device = nullptr;
    CommandQueue* m_Queue = nullptr;

    Buffer* m_TransformCBuffer = nullptr;
    Buffer* m_LightCBuffer = nullptr;
    Buffer* m_CameraCBuffer = nullptr;
    Sampler* m_Sampler = nullptr;

    ShaderResourceBinding* m_MeshSR = nullptr;
    ShaderResourceBinding* m_MeshDepthSR = nullptr;
    ShaderResourceBinding* m_MeshDebugTBNSR = nullptr;
    ShaderResourceBinding* m_MeshDebugNormalMapSR = nullptr;

    PipelineState* m_MeshPS = nullptr;
    PipelineState* m_MeshDepthPS = nullptr;
    PipelineState* m_MeshDebugTBNPS = nullptr;
    PipelineState* m_MeshDebugNormalMapPS = nullptr;

};

class TerrainRenderer {
public:
    TerrainRenderer(Device* device);
    ~TerrainRenderer();

    void RenderColor(Terrain* terrain, Camera* camera, double elapsedTime);
    void RenderDepth(Terrain* terrain, double elapsedTime);
    void RenderDebugNormals(Terrain* terrain, Camera* camera);

private:
    void CreateCBuffers();
    void CreateSampler();
    void CreatePipelines();

private:
    Device* m_Device = nullptr;
    CommandQueue* m_Queue = nullptr;

    Buffer* m_TransformCBuffer = nullptr;
    Buffer* m_LightCBuffer = nullptr;
    Sampler* m_Sampler = nullptr;

    ShaderResourceBinding* m_TerrainSR = nullptr;
    ShaderResourceBinding* m_TerrainDepthSR = nullptr;
    ShaderResourceBinding* m_TerrainDebugNormalSR = nullptr;

    PipelineState* m_TerrainPS = nullptr;
    PipelineState* m_TerrainDepthPS = nullptr;
    PipelineState* m_TerrainDebugNormalPS = nullptr;

};

class SkyboxRenderer {
public:
    SkyboxRenderer(Device* device);
    ~SkyboxRenderer();

    void RenderColor(TextureView* skybox, Camera* camera);

private:
    void CreateCBuffers();
    void CreateSampler();
    void CreatePipelines();

    void CreateCubeMesh();

private:
    Device* m_Device = nullptr;
    CommandQueue* m_Queue = nullptr;

    Buffer* m_TransformCBuffer = nullptr;
    Sampler* m_Sampler = nullptr;

    ShaderResourceBinding* m_SkyboxSR = nullptr;

    PipelineState* m_SkyboxPS = nullptr;

    Mesh m_Cube;

};

class PostEffectRenderer {
public:
    PostEffectRenderer(Device* device);
    ~PostEffectRenderer();

    void RenderToCompositeBuffer(Texture* colorbuffer, Texture* compositebuffer);

private:
    void CreateCBuffers();
    void CreatePipelines();


private:
    Device* m_Device = nullptr;
    CommandQueue* m_Queue = nullptr;

    Buffer* m_ExposureCBuffer = nullptr;

    ShaderResourceBinding* m_PostEffectSR = nullptr;

    PipelineState* m_PostEffectPS = nullptr;

};

#endif //DERANGED_RHI_RENDERER_H
