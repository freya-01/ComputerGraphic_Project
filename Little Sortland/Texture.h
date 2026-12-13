#pragma once
#include "Core.h"
#include "stb_image.h"
#include <memory>

class Texture
{
public:
    int width = 0;
    int height = 0;
    //srgb for colour maps, UNORM for normal
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

    ID3D12Resource* tex = nullptr;
    int heapOffset = -1;

    ~Texture()
    {
        if (tex)
            tex->Release();
    }

    //create GPU tex from image pixel data
    void init(Core* core, int width, int height, const unsigned char* data)
    {
        //store the tex
        D3D12_HEAP_PROPERTIES heapDesc = {};
        heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapDesc.CreationNodeMask = 1;
        heapDesc.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC textureDesc = {};
        textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        textureDesc.Width = width;
        textureDesc.Height = height;
        textureDesc.DepthOrArraySize = 1;
        textureDesc.MipLevels = 1; 
        textureDesc.Format = format;
        textureDesc.SampleDesc.Count = 1;

        if (FAILED(
            core->device->CreateCommittedResource(
                &heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&tex)
            )))
        {
            throw std::runtime_error("Texture creation failed ");

        }

        //calculate the required memory size and row alignment
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
        UINT64 size = 0;

        core->device->GetCopyableFootprints(&textureDesc, 0, 1, 0, &footprint, nullptr, nullptr, &size);

        std::vector<unsigned char> uploadData(size, 0);
        size_t rowBytes = size_t(width) * 4;

        //copy each row 
        for (int y = 0; y < height; y++)
        {
            unsigned char* dst = uploadData.data()
                + footprint.Offset
                + y * size_t(footprint.Footprint.RowPitch);
            const unsigned char* src = data + y * rowBytes;

            memcpy(dst, src, rowBytes);
        }

        core->uploadResource(
            tex, uploadData.data(),
            static_cast<unsigned int>(size),
            D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
            &footprint

        );

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;

        heapOffset = core->srvHeap.used;

        //only t0 contains the texture
        for (int i = 0; i < 8; i++)
        {
            core->device->CreateShaderResourceView(
                i == 0 ? tex : nullptr,
                &srvDesc,
                core->srvHeap.getNextCPUHandle()

            );
        }
        
    }

    
    void load(Core* core, const std::string& filename)
    {
        int channels = 0;
        unsigned char* texels = stbi_load(
            filename.c_str(), &width, &height, &channels, 4
        );

        if (!texels)
        {
            throw std::runtime_error("cannot load texture : " + filename);
        }

        channels = 4;

        init(core, width, height, texels);

        stbi_image_free(texels);
    }
};

class TextureManager
{
public:
    std::map<std::string, std::unique_ptr<Texture>> textures;

    void load(Core* core, const std::string& filename, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
    {
        if (textures.find(filename) != textures.end())
            return;
        
        auto texture = std::make_unique<Texture>();

        texture->format = format;
        texture->load(core, filename);

        textures[filename] = std::move(texture);
    }

    int find(const std::string& filename)
    {
        return textures.at(filename)->heapOffset;
    }

    Texture* get(const std::string& filename)
    {
        return textures.at(filename).get();
    }

    void setNormalMap(Core* core,
        const std::string& albedo,
        const std::string& normal)
    {
        Texture* normalTexture = get(normal);

      
        D3D12_CPU_DESCRIPTOR_HANDLE handle =
            core->srvHeap.cpuHandle;

        handle.ptr += SIZE_T(find(albedo) + 1)
            * core->srvHeap.incrementSize;

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};

        srvDesc.Shader4ComponentMapping =
            D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

        srvDesc.Format = normalTexture->format;

        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;

        srvDesc.Texture2D.MipLevels = 1;

        core->device->CreateShaderResourceView(
            normalTexture->tex, &srvDesc, handle);
    }
};