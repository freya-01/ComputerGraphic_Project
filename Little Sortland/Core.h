#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <d3d12shader.h>
#include <cstring>
#include <climits>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <vector>
#include <unordered_map>
#include <map>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>
#include "DescriptorHeap.h"

#pragma comment(lib, "d3d12")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "d3dcompiler.lib")


// transition from COPY_DEST to VERTEX_AND_CONSTANT_BUFFER before drawing
class Barrier {
public:
    static void add(ID3D12Resource* res, D3D12_RESOURCE_STATES first, D3D12_RESOURCE_STATES second,
        ID3D12GraphicsCommandList4* commandList) {
        D3D12_RESOURCE_BARRIER rb = {};
        rb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        rb.Transition.pResource = res;
        rb.Transition.StateBefore = first;
        rb.Transition.StateAfter = second;
        rb.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        commandList->ResourceBarrier(1, &rb);
    }
};
class GPUFence {
public:
    ID3D12Fence* fence;
    HANDLE eventHandle;
    UINT64 value = 0;
    void create(ID3D12Device5* device) {
        device->CreateFence(value, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
        eventHandle = CreateEvent(NULL, FALSE, FALSE, NULL);
    }
    void signal(ID3D12CommandQueue* queue) {
        queue->Signal(fence, ++value);
    }
    void wait() {
        if (fence->GetCompletedValue() < value) {
            fence->SetEventOnCompletion(value, eventHandle);
            WaitForSingleObject(eventHandle, INFINITE);
        }
    }
    ~GPUFence() {
        CloseHandle(eventHandle);
        fence->Release();
    }
};

class Core {
public:
    IDXGIAdapter1* adapter;
    ID3D12Device5* device;
    ID3D12CommandQueue* graphicsQueue;
    ID3D12CommandQueue* copyQueue;
    ID3D12CommandQueue* computeQueue;
    IDXGISwapChain3* swapchain;

    ID3D12CommandAllocator* graphicsCommandAllocator[2];
    ID3D12GraphicsCommandList4* graphicsCommandList[2];

    ID3D12DescriptorHeap* backbufferHeap;
    ID3D12Resource** backbuffers;

    GPUFence graphicsQueueFence[2];

    ID3D12DescriptorHeap* dsvHeap;
    ID3D12Resource* dsv;
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;

    D3D12_VIEWPORT viewport;
    D3D12_RECT scissorRect;

    // root signature
    ID3D12RootSignature* rootSignature;
    descriptorHeap srvHeap;

    void init(HWND hwnd, int _width, int _height);
    void ResetCommandList();
    ID3D12GraphicsCommandList4* getCommandList() {
        unsigned int frameIndex = swapchain->GetCurrentBackBufferIndex();
        return graphicsCommandList[frameIndex];
    }
    void runCommandList();
    void flushGraphicsQueue() {
        graphicsQueueFence[0].signal(graphicsQueue);
        graphicsQueueFence[0].wait();
    }

    void uploadResource(ID3D12Resource* dstResource, const void* data, unsigned int size, D3D12_RESOURCE_STATES targetState, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* texFootprint = NULL);

    void beginFrame();
    void finishFrame();

    // to set common draw functionality
    // can be put in beginFrame() but sometimes may need it to do sth else
    void beginRenderPass() {
       
        getCommandList()->RSSetViewports(1, &viewport);
        getCommandList()->RSSetScissorRects(1, &scissorRect);
        getCommandList()->SetGraphicsRootSignature(rootSignature);
        getCommandList()->SetDescriptorHeaps(1, &srvHeap.heap);
    }
    int frameIndex() {
        return swapchain->GetCurrentBackBufferIndex();
    }
};

// PSO: immutable pipeline state object, created once at startup
// Root signature must exist before creating PSOs
class PSOManager {
public:
    std::unordered_map<std::string, ID3D12PipelineState*> psos;

    // call after creating shaders and layout
    void createPSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout, D3D12_FILL_MODE fillMode = D3D12_FILL_MODE_SOLID, bool transparent = false, bool isUI = false);//add fill mode to draw wireframe 
   

    void bind(Core* core, std::string name) {
        core->getCommandList()->SetPipelineState(psos[name]);
    }
};

