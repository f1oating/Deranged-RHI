//
// Created by alan on 09/08/2026.
//

#ifndef DERANGED_RHI_DX12COMMANDALLOCATORPOOL_H
#define DERANGED_RHI_DX12COMMANDALLOCATORPOOL_H

#include <cstdint>
#include <d3d12.h>
#include <deque>

namespace dx {

class DX12CommandAllocatorPool {
public:
    DX12CommandAllocatorPool(ID3D12Device10* device);
    ~DX12CommandAllocatorPool();
    DX12CommandAllocatorPool(const DX12CommandAllocatorPool& other) = delete;
    DX12CommandAllocatorPool& operator=(const DX12CommandAllocatorPool& other) = delete;
    DX12CommandAllocatorPool(DX12CommandAllocatorPool&& other) = delete;
    DX12CommandAllocatorPool operator=(DX12CommandAllocatorPool&& other) = delete;

    ID3D12CommandAllocator* AcquireCommandAllocator();
    void ReleaseCommandAllocator(ID3D12CommandAllocator* commandAllocator, uint64_t value);

    void Poll(uint64_t value);

private:
    ID3D12Device10* m_Device = nullptr;
    std::deque<ID3D12CommandAllocator*> m_AcquireQueue;
    std::deque<std::pair<ID3D12CommandAllocator*, uint64_t>> m_ReleaseQueue;

};

} // dx

#endif //DERANGED_RHI_DX12COMMANDALLOCATORPOOL_H
