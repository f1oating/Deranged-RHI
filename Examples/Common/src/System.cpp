//
// Created by alan on 03/12/2026.
//

#include "System.h"
#include "Render/RenderGraph.h"

RenderSystem::RenderSystem(Device* device, WindowInfo windowInfo) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();
    m_Swapchain = m_Device->CreateSwapchain({ windowInfo });

    m_MeshRenderer = new MeshRenderer(m_Device);
    m_TerrainRenderer = new TerrainRenderer(m_Device);
    m_SkyboxRenderer = new SkyboxRenderer(m_Device);
    m_PostEffectRenderer = new PostEffectRenderer(m_Device);
}

RenderSystem::~RenderSystem() {
    if (m_Swapchain) delete m_Swapchain;

    if (m_MeshRenderer) delete m_MeshRenderer;
    if (m_TerrainRenderer) delete m_TerrainRenderer;
    if (m_SkyboxRenderer) delete m_SkyboxRenderer;
    if (m_PostEffectRenderer) delete m_PostEffectRenderer;
}

void RenderSystem::Update(double elapsed, double delta) {
    Texture* backBuffer = m_Swapchain->GetCurrentBackBuffer();
    TextureDesc backBufferDesc = backBuffer->GetDesc();

    RenderGraph rg(m_Device);

    RGTextureHandle backbufferHandle = rg.ImportSwapChainTexture(backBuffer, RGTextureState::None);
    RGTextureHandle shadowMapHandle = rg.CreateTexture(
        { 1024, 1024, 1, 1, 1,
        TextureDimension::Texture2D, TextureFormat::D32_FLOAT, TEXTURE_BIND_DEPTH_STENCIL | TEXTURE_BIND_SHADER_RESOURCE },
        RGTextureState::None);
    RGTextureHandle colorbufferHandle = rg.CreateTexture(
    { backBufferDesc.Width, backBufferDesc.Height, 1, 1, 1,
        TextureDimension::Texture2D, TextureFormat::R16G16B16A16_FLOAT, TEXTURE_BIND_RENDER_TARGET | TEXTURE_BIND_SHADER_RESOURCE },
        RGTextureState::None);
    RGTextureHandle depthbufferHandle = rg.CreateTexture(
    { backBufferDesc.Width, backBufferDesc.Height, 1, 1, 1,
        TextureDimension::Texture2D, TextureFormat::D32_FLOAT, TEXTURE_BIND_DEPTH_STENCIL },
        RGTextureState::None);
    RGTextureHandle compositeHandle = rg.CreateTexture(
        { backBufferDesc.Width, backBufferDesc.Height, 1, 1, 1,
        TextureDimension::Texture2D, TextureFormat::B8G8R8A8_UNORM, TEXTURE_BIND_STORAGE | TEXTURE_BIND_TRANSFER_SRC },
        RGTextureState::None);

    RGPassBuilder shadowMapPassBuilder;
    shadowMapPassBuilder.SetName("ShadowMap");
    shadowMapPassBuilder.WriteTexture(shadowMapHandle, RGTextureState::DepthStencil);
    shadowMapPassBuilder.SetCallback([&](RenderGraph* rg) {
        Texture* depthbuffer = rg->GetTexture(shadowMapHandle).NativePointer;
        TextureDesc shadowMapDesc = depthbuffer->GetDesc();

        m_Queue->SetRenderTargets({});
        m_Queue->SetDepthStencil(depthbuffer->GetDSV());
        m_Queue->ClearDepthStencil(1.0f, 0);

        m_Queue->SetViewport({ 0, 0, (float)shadowMapDesc.Width, (float)shadowMapDesc.Height, 0.0f, 1.0f });
        m_Queue->SetScissor({ 0, 0, (int)shadowMapDesc.Width, (int)shadowMapDesc.Height });

        m_MeshRenderer->RenderDepth(m_Models, elapsed);
        m_TerrainRenderer->RenderDepth(m_Terrain, elapsed);
    });

    rg.AddPass(shadowMapPassBuilder.Bake());

    RGPassBuilder colorPassBuilder;

    colorPassBuilder.SetName("Color");
    colorPassBuilder.ReadTexture(shadowMapHandle, RGTextureState::FragmentShaderRead);
    colorPassBuilder.WriteTexture(colorbufferHandle, RGTextureState::RenderTarget);
    colorPassBuilder.WriteTexture(depthbufferHandle, RGTextureState::DepthStencil);
    colorPassBuilder.SetCallback([&](RenderGraph* rg) {
        Texture* colorbuffer = rg->GetTexture(colorbufferHandle).NativePointer;
        Texture* depthbuffer = rg->GetTexture(depthbufferHandle).NativePointer;
        Texture* shadowMap = rg->GetTexture(shadowMapHandle).NativePointer;

        m_Queue->SetRenderTargets({ colorbuffer->GetRTV() });
        m_Queue->SetDepthStencil(depthbuffer->GetDSV());
        m_Queue->ClearDepthStencil(1.0f, 0);
        m_Queue->ClearRenderTargets(0.0f, 0.0f, 0.0f, 1.0f);

        m_Queue->SetViewport({ 0, 0, (float)backBufferDesc.Width, (float)backBufferDesc.Height, 0.0f, 1.0f });
        m_Queue->SetScissor({ 0, 0, (int)backBufferDesc.Width, (int)backBufferDesc.Height });

        m_MeshRenderer->RenderColor(m_Models, m_Camera, elapsed);
        //m_MeshRenderer->RenderDebugTBN(m_Models, m_Camera);
        //m_MeshRenderer->RenderDebugNormalMap(m_Models, m_Camera);
        m_TerrainRenderer->RenderColor(m_Terrain, shadowMap, m_Camera, elapsed);
        //m_TerrainRenderer->RenderDebugNormals(m_Terrain, m_Camera);
        m_SkyboxRenderer->RenderColor(m_Skybox, m_Camera);
    });

    rg.AddPass(colorPassBuilder.Bake());

    RGPassBuilder postEffectPassBuilder;

    postEffectPassBuilder.SetName("PostEffect");
    postEffectPassBuilder.ReadTexture(colorbufferHandle, RGTextureState::ComputeRead);
    postEffectPassBuilder.WriteTexture(compositeHandle, RGTextureState::ComputeReadWrite);
    postEffectPassBuilder.SetCallback([&](RenderGraph* rg) {
        Texture* colorbuffer = rg->GetTexture(colorbufferHandle).NativePointer;
        Texture* compositebuffer = rg->GetTexture(compositeHandle).NativePointer;

        m_PostEffectRenderer->RenderToCompositeBuffer(colorbuffer, compositebuffer);
    });

    rg.AddPass(postEffectPassBuilder.Bake());

    RGPassBuilder copyPassBuilder;

    copyPassBuilder.SetName("Copy");
    copyPassBuilder.ReadTexture(compositeHandle, RGTextureState::TransferRead);
    copyPassBuilder.WriteTexture(backbufferHandle, RGTextureState::TransferWrite);
    copyPassBuilder.SetCallback([&](RenderGraph* rg) {
        Texture* compositebuffer = rg->GetTexture(compositeHandle).NativePointer;
        Texture* backbuffer = rg->GetTexture(backbufferHandle).NativePointer;

        m_Queue->CopyToTexture(backbuffer, compositebuffer, { 0, 1 });
    });

    rg.AddPass(copyPassBuilder.Bake());

    rg.Compile();
    rg.Execute();

    m_Swapchain->Present();

    m_Models.clear();
}