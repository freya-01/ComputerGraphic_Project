#pragma once

#include "Core.h"

struct ConstantBufferVariable 
{
    unsigned int offset;
    unsigned int size;
};


class ConstantBuffer {
public:
    ID3D12Resource* constantBuffer;
    unsigned char* buffer;
    unsigned int cbSizeInBytes;
    unsigned int maxDrawCalls; // NumInstances
    unsigned int offsetIndex;

    std::string cbuffname;
    std::map<std::string, ConstantBufferVariable> constantBufferData;

    void init(Core* core, unsigned int sizeInBytes, unsigned int _maxDrawCalls = 1024) {
        cbSizeInBytes = (sizeInBytes + 255) & ~255;
        maxDrawCalls = _maxDrawCalls;
        unsigned int cbSizeInBytesAligned = cbSizeInBytes * maxDrawCalls;
        offsetIndex = 0;
        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC cbDesc = {};
        cbDesc.Width = cbSizeInBytesAligned;
        cbDesc.Height = 1;
        cbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        cbDesc.DepthOrArraySize = 1;
        cbDesc.MipLevels = 1;
        cbDesc.SampleDesc.Count = 1;
        cbDesc.SampleDesc.Quality = 0;
        cbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &cbDesc, D3D12_RESOURCE_STATE_GENERIC_READ, NULL,
            IID_PPV_ARGS(&constantBuffer));
        constantBuffer->Map(0, NULL, (void**)&buffer);


    }

    // Ring buffer of maxDrawCalls slots, so CPU never overwrites a slot the GPU may still be reading
    // name = variable name
    void update(std::string name, void* data) {
        ConstantBufferVariable cbVariable = constantBufferData[name];
        unsigned int offset = offsetIndex * cbSizeInBytes;
        memcpy(&buffer[offset + cbVariable.offset], data, cbVariable.size);
    }
    void next() {
        offsetIndex++;
        if (offsetIndex >= maxDrawCalls) offsetIndex = 0;
    }
    // get address of constant buffer in use
    D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() {
        return (constantBuffer->GetGPUVirtualAddress() + (offsetIndex * cbSizeInBytes));
    }
};

class Shaders {
public:
    ID3DBlob* vertexShader;
    ID3DBlob* pixelShader;
    std::string vertexShaderStr;
    std::string pixelShaderStr;

    ID3DBlob* status;
    HRESULT hr;
    std::vector<ConstantBuffer> vsConstantBuffers, psConstantBuffers;
    std::map<std::string, int> textureBindPoints;
    void updateTexturePS(Core* core, const std::string& name, int heapOffset) {
        int bindPoint = textureBindPoints.at(name);
        int base = heapOffset - bindPoint;
        if (base < 0 || base + 8 > core->srvHeap.capacity)
            throw std::runtime_error("Invalid texture table range");
        auto handle = core->srvHeap.gpuHandle;
        handle.ptr += UINT64(base) * core->srvHeap.incrementSize;
        core->getCommandList()->SetGraphicsRootDescriptorTable(2, handle);
    }

    void init(Core* core, std::string vs, std::string ps)
    {
        vertexShaderStr = Read("Shader/" + vs + ".txt");
        VS_compiler();
        reflect(core, vertexShader, vsConstantBuffers);
        pixelShaderStr = Read("Shader/" + ps +".txt");
        PS_compiler();
        reflect(core, pixelShader, psConstantBuffers);


    }
    std::string Read(std::string filename)
    {


        std::ifstream file(filename);
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
    void VS_compiler() {
        hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
            NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
        if (FAILED(hr)) {
            MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Vertex shader compilation failed", 0);
            exit(0);
        }
    }
    void PS_compiler() {
        hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
            NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
        if (FAILED(hr)) {
            MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader compilation failed", 0);
            exit(0);
        }
    }
    // reads cbuffer names, variable names, offsets and sizes from the compiled blob
    // removes the need for hand-written CPU structs and manual padding
    void reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& targetBuffers);

    void apply(Core* core) {
        for (int i = 0; i < vsConstantBuffers.size(); i++) {
            core->getCommandList()->SetGraphicsRootConstantBufferView(0, vsConstantBuffers[i].getGPUAddress());
            vsConstantBuffers[i].next();
        }
        for (int i = 0; i < psConstantBuffers.size(); i++) {
            core->getCommandList()->SetGraphicsRootConstantBufferView(1, psConstantBuffers[i].getGPUAddress());
            psConstantBuffers[i].next();
        }
    }

    void updateConstantBuffers(std::string variablename, void* data)
    {
        for (int i = 0; i < vsConstantBuffers.size(); i++) {
            if (vsConstantBuffers[i].constantBufferData.find(variablename) != vsConstantBuffers[i].constantBufferData.end())
                vsConstantBuffers[i].update(variablename, data);
        }
        for (int i = 0; i < psConstantBuffers.size(); i++) {
            if (psConstantBuffers[i].constantBufferData.find(variablename) != psConstantBuffers[i].constantBufferData.end())
                psConstantBuffers[i].update(variablename, data);
        }
    }
};
// compile each shader once, reuse by name

class ShadersManager {
public:
    std::map<std::string, Shaders> shaders;
    PSOManager psos;

    void init(Core* core);

    void bind(Core* core, const std::string& name);

    // name = shadername
    void load(Core* core, std::string vs, std::string ps, std::string name) {
        if (shaders.find(name) != shaders.end())
            return;
        Shaders s;
        s.init(core, vs, ps);
        shaders.insert({ name, s });
    }
    Shaders& get(std::string name) {
        if (shaders.find(name) == shaders.end()) exit(0);
        return shaders[name];
    }
};
