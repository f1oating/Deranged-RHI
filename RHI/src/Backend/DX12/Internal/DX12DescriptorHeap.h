//
// Created by alan on 17/08/2026.
//

#ifndef DERANGED_RHI_DX12DESCRIPTORHEAPALLOCATOR_H
#define DERANGED_RHI_DX12DESCRIPTORHEAPALLOCATOR_H

#include <cstdint>
#include <d3d12.h>
#include "VariableSizeAllocationManager.h"

namespace dx {

class DX12DescriptorHeapAllocation {
public:
    DX12DescriptorHeapAllocation();
    DX12DescriptorHeapAllocation(ID3D12DescriptorHeap* heap, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle, uint32_t handlesCount, uint32_t descriptorSize);
    ~DX12DescriptorHeapAllocation() = default;
    DX12DescriptorHeapAllocation(const DX12DescriptorHeapAllocation& other) = default;
    DX12DescriptorHeapAllocation& operator=(const DX12DescriptorHeapAllocation& other) = default;
    DX12DescriptorHeapAllocation(DX12DescriptorHeapAllocation&& other);
    DX12DescriptorHeapAllocation& operator=(DX12DescriptorHeapAllocation&& other);

    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(uint32_t offset) const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(uint32_t offset) const;

    ID3D12DescriptorHeap* GetHeap() const { return m_Heap; }
    uint64_t GetNumHandles() const { return m_NumHandles; }

    bool IsNull() const { return m_CPUHandle.ptr == 0; }
    bool IsShaderVisible() const { return m_GPUHandle.ptr != 0; }
    uint32_t GetDescriptorSize() const { return m_DescriptorSize; }

private:
    ID3D12DescriptorHeap* m_Heap = nullptr;
    uint64_t m_NumHandles = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE m_CPUHandle = {};
    D3D12_GPU_DESCRIPTOR_HANDLE m_GPUHandle = {};
    uint32_t m_DescriptorSize = 0;

};

class DescriptorHeap {
public:
    DescriptorHeap(ID3D12Device10* device, D3D12_DESCRIPTOR_HEAP_TYPE type,
        uint32_t numDescriptors, bool shaderVisible);
    ~DescriptorHeap();
    DescriptorHeap(const DescriptorHeap& other) = delete;
    DescriptorHeap& operator=(const DescriptorHeap& other) = delete;
    DescriptorHeap(DescriptorHeap&& other) = delete;
    DescriptorHeap& operator=(DescriptorHeap&& other) = delete;

    DX12DescriptorHeapAllocation Allocate(uint32_t numHandles);
    void Free(DX12DescriptorHeapAllocation allocation);

    ID3D12DescriptorHeap* GetDX12Heap() const { return m_Heap; }

private:
    ID3D12Device10* m_Device = nullptr;
    ID3D12DescriptorHeap* m_Heap = nullptr;
    uint64_t m_NumDescriptors = 0;
    uint32_t m_DescriptorSize = 0;
    VariableSizeAllocationManager m_VariableSizeAllocationManager;
    bool m_ShaderVisible = false;

};

} // dx

#endif //DERANGED_RHI_DX12DESCRIPTORHEAPALLOCATOR_H
