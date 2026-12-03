//
// Created by alan on 03/12/2026.
//

#include "System.h"
#include "Render/RenderGraph.h"

RenderSystem::RenderSystem(Device* device, WindowInfo windowInfo) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();
    m_Swapchain = m_Device->CreateSwapchain(windowInfo);

    m_MeshRenderer = new MeshRenderer(device);
    m_TerrainRenderer = new TerrainRenderer(device);
    m_SkyboxRenderer = new SkyboxRenderer(device);
}

RenderSystem::~RenderSystem() {
    if (m_Swapchain) delete m_Swapchain;

    if (m_MeshRenderer) delete m_MeshRenderer;
    if (m_TerrainRenderer) delete m_TerrainRenderer;
    if (m_SkyboxRenderer) delete m_SkyboxRenderer;
}

void RenderSystem::Update(double elapsed, double delta) {
    Texture* backBuffer = m_Swapchain->GetCurrentBackBuffer();
    TextureDesc backBufferDesc = backBuffer->GetDesc();

    RenderGraph rg(m_Device);

    RGTextureHandle backbufferHandle = rg.ImportSwapChainTexture(backBuffer, RGTextureState::None);
    RGTextureHandle depthbufferHandle = rg.CreateTexture(
    { backBufferDesc.Width, backBufferDesc.Height, 1, 1, 1,
        TextureDimension::Texture2D, TextureFormat::D32_FLOAT, TEXTURE_BIND_DEPTH_STENCIL },
        RGTextureState::None);

    RGPassBuilder colorPassBuilder;

    colorPassBuilder.SetName("Color");
    colorPassBuilder.WriteTexture(backbufferHandle, RGTextureState::RenderTarget);
    colorPassBuilder.WriteTexture(depthbufferHandle, RGTextureState::DepthStencil);
    colorPassBuilder.SetCallback([&](RenderGraph* rg) {
        Texture* depthbuffer = rg->GetTexture(depthbufferHandle).NativePointer;

        m_Queue->SetRenderTargets({ backBuffer->GetRTV() });
        m_Queue->SetDepthStencil(depthbuffer->GetDSV());
        m_Queue->ClearDepthStencil(1.0f, 0);
        m_Queue->ClearRenderTargets(0.0f, 0.0f, 0.0f, 1.0f);

        m_Queue->SetViewport({ 0, 0, (float)backBufferDesc.Width, (float)backBufferDesc.Height, 0.0f, 1.0f });
        m_Queue->SetScissor({ 0, 0, (int)backBufferDesc.Width, (int)backBufferDesc.Height });

        m_MeshRenderer->RenderToColorBuffer(m_Models, m_Camera, elapsed);
        //m_MeshRenderer->RenderDebugTBN(m_Models, m_Camera);
        //m_MeshRenderer->RenderDebugNormalMap(m_Models, m_Camera);
        m_TerrainRenderer->RenderToColorBuffer(m_Terrain, m_Camera, elapsed);
        //m_TerrainRenderer->RenderDebugNormals(m_Terrain, m_Camera);
        m_SkyboxRenderer->RenderToColorBuffer(m_Skybox, m_Camera);
    });

    rg.AddPass(colorPassBuilder.Bake());

    rg.Compile();
    rg.Execute();

    m_Swapchain->Present();

    m_Models.clear();
}