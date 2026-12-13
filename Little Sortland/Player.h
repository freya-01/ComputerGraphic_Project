#pragma once
#include "Model.h"
#include "Window.h"
#include "Level.h"
#include <vector>

class Player
{
public:

    Model model;
    AnimationInstance animation;

    Vec3 position = Vec3(0.0f, 0.0f, -2.0f);
    Vec3 scale = Vec3(0.01f, 0.01f, 0.01f);

    float rotation = 0.0f;
    float moveSpeed = 3.0f;

    Matrix world;
    AABB worldBounds;

    bool isMoving = false;
    bool previousE = false;
    float groundMinX = -6.5f;
    float groundMaxX = 5.5f;
    float groundMinZ = -6.0f;
    float groundMaxZ = 6.0f;

    void init(Core* core, TextureManager& textures, const std::string& filename, const std::string& textureFolder)
    {
        model.load(core, textures, filename, textureFolder);

        animation.init(&model.animation);

        updateWorld();
    }

    void updateWorld()
    {
        Matrix T = Matrix::Translation(position);

        Matrix R = Matrix::Rotation_Y(rotation);

        Matrix S = Matrix::Scaling(scale);

        world = T * R * S;

        worldBounds = model.localBounds.toWorld(world);
    }

    void update(float dt)
    {
        if (isMoving)
        {

            animation.update("PlayerRig|walk", dt);
        }
        else
        {
            animation.update("PlayerRig|Idel", dt);
        }

        updateWorld();
    }

    void draw(Core* core, Shaders& shader, TextureManager& textures, Matrix& vp)
    {
        model.DrawAnimated(core, shader, textures, animation, world, vp);
    }
    //check whether the player is outside the ground
    bool outsideGround()
    {
        return worldBounds.min.x < groundMinX ||
            worldBounds.max.x > groundMaxX ||
            worldBounds.min.z < groundMinZ ||
            worldBounds.max.z > groundMaxZ;
    }

    //move player relative to camera direction
    void move(Window& win, const Vec3& forward, const  Vec3& right, float dt, const std::vector<LevelObject>& objects)
    {
        Vec3 direction(0, 0, 0);
        if (win.keys['W'])
            direction = direction + forward;

        if (win.keys['S'])
            direction = direction - forward;

        if (win.keys['A'])
            direction = direction - right;

        if (win.keys['D'])
            direction = direction + right;

        float length = sqrtf( direction.x * direction.x + direction.z * direction.z);

        isMoving = length > 0.0f;

        if (isMoving)
        {
            //normalize to keep the same movement speed when press two keys
            direction = direction * (1.0f / length);

            Vec3 movement = direction * moveSpeed * dt;
            Vec3 oldPosition = position;

           
            position.x += movement.x;
            updateWorld();

            //restore x pos if collision occurs
            if (checkCollision(objects) || outsideGround())
            {
                position.x = oldPosition.x;
                updateWorld();
            }
            
            position.z += movement.z;
            updateWorld();

            if (checkCollision(objects) || outsideGround())
            {
                position.z = oldPosition.z;
                updateWorld();
            }


        }

    }

    bool checkCollision(const std::vector<LevelObject>& objects)
    {
        for (const LevelObject& object : objects)
        {
            if (!object.visible || !object.collidable)
            {
                continue;
            }
            if (worldBounds.intersects(object.worldBounds))
            {
                return true;

            }
        }

        return false;
    }

    bool interact(Window& win)
    {
        bool currentE = win.keys['E'];

        bool pressed = currentE && !previousE;

        previousE = currentE;

        return pressed;
    }

};