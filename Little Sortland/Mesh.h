#pragma once
#include "Core.h"
#include "Math.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <vector>
#include "Animation.h"


class mesh
{
public:
    struct STATIC_VERTEX
    {
        Vec3 pos;
        Vec3 normal;
        Vec4 tangent;
        float tu;
        float tv;
    };
};

struct Instance
{
    Matrix world;
};

class InstanceBuffer
{
public:

    ID3D12Resource* instanceBuffer = nullptr;
    D3D12_VERTEX_BUFFER_VIEW instanceView;
    unsigned int numInstances = 0;

    ~InstanceBuffer()
    {
        if (instanceBuffer)
            instanceBuffer->Release();
    }

    void init(Core* core, const std::vector<Instance>& instances)
    {
        numInstances = (unsigned int)instances.size();

        unsigned int instanceSizeInBytes = sizeof(Instance);


        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;


        D3D12_RESOURCE_DESC instanceDesc = {};
        instanceDesc.Width = numInstances * instanceSizeInBytes;
        instanceDesc.Height = 1;
        instanceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        instanceDesc.DepthOrArraySize = 1;
        instanceDesc.MipLevels = 1;
        instanceDesc.SampleDesc.Count = 1;
        instanceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;


        core->device->CreateCommittedResource(
            &heapprops,
            D3D12_HEAP_FLAG_NONE,
            &instanceDesc,
            D3D12_RESOURCE_STATE_COPY_DEST,
            nullptr,
            IID_PPV_ARGS(&instanceBuffer));


        core->uploadResource(
            instanceBuffer,
            instances.data(),
            numInstances * instanceSizeInBytes,
            D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);


        instanceView.BufferLocation = instanceBuffer->GetGPUVirtualAddress();
        instanceView.StrideInBytes = instanceSizeInBytes;
        instanceView.SizeInBytes = numInstances * instanceSizeInBytes;
    }

};

class VertexLayoutCache
{
public:
    ID3D12Resource* vertexBuffer = nullptr;
    ID3D12Resource* indexBuffer = nullptr;

    D3D12_VERTEX_BUFFER_VIEW vbView;
    D3D12_INDEX_BUFFER_VIEW ibView;
    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;




    unsigned int numMeshIndices = 0;
    ~VertexLayoutCache() {
        if (vertexBuffer) vertexBuffer->Release();
        if (indexBuffer) indexBuffer->Release();
        
    }

    static const D3D12_INPUT_LAYOUT_DESC& getStaticLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC inputLayoutStatic[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
        D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
        D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
        D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
        D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        };


