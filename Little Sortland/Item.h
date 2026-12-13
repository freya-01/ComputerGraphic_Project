#pragma once
#include "Model.h"
#include <cstdlib>
#include <ctime>

enum class ItemType
{
    Plants,
    Apple,
    Cake,
    Fish,
    Octopus,
    Shell,
    TrashCup01,
    TrashCup02

};

enum class ItemState
{
    Inactive,
    Spawned,
    Carried

};

class Item
{
public:

    ItemType type = ItemType::Plants;
    ItemState state = ItemState::Inactive;

    Model* model = nullptr;

    Vec3 position = Vec3(0, 0, 0);
    Vec3 scale = Vec3(0.01f, 0.01f, 0.01f);

    float rotation = 0.0f;

    Matrix world;

    void updateWorld()
    {
        Matrix T = Matrix::Translation(position);
        Matrix R = Matrix::Rotation_Y(rotation);
        Matrix S = Matrix::Scaling(scale);

        world = T * R * S;
    }

    void spawn(const Vec3& spawnPosition)
    {
        position = spawnPosition;

        state = ItemState::Spawned;

        updateWorld();
    }
    // setting single item inactive
    void release()
    {
        state = ItemState::Inactive;
    }

    void draw(Core* core, Shaders& shader, TextureManager& textures, Matrix& vp)
    {
        if (state == ItemState::Inactive)
            return;

        shader.updateConstantBuffers("W", &world);
        shader.updateConstantBuffers("VP", &vp);

        shader.apply(core);

        model->Draw(core, shader, textures);
    }
};

class ItemPool
{
public:
    static constexpr int itemCount = 8;

    Model models[itemCount];

    Item items[itemCount];

    int activeIndex = -1;

    void init(Core* core, TextureManager& textures)
    {
        std::string names[itemCount] =
        {
            "Plants",
            "Apple",
            "Cake",
            "Fish",
            "Octopus",
            "Shell",
            "TrashCup01",
            "TrashCup02"
        };

        for (int i = 0; i < itemCount; i++)
        {
            std::string folder = "../Resource/" + names[i] + "/";

            std::string modelPath = folder + names[i] + ".gem";

            std::string texturePath = folder + "Textures/";

            models[i].load(core, textures, modelPath, texturePath);
            
            items[i].model = &models[i];

            items[i].type = static_cast<ItemType>(i);

            items[i].state = ItemState::Inactive;


        }

        items[0].scale = Vec3(0.01f, 0.01f, 0.01f); // Plants
        items[1].scale = Vec3(0.015f, 0.015f, 0.015f); // Apple
        items[2].scale = Vec3(0.025f, 0.025f, 0.025f); // Cake
        items[3].scale = Vec3(0.015f, 0.015f, 0.015f); // Fish
        items[4].scale = Vec3(0.013f, 0.013f, 0.013f); // Octopus
        items[5].scale = Vec3(0.02f, 0.02f, 0.02f); // Shell
        items[6].scale = Vec3(0.025f, 0.025f, 0.025f); // TrashCup01
        items[7].scale = Vec3(0.002f, 0.002f, 0.002f);// TrashCup02


    }

    void draw(Core* core, Shaders& shader,
        TextureManager& textures, Matrix& vp)
    {
        if (activeIndex == -1)
            return;

        items[activeIndex].draw(core, shader, textures, vp);
    }

    void spawnRandom( const Vec3& spawnPosition, const int availableItems[], int availableCount)
    {
        if (activeIndex != -1 || availableCount == 0)
            return;

        activeIndex = availableItems[rand()% availableCount];

        items[activeIndex].spawn(spawnPosition);
    }
    
    //recycle items and reset activeIndex
    void release()
    {
        if (activeIndex == -1)
            return;
        items[activeIndex].release();

        activeIndex = -1;
    }

    void pickup(const Vec3& playerPosition)
    {
        if (activeIndex == -1)
            return;

        Item& item = items[activeIndex];

        if (item.state != ItemState::Spawned)
            return;

        float dx = playerPosition.x - item.position.x;
        float dz = playerPosition.z - item.position.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance < 1.5f)
        {
            item.state = ItemState::Carried;
        }
    }

    void update(const Vec3& playerPosition)
    {
        if (activeIndex == -1)
            return;

        Item& item = items[activeIndex];

        if (item.state == ItemState::Carried)
        {
            item.position = playerPosition + Vec3(0.0f, 0.9f, 0.0f);

            item.updateWorld();
        }

    }
};