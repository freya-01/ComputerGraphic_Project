#pragma once
#include "Math.h"
#include "Mesh.h"
#include "Shader.h"
#include <algorithm>
#include <limits>

struct AABB
{
    Vec3 min;
    Vec3 max;

    AABB()
    {
        //initialise empty bounds before processing mesh vertices
        float maxValue = (std::numeric_limits<float>::max)();

        min = Vec3(maxValue, maxValue, maxValue);
        max = Vec3(-maxValue, -maxValue, -maxValue);
    }

    void expand(const Vec3& point)
    {
        min.x = (std::min)(min.x, point.x);
        min.y = (std::min)(min.y, point.y);
        min.z = (std::min)(min.z, point.z);

        max.x = (std::max)(max.x, point.x);
        max.y = (std::max)(max.y, point.y);
        max.z = (std::max)(max.z, point.z);

    }

    void getCorners(Vec3 corners[8]) const
    {
        corners[0] = Vec3(min.x, min.y, min.z);
        corners[1] = Vec3(max.x, min.y, min.z);
        corners[2] = Vec3(min.x, max.y, min.z);
        corners[3] = Vec3(max.x, max.y, min.z);

        corners[4] = Vec3(min.x, min.y, max.z);
        corners[5] = Vec3(max.x, min.y, max.z);
        corners[6] = Vec3(min.x, max.y, max.z);
        corners[7] = Vec3(max.x, max.y, max.z);
    }

    AABB toWorld(Matrix& world) const
    {
        Vec3 corners[8];

        getCorners(corners);
     

        AABB worldBounds;

        for (int i = 0; i < 8; i++)
        {
            Vec3 point = world.mulPoint(corners[i]);

            worldBounds.expand(point);
        }

        return worldBounds;
    }

    //calculate the centre of the bounding box
    Vec3 getCenter() const
    {
        return (min + max) * 0.5f;
    }

    Vec3 getSize() const
    {
        return max - min;
    }

    //check whether two AABBs overlap on all three axes
    bool intersects(const AABB& other) const
    {
        return
            min.x < other.max.x &&
            max.x > other.min.x &&

            min.y < other.max.y &&
            max.y > other.min.y &&

            min.z < other.max.z &&
            max.z > other.min.z;

    }
};

class CollisionRenderer
{
public:
    VertexLayoutCache boxMesh;

    unsigned int indices[36] =
    {
        0,2,1,
        1,2,3,

        4,5,6,
        5,7,6,

        0,4,2,
        2,4,6,
        1,3,5,
        3,7,5,

        2,6,3,
        3,6,7,
        0,1,4,
        1,5,4

    };

    //initialise a unit cube for collision debug rendering
    void init(Core* core)
    {
        AABB unitBox;

        unitBox.min = Vec3(-0.5f, -0.5f, -0.5f);
        unitBox.max = Vec3(0.5f, 0.5f, 0.5f);

        Vec3 corners[8];
        unitBox.getCorners(corners);

        std::vector<mesh::STATIC_VERTEX> vertices;

        for (int i = 0; i < 8; i++)
        {
            mesh::STATIC_VERTEX v{};

            v.pos = corners[i];

            vertices.push_back(v);


        }

        std::vector<unsigned int> boxIndices(indices, indices + 36);

        boxMesh.init(core, vertices, boxIndices);
    }

    //create a orld matrix for rendering bounding box
    Matrix getBoxWorldMatrix(const AABB& bounds)
    {
        Vec3 center = bounds.getCenter();
        Vec3 size = bounds.getSize();


        Matrix T = Matrix::Translation(center);
        Matrix S = Matrix::Scaling(size);

        return T * S;

    }

    void Draw(Core* core, Shaders& shader, const AABB& bounds, Matrix& vp)
    {
        

        Matrix boxWorld = getBoxWorldMatrix(bounds);

        //update the shader constant buffers
        shader.updateConstantBuffers("W", &boxWorld);
        shader.updateConstantBuffers("VP", &vp);

        shader.apply(core);

        boxMesh.Draw(core);
    }

};