        static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutStatic, 4 };
        return desc;
    }

    static const D3D12_INPUT_LAYOUT_DESC& getAnimatedLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC inputLayoutAnimated[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "BONEIDS", 0, DXGI_FORMAT_R32G32B32A32_UINT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "BONEWEIGHTS", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
              D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        };

        static const D3D12_INPUT_LAYOUT_DESC desc = {
            inputLayoutAnimated, 6
        };

        return desc;
    }

    static const D3D12_INPUT_LAYOUT_DESC& getInstancedLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC inputLayoutInstanced[] =
        {

            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
              0, D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT,
              0, D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT,
              0, D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
              0, D3D12_APPEND_ALIGNED_ELEMENT,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },


              { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT,
                1, 0,
                D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },

              { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT,
                1, 16,
                D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },

              { "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT,
                1, 32,
                D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },

              { "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT,
                1, 48,
                D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 }
        };

        static const D3D12_INPUT_LAYOUT_DESC desc =
        {
            inputLayoutInstanced, 8
        };

        return desc;
    }

    void init(Core* core, void* vertices, int vertexSizeInBytes,
        int numVertices, unsigned int* indices, int numIndices)
    {
        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        // Create vertex buffer
        D3D12_RESOURCE_DESC vbDesc = {};

        vbDesc.Width = numVertices * vertexSizeInBytes;
        vbDesc.Height = 1;
        vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        vbDesc.DepthOrArraySize = 1;
        vbDesc.MipLevels = 1;
        vbDesc.SampleDesc.Count = 1;
        vbDesc.SampleDesc.Quality = 0;
        vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        core->device->CreateCommittedResource(
            &heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
            D3D12_RESOURCE_STATE_COPY_DEST, NULL,
            IID_PPV_ARGS(&vertexBuffer));

        // Upload vertices
        core->uploadResource(
            vertexBuffer, vertices,
            numVertices * vertexSizeInBytes,
            D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        // Vertex buffer view
        vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
        vbView.StrideInBytes = vertexSizeInBytes;
        vbView.SizeInBytes = numVertices * vertexSizeInBytes;

        // Create index buffer
        D3D12_RESOURCE_DESC ibDesc = {};

        ibDesc.Width = numIndices * sizeof(unsigned int);
        ibDesc.Height = 1;
        ibDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        ibDesc.DepthOrArraySize = 1;
        ibDesc.MipLevels = 1;
        ibDesc.SampleDesc.Count = 1;
        ibDesc.SampleDesc.Quality = 0;
        ibDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        core->device->CreateCommittedResource(
            &heapprops, D3D12_HEAP_FLAG_NONE, &ibDesc,
            D3D12_RESOURCE_STATE_COPY_DEST, NULL,
            IID_PPV_ARGS(&indexBuffer));

        // Upload indices
        core->uploadResource(
            indexBuffer, indices,
            numIndices * sizeof(unsigned int),
            D3D12_RESOURCE_STATE_INDEX_BUFFER);

        // Index buffer view
        ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
        ibView.Format = DXGI_FORMAT_R32_UINT;
        ibView.SizeInBytes = numIndices * sizeof(unsigned int);

        numMeshIndices = numIndices;
    }

     void init(Core * core, std::vector<mesh::STATIC_VERTEX> vertices, std::vector<unsigned int> indices)
      {
            init(core, &vertices[0], sizeof(mesh::STATIC_VERTEX), vertices.size(), &indices[0], indices.size());
            inputLayoutDesc = VertexLayoutCache::getStaticLayout();
       }


     void init(Core* core, std::vector<ANIMATED_VERTEX> vertices, std::vector<unsigned int> indices)
     {
         init(core,
             &vertices[0],
             sizeof(ANIMATED_VERTEX),
             vertices.size(),
             &indices[0],
             indices.size());

         inputLayoutDesc = VertexLayoutCache::getAnimatedLayout();
     }

  

    void Draw(Core* core)
    {
            core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
            core->getCommandList()->IASetIndexBuffer(&ibView);
            core->getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
     }

    void DrawInstanced(Core* core, InstanceBuffer& instances)
    {
        
        D3D12_VERTEX_BUFFER_VIEW bufferViews[2];

        bufferViews[0] = vbView;
        bufferViews[1] = instances.instanceView;

        core->getCommandList()->IASetPrimitiveTopology(
            D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        core->getCommandList()->IASetVertexBuffers(
            0, 2, bufferViews);

        core->getCommandList()->IASetIndexBuffer(&ibView);

        // Draw multiple instances in one draw call
        core->getCommandList()->DrawIndexedInstanced(
            numMeshIndices,
            instances.numInstances,
            0, 0, 0);
    }


 };

 

class plane
{
public:
    VertexLayoutCache planeMesh;

    mesh::STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
    {
        mesh::STATIC_VERTEX v;
        v.pos = p;
        v.normal = n;
        v.tangent = Vec4(1.0f, 0.0f, 0.0f, -1.0f); 
        v.tu = tu;
        v.tv = tv;
        return v;

    }

    void init(Core* core)
    {

        std::vector<mesh::STATIC_VERTEX> vertices;
        vertices.push_back(addVertex(Vec3(-3, 0, -3), Vec3(0, 1, 0), 0, 0));
        vertices.push_back(addVertex(Vec3(3, 0, -3), Vec3(0, 1, 0), 1, 0));
        vertices.push_back(addVertex(Vec3(-3, 0, 3), Vec3(0, 1, 0), 0, 1));
        vertices.push_back(addVertex(Vec3(3, 0, 3), Vec3(0, 1, 0), 1, 1));
        std::vector<unsigned int> indices;
        indices.push_back(2); indices.push_back(1); indices.push_back(0);
        indices.push_back(1); indices.push_back(2); indices.push_back(3);
        planeMesh.init(core, vertices, indices);


    }

    void Draw(Core* core)
    {
        planeMesh.Draw(core);
    }
};

class cube
{
public:
    VertexLayoutCache cubeMesh;

    mesh::STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
    {
        mesh::STATIC_VERTEX v;

        v.pos = p;
        v.normal = n;
        v.tangent = Vec4(0, 0, 0, 1.0f);
        v.tu = tu;
        v.tv = tv;

        return v;
    }

    void init(Core* core)
    {
        std::vector<mesh::STATIC_VERTEX> vertices;
        Vec3 p0 = Vec3(-1.0f, -1.0f, -1.0f);
        Vec3 p1 = Vec3(1.0f, -1.0f, -1.0f);
        Vec3 p2 = Vec3(1.0f, 1.0f, -1.0f);
        Vec3 p3 = Vec3(-1.0f, 1.0f, -1.0f);
        Vec3 p4 = Vec3(-1.0f, -1.0f, 1.0f);
        Vec3 p5 = Vec3(1.0f, -1.0f, 1.0f);
        Vec3 p6 = Vec3(1.0f, 1.0f, 1.0f);
        Vec3 p7 = Vec3(-1.0f, 1.0f, 1.0f);

        vertices.push_back(addVertex(p0, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p1, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p2, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p3, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 0.0f));

        vertices.push_back(addVertex(p5, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p4, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p7, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p6, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 0.0f));

        vertices.push_back(addVertex(p4, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p0, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p3, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p7, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 0.0f));

        vertices.push_back(addVertex(p1, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p5, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p6, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p2, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 0.0f));

        vertices.push_back(addVertex(p3, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p2, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p6, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p7, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.0f));

        vertices.push_back(addVertex(p4, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 1.0f));
        vertices.push_back(addVertex(p5, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f));
        vertices.push_back(addVertex(p1, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 0.0f));
        vertices.push_back(addVertex(p0, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 0.0f));

        std::vector<unsigned int> indices;
        indices.push_back(0); indices.push_back(1); indices.push_back(2);
        indices.push_back(0); indices.push_back(2); indices.push_back(3);
        indices.push_back(4); indices.push_back(5); indices.push_back(6);
        indices.push_back(4); indices.push_back(6); indices.push_back(7);
        indices.push_back(8); indices.push_back(9); indices.push_back(10);
        indices.push_back(8); indices.push_back(10); indices.push_back(11);
        indices.push_back(12); indices.push_back(13); indices.push_back(14);
        indices.push_back(12); indices.push_back(14); indices.push_back(15);
        indices.push_back(16); indices.push_back(17); indices.push_back(18);
        indices.push_back(16); indices.push_back(18); indices.push_back(19);
        indices.push_back(20); indices.push_back(21); indices.push_back(22);
        indices.push_back(20); indices.push_back(22); indices.push_back(23);
        cubeMesh.init(core, vertices, indices);
    }
 
    void Draw(Core* core)
    {
        cubeMesh.Draw(core);
    }

};

class sphere
{
public:
    VertexLayoutCache sphereMesh;

    mesh::STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
    {
        mesh::STATIC_VERTEX v;

        v.pos = p;
        v.normal = n;
        v.tangent = Vec4(0, 0, 0, 1.0f);
        v.tu = tu;
        v.tv = tv;

        return v;
    }

    void init(Core* core,int rings, int segments, float radius)
    {
        std::vector<mesh::STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        constexpr float pi = 3.14159265358979323846f;

        for (int lat = 0; lat <= rings; lat++) {
            float theta = lat * pi / rings;
            float sinTheta = sinf(theta);
            float cosTheta = cosf(theta);
            for (int lon = 0; lon <= segments; lon++) {
                float phi = lon * 2.0f * pi / segments;
                float sinPhi = sinf(phi);
                float cosPhi = cosf(phi);
                Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta,
                    radius * sinTheta * sinPhi);

                Vec3 normal = position.normalize();
                float tu = 1.0f - (float)lon / segments;
                float tv = 1.0f - (float)lat / rings;
                vertices.push_back(addVertex(position, normal, tu, tv));

               
            }
        }

        //Create Sphere indices
            for (int lat = 0; lat < rings; lat++)
            {
                for (int lon = 0; lon < segments; lon++)
                {

                    int current = lat * (segments + 1) + lon;
                    int next = current + segments + 1;
                    indices.push_back(current);
                    indices.push_back(next);
                    indices.push_back(current + 1);
                    indices.push_back(current + 1);
                    indices.push_back(next);
                    indices.push_back(next + 1);
                }
            }

            sphereMesh.init(core, vertices, indices);
    } 

    void Draw(Core* core)
    {
        sphereMesh.Draw(core);
    }
};

