//
// Created by alan on 13/08/2026.
//

#include "Backend/DX12/Internal/DX12RingBuffer.h"
#include "Debug.h"

namespace dx {
    DX12RingBuffer::DX12RingBuffer(ID3D12Device10* device, uint64_t size) {
    m_Device = device;
    m_Size = size;

    D3D12_HEAP_PROPERTIES heapProps = {
        .Type = D3D12_HEAP_TYPE_UPLOAD
    };

    D3D12_HEAP_DESC heapDesc = {
        .SizeInBytes = m_Size,
        .Properties =  heapProps,
        .Flags = D3D12_HEAP_FLAG_NONE
    };

    m_Device->CreateHeap(&heapDesc, IID_PPV_ARGS(&m_Heap));
}

DX12RingBuffer::~DX12RingBuffer() {
    if (m_Heap) {
        m_Heap->Release();
    }
}

uint64_t DX12RingBuffer::Allocate(uint64_t size) {
    uint64_t alignedSize = AlignUp(size, 256);

    if (m_Head + alignedSize > 512 * 512 * 4) {
        m_Head = 0;
    }

    if (m_Head < m_Tail && m_Head + alignedSize > m_Tail) {
        Debug::Assert(false, std::format(
            "RingBuffer Overflow: Head:{0} Tail:{1} AllocationSize:{2}", m_Head, m_Tail, alignedSize
        ));
    }

    uint64_t offset = m_Head;
    m_Head += alignedSize;

    return offset;
}

} // dx
