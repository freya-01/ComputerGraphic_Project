#pragma once
#include <d3d12.h>
#include <stdexcept>

class descriptorHeap {
public:
    ID3D12DescriptorHeap* heap = nullptr;
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = {};
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = {};
    unsigned int incrementSize = 0;
    int used = 0, capacity = 0;
    void init(ID3D12Device5* device, int num) {
        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.NumDescriptors = num;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap))))
            throw std::runtime_error("Descriptor heap creation failed");
        cpuHandle = heap->GetCPUDescriptorHandleForHeapStart();
        gpuHandle = heap->GetGPUDescriptorHandleForHeapStart();
        incrementSize = device->GetDescriptorHandleIncrementSize(desc.Type);
        capacity = num;
        used = 0;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE getNextCPUHandle() {
        if (used >= capacity) throw std::runtime_error("SRV heap full");
        auto handle = cpuHandle;
        handle.ptr += SIZE_T(used++) * incrementSize;
        return handle;
    }
};
