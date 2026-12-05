//
// Created by alan on 08/08/2026.
//

#include "Backend/DX12/DX12Device.h"
#include "Backend/DX12/DX12Swapchain.h"
#include <iostream>
#include "Backend/DX12/DX12Resource.h"
#include "Backend/DX12/DX12Pipeline.h"
#include "Debug.h"

namespace dx {

void DebugCallback(
    D3D12_MESSAGE_CATEGORY Category,
    D3D12_MESSAGE_SEVERITY Severity,
    D3D12_MESSAGE_ID ID,
    LPCSTR pDescription,
    void* pContext) {
    switch (Severity) {
        case D3D12_MESSAGE_SEVERITY_INFO:
        case D3D12_MESSAGE_SEVERITY_MESSAGE:
            Debug::LogInfo(pDescription);
        case D3D12_MESSAGE_SEVERITY_WARNING:
            Debug::LogWarning(pDescription);
            return;
        case D3D12_MESSAGE_SEVERITY_ERROR:
            Debug::LogError(pDescription);
            return;
        case D3D12_MESSAGE_SEVERITY_CORRUPTION:
            Debug::LogCritical(pDescription);
            return;
        default:
            Debug::LogInfo(pDescription);
    }
}

DX12Device::DX12Device(DeviceDesc desc) {
    m_Desc = desc;

    HRESULT hr = D3D12GetDebugInterface(IID_PPV_ARGS(&m_Debug));
    m_Debug->EnableDebugLayer();
    m_Debug->SetEnableGPUBasedValidation(true);

    hr = CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&m_Factory));

    uint32_t adapterIndex = 0;
    IDXGIAdapter1* adapter;
    while (m_Factory->EnumAdapters1(adapterIndex, &adapter) != DXGI_ERROR_NOT_FOUND) {
        DXGI_ADAPTER_DESC1 adapterDesc;
        adapter->GetDesc1(&adapterDesc);

        if (adapterDesc.Flags != DXGI_ADAPTER_FLAG_SOFTWARE) {
            break;
        }

        adapterIndex++;
    }

    hr = D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_2, IID_PPV_ARGS(&m_Device));
    m_Device->QueryInterface(IID_PPV_ARGS(&m_DebugQueue));

    m_DebugQueue->RegisterMessageCallback(DebugCallback, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &m_CallbackCookie);

    D3D12_MESSAGE_SEVERITY severity[] = {
        D3D12_MESSAGE_SEVERITY_MESSAGE,
        D3D12_MESSAGE_SEVERITY_INFO,
        D3D12_MESSAGE_SEVERITY_WARNING
    };
    D3D12_INFO_QUEUE_FILTER filter = {};
    filter.DenyList.NumSeverities = sizeof(severity) / sizeof(D3D12_MESSAGE_SEVERITY);
    filter.DenyList.pSeverityList = severity;
    m_DebugQueue->PushStorageFilter(&filter);

    m_RingBuffer = std::make_unique<RingBuffer>(m_Device);
    m_RTVAllocator = std::make_unique<DescriptorHeap>(m_Device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 32, false);
    m_DSVAllocator = std::make_unique<DescriptorHeap>(m_Device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 32, false);
    m_SRVAllocator = std::make_unique<DescriptorHeap>(m_Device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 32, false);
    m_UAVAllocator = std::make_unique<DescriptorHeap>(m_Device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 32, false);
    m_SamplerAllocator = std::make_unique<DescriptorHeap>(m_Device, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 32, false);

    m_CommandQueue = new DX12CommandQueue(this);
}

DX12Device::~DX12Device() {
    if (m_CommandQueue) {
        delete m_CommandQueue;
    }
    m_SamplerAllocator.reset();
    m_UAVAllocator.reset();
    m_SRVAllocator.reset();
    m_DSVAllocator.reset();
    m_RTVAllocator.reset();
    m_RingBuffer.reset();
    m_DebugQueue->UnregisterMessageCallback(m_CallbackCookie);
    if (m_Device) {
        m_Device->Release();
    }
    if (m_Factory) {
        m_Factory->Release();
    }
    if (m_Debug) {
        m_Debug->Release();
    }
}

void DX12Device::EndFrame() {
    ReleaseResource(new RingBufferReleaseResource(m_RingBuffer.get(), m_RingBuffer->GetHead()));
    m_CommandQueue->EndFrame();
}

CommandQueue* DX12Device::GetCommandQueue() {
    return m_CommandQueue;
}

Swapchain* DX12Device::CreateSwapchain(SwapchainDesc desc) {
    return new DX12Swapchain(desc, this, m_CommandQueue);
}

GraphicsPipelineState* DX12Device::CreateGraphicsPipelineState(GraphicsPipelineDesc desc) {
    return new DX12GraphicsPipelineState(desc, this);
}

ComputePipelineState* DX12Device::CreateComputePipelineState(ComputePipelineDesc desc) {
    return new DX12ComputePipelineState(desc, this);
}

Texture* DX12Device::CreateTexture(TextureDesc desc) {
    return new DX12Texture(desc, this);
}

TextureView* DX12Device::CreateTextureView(TextureViewDesc desc) {
    return new DX12TextureView(desc, this);
}

Buffer* DX12Device::CreateBuffer(BufferDesc desc) {
    return new DX12Buffer(desc, this);
}

Sampler* DX12Device::CreateSampler(SamplerDesc desc) {
    return new DX12Sampler(desc, this);
}

DeviceDesc DX12Device::GetDesc() {
    return m_Desc;
}

void DX12Device::ReleaseResource(ReleaseResourceBase* resource) {
    m_CommandQueue->ReleaseResource(new ReleaseResourceWrapper(resource, 1));
}

} // dx