//
// Created by alan on 17/08/2026.
//

#include "Backend/DX12/Internal/DX12DescriptorHeap.h"
#include <iostream>

namespace dx {

DX12DescriptorHeapAllocation::DX12DescriptorHeapAllocation()
    : m_Heap(nullptr), m_CPUHandle(0), m_GPUHandle(0), m_NumHandles(0), m_DescriptorSize(0) {}

DX12DescriptorHeapAllocation::DX12DescriptorHeapAllocation(ID3D12DescriptorHeap* heap, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle, uint32_t handlesCount, uint32_t descriptorSize) {
    m_Heap = heap;
    m_CPUHandle = cpuHandle;
    m_GPUHandle = gpuHandle;
    m_NumHandles = handlesCount;
    m_DescriptorSize = descriptorSize;
}

DX12DescriptorHeapAllocation::DX12DescriptorHeapAllocation(DX12DescriptorHeapAllocation&& other) {
    if (this != &other) {
        m_Heap = other.m_Heap;
        m_NumHandles = other.m_NumHandles;
        m_CPUHandle = other.m_CPUHandle;
        m_GPUHandle = other.m_GPUHandle;
        m_DescriptorSize = other.m_DescriptorSize;

        other.m_Heap = nullptr;
        other.m_NumHandles = 0;
        other.m_CPUHandle = {};
        other.m_GPUHandle = {};
        other.m_DescriptorSize = 0;
    }
}

DX12DescriptorHeapAllocation& DX12DescriptorHeapAllocation::operator=(DX12DescriptorHeapAllocation&& other) {
    if (this != &other) {
        m_Heap = other.m_Heap;
        m_NumHandles = other.m_NumHandles;
        m_CPUHandle = other.m_CPUHandle;
        m_GPUHandle = other.m_GPUHandle;
        m_DescriptorSize = other.m_DescriptorSize;

        other.m_Heap = nullptr;
        other.m_NumHandles = 0;
        other.m_CPUHandle = {};
        other.m_GPUHandle = {};
        other.m_DescriptorSize = 0;
    }
    return *this;
}

D3D12_CPU_DESCRIPTOR_HANDLE DX12DescriptorHeapAllocation::GetCPUHandle(uint32_t offset) const {
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_CPUHandle;
    if (offset != 0) {
        cpuHandle.ptr += m_DescriptorSize * offset;
    }
    return cpuHandle;
}

D3D12_GPU_DESCRIPTOR_HANDLE DX12DescriptorHeapAllocation::GetGPUHandle(uint32_t offset) const {
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = m_GPUHandle;
    if (offset != 0) {
        gpuHandle.ptr += m_DescriptorSize * offset;
    }
    return gpuHandle;
}

DescriptorHeap::DescriptorHeap(ID3D12Device10* device, D3D12_DESCRIPTOR_HEAP_TYPE type, uint32_t numDescriptors, bool shaderVisible){
    m_Device = device;
    m_NumDescriptors = numDescriptors;
    m_ShaderVisible = shaderVisible;

    m_VariableSizeAllocationManager.Init(numDescriptors);

    D3D12_DESCRIPTOR_HEAP_FLAGS flags = m_ShaderVisible ?
        D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    D3D12_DESCRIPTOR_HEAP_DESC desc = {
        .Type = type,
        .NumDescriptors = numDescriptors,
        .Flags = flags,
    };
    m_Device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_Heap));
    m_DescriptorSize = m_Device->GetDescriptorHandleIncrementSize(type);
}

DescriptorHeap::~DescriptorHeap() {
    if (m_Heap) {
        m_Heap->Release();
    }
}

DX12DescriptorHeapAllocation DescriptorHeap::Allocate(uint32_t numHandles) {
    uint64_t offset = m_VariableSizeAllocationManager.Allocate(numHandles);

    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle{};
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle{};

    cpuHandle = m_Heap->GetCPUDescriptorHandleForHeapStart();
    cpuHandle.ptr += offset * m_DescriptorSize;

    if (m_ShaderVisible) {
        gpuHandle = m_Heap->GetGPUDescriptorHandleForHeapStart();
        gpuHandle.ptr += offset * m_DescriptorSize;
    }

    return DX12DescriptorHeapAllocation(m_Heap, cpuHandle, gpuHandle, numHandles, m_DescriptorSize);
}

void DescriptorHeap::Free(DX12DescriptorHeapAllocation allocation) {
    uint64_t offset;
    if (allocation.IsShaderVisible()) {
        offset = (allocation.GetGPUHandle(0).ptr - m_Heap->GetGPUDescriptorHandleForHeapStart().ptr) / m_DescriptorSize;
    } else {
        offset = (allocation.GetCPUHandle(0).ptr - m_Heap->GetCPUDescriptorHandleForHeapStart().ptr) / m_DescriptorSize;
    }
    m_VariableSizeAllocationManager.Free(offset, allocation.GetNumHandles());
}

} // dx