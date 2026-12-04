//
// Created by alan on 18/09/2026.
//

#ifndef DERANGED_RHI_RENDERER_H
#define DERANGED_RHI_RENDERER_H

#include "Device.h"
#include <vector>
#include "Render/Camera.h"
#include "Render/Scene.h"

#ifdef WIN32
#define SYSTEM_FIX_MATRIX glm::scale(glm::mat4(1.0f), { 1.0f, 1.0f, 1.0f })
#else
#define SYSTEM_FIX_MATRIX glm::scale(glm::mat4(1.0f), { 1.0f, -1.0f, 1.0f })
#endif

class MeshRenderer {
public:
    MeshRenderer(Device* device);
    ~MeshRenderer();

    void RenderToColorBuffer(std::vector<Model*>& models, Camera* camera, double elapsedTime);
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
    Sampler* m_Sampler = nullptr;

    GraphicsPipelineState* m_MeshPS = nullptr;
    GraphicsPipelineState* m_MeshDebugTBNPS = nullptr;
    GraphicsPipelineState* m_MeshDebugNormalMapPS = nullptr;

};

class TerrainRenderer {
public:
    TerrainRenderer(Device* device);
    ~TerrainRenderer();

    void RenderToColorBuffer(Terrain* terrain, Camera* camera, double elapsedTime);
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

    GraphicsPipelineState* m_TerrainPS = nullptr;
    GraphicsPipelineState* m_TerrainDebugNormalPS = nullptr;

};

class SkyboxRenderer {
public:
    SkyboxRenderer(Device* device);
    ~SkyboxRenderer();

    void RenderToColorBuffer(TextureView* skybox, Camera* camera);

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

    GraphicsPipelineState* m_SkyboxPS = nullptr;
    Mesh m_Cube;

};

class PostEffectRenderer {
public:
    PostEffectRenderer(Device* device);
    ~PostEffectRenderer();

    void RenderToBackBuffer(Texture* colorbuffer);

private:
    void CreateCBuffers();
    void CreateSampler();
    void CreatePipelines();

    void CreateFullScreenQuad();

private:
    Device* m_Device = nullptr;
    CommandQueue* m_Queue = nullptr;

    Buffer* m_ExposureCBuffer = nullptr;
    Sampler* m_Sampler = nullptr;

    GraphicsPipelineState* m_PostEffectPS = nullptr;
    Mesh m_FullScreenQuad;

};

#endif //DERANGED_RHI_RENDERER_H
