#pragma once
#include "Math.h"
#include "Shader.h"

struct DirectionalLight
{
    Vec3 direction;
    Vec3 colour;
    float intensity;

    DirectionalLight()
    {
        direction = Vec3(0.5f, -1.0f, 0.5f);

        colour = Vec3(1.0f, 1.0f, 1.0f);

        intensity = 3.0f;

    }
    void apply(Shaders& shader)
    {
        shader.updateConstantBuffers("lightDirection", &direction);
        shader.updateConstantBuffers("lightColour", &colour);
        shader.updateConstantBuffers("lightIntensity", &intensity);

    }
};