//class hemisphere
//{
//public:
//    VertexLayoutCache hemisphereMesh;
//
//    int slices = 64;
//    int stacks = 32;
//
//    void init(Core* core)
//    {
//        std::vector<mesh::STATIC_VERTEX> vertices;
//        std::vector<unsigned int> indices;
//        constexpr float pi = 3.14159265358979323846f;
//
//        //generate vertices
//        for (int i = 0; i <= stacks; i++)
//        {
//            float v = float(i) / stacks;
//            float phi = v * pi / 2.0f;
//
//            for (int j = 0; j <= slices; j++)
//            {
//                float u = float(j) / slices;
//                float theta = u * 2.0f * pi;
//
//                mesh::STATIC_VERTEX vertex;
//
//                //calculate vertex position
//                vertex.pos = Vec3(sinf(phi) * cosf(theta), cosf(phi), sinf(phi) * sinf(theta));
//
//                vertex.normal = vertex.pos * -0.1f;
//
//                vertex.tangent = Vec4(-sinf(theta), 0.0f, cosf(theta), 1.0f);
//
//                vertex.tu = u;
//                vertex.tv = v;
//
//                vertices.push_back(vertex);
//
//            }
//        }
//
//        //generate indices
//        for (int i = 0; i < stacks; i++)
//        {
//            for (int j = 0; j < slices; j++)
//            {
//                unsigned int first = i * (slices + 1) + j;
//                unsigned int second = first + slices + 1;
//
//                // First triangle
//                indices.push_back(first);
//                indices.push_back(second);
//                indices.push_back(first + 1);
//
//                // Second triangle
//                indices.push_back(first + 1);
//                indices.push_back(second);
//                indices.push_back(second + 1);
//            }
//        }
//
//        hemisphereMesh.init(core, vertices, indices);
//
//    }
//
//    void Draw(Core* core)
//    {
//        hemisphereMesh.Draw(core);
//    }
//
//};
