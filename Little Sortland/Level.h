#pragma once
#include "Math.h"
#include "Model.h"
#include "Windows.h"
#include "Collision.h"
#include "Shader.h"
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <map>

#include <iomanip>
#include <memory>
#include <stdexcept>
struct Transform
{
    Vec3 position;
    Vec3 rotation;
    Vec3 scale;

    //get position, rotation and scale of model from Blender original cordination in level.txt
    Matrix getWorldMatrix()
    {
        

       Matrix T = Matrix::Translation(
           position.x,
            position.y,
            position.z
            
             );
  
        Matrix R = Matrix::Rotation_X(rotation.x) * Matrix::Rotation_Y(rotation.y) * Matrix::Rotation_Z(rotation.z);

        Matrix S = Matrix::Scaling(scale.x, scale.y, scale.z);


        return T * R * S;

    };

   
};

struct LevelObject
{
    std::string type;
    std::string subtype;
    std::string name;
    std::string path;
    Transform transform;
    Matrix world;
    //control whether the object is rendered 
    bool visible = true;
    bool collidable = true;

    AABB worldBounds;

};

class level
{
public:

    //sotre different transform data
    std::vector<LevelObject> objects;
    //store model data, if we need instancing we only need to get once assstes data but different transform data
    std::map<std::string, std::unique_ptr<Model> > assets;
    std::map<std::string, std::vector<Instance>> instanceGroups;
    std::map<std::string, std::unique_ptr<InstanceBuffer>> instanceBuffers;

    void load(Core* core, TextureManager& textures, const std::string& filename, const std::string& assetsFolder)
    {
        std::ifstream file(filename);

        //check whether the level file exsits
        if (!file.is_open())
        {
            throw std::runtime_error("cannot open level file: " + filename);

        }

        std::string line;

        //read each line from level.txt
        while (std::getline(file, line))
        {
            std::istringstream stream(line);

            LevelObject object;

            if (!(stream >> object.type))
                continue;
         
            if (object.type[0] == '#')
                continue;

            if (object.type != "model")
                continue;

            stream >> object.subtype;
         
            if (object.subtype != "static")
                continue;



            //to see if all the data in that line readed
            if (!(stream >> std::quoted(object.name) >>std::quoted(object.path)

                >> object.transform.position.x
                >> object.transform.position.y
                >> object.transform.position.z

                >> object.transform.rotation.x
                >> object.transform.rotation.y
                >> object.transform.rotation.z

                >> object.transform.scale.x
                >> object.transform.scale.y
                >> object.transform.scale.z

                ))
            {
                throw std::runtime_error("invalid level data: " + line);
            }
            
            //read optional visibility and collision setting
            stream >> object.visible >> object.collidable;

            //calculate world matrix
            object.world = object.transform.getWorldMatrix();

            //load each assets once
            if (assets.find(object.path) == assets.end())
            {
                std::string modelPath = assetsFolder + object.path;
                std::string modelFolder = modelPath.substr(0, modelPath.find_last_of("/\\") + 1);

                std::string texturePath = modelFolder + "Textures/";

                std::ifstream modelFile(modelPath, std::ios::binary);

                if (!modelFile.is_open())
                {
                    throw std::runtime_error("cannot open model: " + modelPath);


                }

                modelFile.close();

                //using smart pointer to manager gem file and store the data to assets
                auto model = std::make_unique<Model>();

                model->load(core, textures, modelPath, texturePath);

                assets[object.path] = std::move(model);

            }

            //calculate the bounding box in world space
            Model* model = assets.at(object.path).get();
            AABB localBounds = model->localBounds;
            object.worldBounds = localBounds.toWorld(object.world);

            objects.push_back(object);
         

  

        }
    }

    void initInstances(Core* core)
    {
        instanceGroups.clear();
        instanceBuffers.clear();

        for (auto& object : objects)
        {

            Instance instance;
            instance.world = object.world;

            instanceGroups[object.path].push_back(instance);
        }

        
        for (auto& group : instanceGroups)
        {
            auto buffer = std::make_unique<InstanceBuffer>();

            buffer->init(core, group.second);

            //count visible instances
            unsigned int visibleCount = 0;
            for (auto& object : objects)
            {
                if (object.path == group.first && object.visible)
                {
                    visibleCount++;
                }

            }
            buffer->numInstances = visibleCount;

            instanceBuffers[group.first] = std::move(buffer);
        }

    }
    // Only update if the visibility state changes
    void setVisible(Core* core, const std::string& name, bool visible)
    {
      
        for (auto& object : objects)
        {
            if (object.name == name && object.visible != visible)
            {
                object.visible = visible;

                // Update visible instance count
                unsigned int visibleCount = 0;

                for (auto& other : objects)
                {
                    if (other.path == object.path && other.visible)
                    {
                        visibleCount++;
                    }
                }

                instanceBuffers.at(object.path)->numInstances = visibleCount;
               
                break;
            }
        
        }
    }

    void draw(Core* core, Shaders& shader, TextureManager& textures, Matrix& vp)
    {
        for (auto& object : objects)
        {
            if (!object.visible)
                continue;

            //get world matrix for every oject
            shader.updateConstantBuffers("W", &object.world);
            shader.updateConstantBuffers("VP", &vp);
            shader.apply(core);

            
            Model& model = *assets.at(object.path);

            model.Draw(core, shader, textures);

        }
    }

    void drawInstanced(Core* core, Shaders& shader, TextureManager& textures, Matrix& vp, float time)
    {

        for (auto& group : instanceBuffers)
        {
           
            //only apply wind animation to tree
            float windStrength = 0.0f;
            if (group.first == "Trees/acacia.gem")
            {
                windStrength = 0.05f;
            }

            
            shader.updateConstantBuffers("VP", &vp);
            shader.updateConstantBuffers("time", &time);
            shader.updateConstantBuffers("windStrength", &windStrength);
            shader.apply(core);

           
            Model& model = *assets.at(group.first);
            InstanceBuffer& instances = *group.second;

                      
            model.DrawInstanced(core, shader, textures, instances);
        }
    }
};
