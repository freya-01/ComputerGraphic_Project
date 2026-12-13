#include "Shader.h"
#include "Mesh.h"

// Shaders class
void Shaders::reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& targetBuffers) 
{
    ID3D12ShaderReflection* reflection;
    D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
    D3D12_SHADER_DESC desc;
    reflection->GetDesc(&desc);

    for (int i = 0; i < desc.ConstantBuffers; i++) {
        ConstantBuffer buffer;
        ID3D12ShaderReflectionConstantBuffer* constantBuffer = reflection->GetConstantBufferByIndex(i);
        D3D12_SHADER_BUFFER_DESC cbDesc;
        constantBuffer->GetDesc(&cbDesc);
        buffer.cbuffname = cbDesc.Name;
        for (int j = 0; j < cbDesc.Variables; j++) {
            ID3D12ShaderReflectionVariable* var = constantBuffer->GetVariableByIndex(j);
            D3D12_SHADER_VARIABLE_DESC vDesc;
            var->GetDesc(&vDesc);
            ConstantBufferVariable bufferVariable;
            // offsets are decided by the HLSL compiler (16-byte packing)
            bufferVariable.offset = vDesc.StartOffset;
            bufferVariable.size = vDesc.Size;
            buffer.constantBufferData.insert({ vDesc.Name, bufferVariable });
        }
        buffer.init(core, cbDesc.Size);
        targetBuffers.push_back(buffer);
    }
    if (shader == pixelShader) {
        for (UINT i = 0; i < desc.BoundResources; ++i) {
            D3D12_SHADER_INPUT_BIND_DESC bindDesc = {};
            reflection->GetResourceBindingDesc(i, &bindDesc);
            if (bindDesc.Type == D3D_SIT_TEXTURE)
                textureBindPoints[bindDesc.Name] = bindDesc.BindPoint;
        }
    }
    reflection->Release();
}

void ShadersManager::init(Core* core)
{
    //load shaders
    load(core, "VertexShader", "PixelShader", "StaticModel");

    load(core, "CollisionVertexShader", "CollisionPixelShader", "Collision");

    load(core, "GroundVertexShader", "GroundPixelShader", "Ground");

    load(core, "InstancedVertexShader", "PixelShader", "InstancedModel");

    load(core, "AnimationShader", "PixelShader", "AnimatedModel");

    load(core, "VertexShader", "TransparentPixelShader", "TransparentModel");

    load(core, "SkyVertexShader", "SkyPixelShader", "Sky");

    load(core, "UIVertexShader", "UIPixelShader", "UI");

    load(core, "UIVertexShader", "FontPixelShader", "Font");

    //create PSOs
    Shaders& shader = get("StaticModel");
    Shaders& collisionShader = get("Collision");
    Shaders& groundShader = get("Ground");
    Shaders& instancedShader = get("InstancedModel");
    Shaders& animatedShader = get("AnimatedModel");
    Shaders& transparentShader = get("TransparentModel");
    Shaders& skyShader = get("Sky");
    Shaders& uiShader = get("UI");
    Shaders& fontShader = get("Font");

    psos.createPSO(core, "StaticModel", shader.vertexShader, shader.pixelShader, VertexLayoutCache::getStaticLayout());
    psos.createPSO(core, "Collision", collisionShader.vertexShader, collisionShader.pixelShader, VertexLayoutCache::getStaticLayout(), D3D12_FILL_MODE_WIREFRAME);

    psos.createPSO(core, "Ground", groundShader.vertexShader, groundShader.pixelShader, VertexLayoutCache::getStaticLayout());

    psos.createPSO(core, "InstancedModel", instancedShader.vertexShader, instancedShader.pixelShader, VertexLayoutCache::getInstancedLayout());

    psos.createPSO(core, "AnimatedModel", animatedShader.vertexShader, animatedShader.pixelShader, VertexLayoutCache::getAnimatedLayout());

    psos.createPSO(core, "TransparentModel", transparentShader.vertexShader, transparentShader.pixelShader, VertexLayoutCache::getStaticLayout(), D3D12_FILL_MODE_SOLID, true);

    psos.createPSO(core, "Sky", skyShader.vertexShader, skyShader.pixelShader, VertexLayoutCache::getStaticLayout());

    psos.createPSO(core, "UI", uiShader.vertexShader, uiShader.pixelShader, VertexLayoutCache::getStaticLayout(), D3D12_FILL_MODE_SOLID, true, true);

    psos.createPSO(core, "Font", fontShader.vertexShader, fontShader.pixelShader, VertexLayoutCache::getStaticLayout(), D3D12_FILL_MODE_SOLID, true, true);

}

void ShadersManager::bind(Core* core, const std::string& name)
{
    psos.bind(core, name);
}