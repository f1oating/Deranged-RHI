//
// Created by alan on 13/08/2026.
//

#ifndef DERANGED_RHI_DX12RINGBUFFER_H
#define DERANGED_RHI_DX12RINGBUFFER_H

#include <cstdint>
#include <d3d12.h>

namespace dx {

inline uint64_t AlignUp(uint64_t size, uint64_t alignment) {
    return (size + (alignment - 1)) / alignment * alignment;
}

class DX12RingBuffer {
public:
    DX12RingBuffer(ID3D12Device10* device, uint64_t size = 512 * 512 * 4);
    ~DX12RingBuffer();
    DX12RingBuffer(const DX12RingBuffer&) = delete;
    DX12RingBuffer& operator=(const DX12RingBuffer&) = delete;
    DX12RingBuffer(DX12RingBuffer&&) = delete;
    DX12RingBuffer& operator=(DX12RingBuffer&&) = delete;

    uint64_t Allocate(uint64_t size);

    void SetTail(uint64_t tail) { m_Tail = tail; }

    uint64_t GetHead() const { return m_Head; }
    ID3D12Heap* GetDX12Heap() { return m_Heap; }

private:
    ID3D12Device10* m_Device = nullptr;
    ID3D12Heap* m_Heap = nullptr;
    uint64_t m_Tail = 0;
    uint64_t m_Head = 0;
    uint64_t m_Size = 0;

};

} // dx

#endif //DERANGED_RHI_DX12RINGBUFFER_H
