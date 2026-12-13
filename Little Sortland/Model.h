#pragma once
#include "Mesh.h"
#include "Texture.h"
#include "Shader.h"
#include <map>
#include <cstring>
#include "GEMLoader.h"
#include "Collision.h"

class Model
{
public:
    std::vector<std::unique_ptr<VertexLayoutCache>> meshes;
    std::vector<std::string> textureFilenames;
    AABB localBounds;//store the collision box of gem model in loccal space
    bool isAnimated = false;
    Animation animation;

    void load(Core* core, TextureManager& textures, const std::string& filename,
              const std::string& textureFolder = "")
    {
        GEMLoader::GEMModelLoader loader;

        std::vector<GEMLoader::GEMMesh> gemmeshes;

        GEMLoader::GEMAnimation gemanimation;
        //check model type
        isAnimated = loader.isAnimatedModel(filename);

       
        if (isAnimated)
        {
            loader.load(filename, gemmeshes, gemanimation);
        }
        else
        {
            loader.load(filename, gemmeshes);
        }

        localBounds = AABB();

        for (auto& source : gemmeshes)
        {
            auto part = std::make_unique<VertexLayoutCache>();

            if (isAnimated)
            {
                std::vector<ANIMATED_VERTEX> vertices;

                for (auto& vertex : source.verticesAnimated)
                {
                    ANIMATED_VERTEX v;

                    memcpy(&v, &vertex, sizeof(v));

                    localBounds.expand(v.pos);

                    vertices.push_back(v);
                }

                part->init(core, vertices, source.indices);
            }
            else
            {
                std::vector<mesh::STATIC_VERTEX> vertices;

                for (auto& vertex : source.verticesStatic)
                {
                    mesh::STATIC_VERTEX v;

                    memcpy(&v, &vertex, sizeof(v));

                    localBounds.expand(v.pos);

                    vertices.push_back(v);
                }

                part->init(core, vertices, source.indices);
            }

         
            std::string albedo =  source.material.find("albedo").getValue();

            albedo = textureFolder  + albedo.substr(albedo.find_last_of("/\\") + 1);

            textures.load(core, albedo);

            meshes.push_back(std::move(part));

            textureFilenames.push_back(albedo);
        }

        // Load skeleton and animation sequences
        if (isAnimated)
        {
            loadAnimation(gemanimation);
        }
    }

    void loadAnimation(GEMLoader::GEMAnimation& gemanimation)
    {
        for (int i = 0; i < gemanimation.bones.size(); i++)
        {
            Bone bone;

            bone.name = gemanimation.bones[i].name;

            memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));

            bone.parentIndex = gemanimation.bones[i].parentIndex;

            animation.skeleton.bones.push_back(bone);
        }

        //load global inverse matrix
        memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

        for (int i = 0; i < gemanimation.animations.size(); i++)
        {
            std::string name = gemanimation.animations[i].name;
            AnimationSequence aseq;

            aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;

            for (int n = 0; n < gemanimation.animations[i].frames.size(); n++)
            {
                AnimationFrame frame;

                for (int index = 0; index < gemanimation.animations[i].frames[n].positions.size(); index++)
                {
                    Vec3 p;
                    Quaternion q;
                    Vec3 s;

                    memcpy(&p, &gemanimation.animations[i].frames[n].positions[index], sizeof(Vec3));

                    frame.positions.push_back(p);

                    memcpy(&q, &gemanimation.animations[i].frames[n].rotations[index], sizeof(Quaternion));

                    frame.rotations.push_back(q);

                    memcpy(&s, &gemanimation.animations[i].frames[n].scales[index], sizeof(Vec3));

                    frame.scales.push_back(s);

                }

                aseq.frames.push_back(frame);
            }

            animation.animations.insert({ name,aseq });
        }
     
    }


    void Draw(Core* core, Shaders& shader, TextureManager& textures) {
        for (size_t i = 0; i < meshes.size(); ++i) {
            shader.updateTexturePS(core, "tex", textures.find(textureFilenames[i]));
            meshes[i]->Draw(core);
        }
    }

    void DrawInstanced(Core* core, Shaders& shader,
        TextureManager& textures, InstanceBuffer& instances)
    {
        for (size_t i = 0; i < meshes.size(); ++i)
        {
            shader.updateTexturePS(
                core, "tex", textures.find(textureFilenames[i]));

            meshes[i]->DrawInstanced(core, instances);
        }
    }

    void DrawAnimated(Core* core, Shaders& shader, TextureManager& textures, AnimationInstance& instance, Matrix& world, Matrix& vp)
    {
        shader.updateConstantBuffers("W", &world);
        shader.updateConstantBuffers("VP", &vp);
        shader.updateConstantBuffers("bones", instance.matrices.data());

        shader.apply(core);

        for (int i = 0; i < meshes.size(); i++)
        {
            shader.updateTexturePS(
                core, "tex", textures.find(textureFilenames[i]));

            meshes[i]->Draw(core);
        }
    }
};
