//
// Created by alan on 03/12/2026.
//

#ifndef DERANGED_RHI_SYSTEM_H
#define DERANGED_RHI_SYSTEM_H

#include "Device.h"
#include "Render/Scene.h"
#include "Render/Renderer.h"
#include <vector>

class RenderSystem {
public:
    RenderSystem(Device* device, WindowInfo windowInfo);
    ~RenderSystem();

    void Update(double elapsed, double delta);

    void SetCamera(Camera* camera) { m_Camera = camera; }
    void AddModel(Model* model) { m_Models.push_back(model); }
    void SetTerrain(Terrain* terrain) { m_Terrain = terrain; }
    void SetSkybox(TextureView* skybox) { m_Skybox = skybox; }

private:
    Device* m_Device = nullptr;

    CommandQueue* m_Queue = nullptr;
    Swapchain* m_Swapchain = nullptr;

    Camera* m_Camera = nullptr;
    std::vector<Model*> m_Models;
    Terrain* m_Terrain = nullptr;
    TextureView* m_Skybox = nullptr;

    MeshRenderer* m_MeshRenderer = nullptr;
    TerrainRenderer* m_TerrainRenderer = nullptr;
    SkyboxRenderer* m_SkyboxRenderer = nullptr;
    PostEffectRenderer* m_PostEffectRenderer = nullptr;

};

#endif //DERANGED_RHI_SYSTEM_H
