#pragma once
#include "Window.h"
#include "Shader.h"
#include "Mesh.h"
#include "Texture.h"

class UI
{
public:
    bool visible = false;
    bool previousEsc = false;
    VertexLayoutCache panelMesh;
    void update(Window& win);
    std::string fontTexture = "../Resource/UI/Textures/Font.png";

    int fontColumns = 16;
    int fontRows = 8;

    VertexLayoutCache textMesh;

    bool isPaused()
    {
        return visible;
    }

    void init(Core* core);

    void draw(Core* core, Shaders& shader);

    void initFont(Core* core, TextureManager& textures);
    void buildText(Core* core, const std::string& text, float x, float y, float size);
    void drawText(Core* core, Shaders& shader, TextureManager& textures);
};