//
// Created by alan on 08/08/2026.
//

#ifndef DERANGED_RHI_DEVICE_H
#define DERANGED_RHI_DEVICE_H

#include "CommandQueue.h"
#include "Pipeline.h"
#include "Swapchain.h"
#include "Resource.h"

struct DeviceDesc {
#ifdef WIN32
#else
    enum {
        DISPLAY_SERVER_PROTOCOL_XCB,
        DISPLAY_SERVER_PROTOCOL_WAYLAND
    } WindowProtocol;
#endif
};

class Device {
public:
    virtual ~Device() = default;

    static Device* Create(DeviceDesc desc);

    virtual void EndFrame() = 0;

    virtual CommandQueue* GetCommandQueue() = 0;
    virtual Swapchain* CreateSwapchain(SwapchainDesc desc) = 0;
    virtual GraphicsShaderProgram* CreateGraphicsShaderProgram(GraphicsShaderProgramDesc desc) = 0;
    virtual ComputeShaderProgram* CreateComputeShaderProgram(ComputeShaderProgramDesc desc) = 0;
    virtual GraphicsPipelineState* CreateGraphicsPipelineState(GraphicsPipelineDesc desc) = 0;
    virtual ComputePipelineState* CreateComputePipelineState(ComputePipelineDesc desc) = 0;
    virtual Texture* CreateTexture(TextureDesc desc) = 0;
    virtual TextureView* CreateTextureView(TextureViewDesc desc) = 0;
    virtual Buffer* CreateBuffer(BufferDesc desc) = 0;
    virtual Sampler* CreateSampler(SamplerDesc desc) = 0;

    virtual DeviceDesc GetDesc() = 0;

};

#endif //DERANGED_RHI_DEVICE_H
