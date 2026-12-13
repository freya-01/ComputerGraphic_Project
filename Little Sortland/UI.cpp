#include "UI.h"
void UI::update(Window& win)
{
    bool currentEsc = win.keys[VK_ESCAPE];

    //toggle the pause menu
    if (currentEsc && !previousEsc)
    {
        visible = !visible;

    }
}

void UI::init(Core* core)
{
    std::vector<mesh::STATIC_VERTEX> vertices(4);

    std::vector<unsigned int> indices =
    {
        0, 1, 2,
        2, 1, 3
    };

   
    vertices[0].pos = Vec3(-0.6f, 0.7f, 0.0f);
    vertices[0].tu = 0.0f;
    vertices[0].tv = 0.0f;

    
    vertices[1].pos = Vec3(-0.6f, -0.7f, 0.0f);
    vertices[1].tu = 0.0f;
    vertices[1].tv = 1.0f;

    
    vertices[2].pos = Vec3(0.6f, 0.7f, 0.0f);
    vertices[2].tu = 1.0f;
    vertices[2].tv = 0.0f;

    vertices[3].pos = Vec3(0.6f, -0.7f, 0.0f);
    vertices[3].tu = 1.0f;
    vertices[3].tv = 1.0f;

    panelMesh.init(core, vertices, indices);
}

void UI::draw(Core* core, Shaders& shader)
{
    if (!visible)
        return;

    shader.apply(core);

    panelMesh.Draw(core);
}

void UI::initFont(Core* core, TextureManager& textures)
{
    textures.load(core, fontTexture);
}
void UI::buildText(Core* core, const std::string& text, float x, float y, float size)
{
    std::vector<mesh::STATIC_VERTEX> vertices;
    std::vector<unsigned int> indices;

    float currentX = x;
    float charWidth = size * 0.75f;
    float charHeight = size;
    float currentY = y;
    float lineHeight = size * 1.5f;

    //generate character meshes
    for (char character : text)
    {

        // Handle new line
        if (character == '\n')
        {
            currentX = x;
            currentY -= lineHeight;
            continue;
        }

       
        int index = static_cast<unsigned char>(character);

        if (index >= 128)
            continue;
        int column = index % fontColumns;
        int row = index / fontColumns;

        float u0 = float(column) / fontColumns;
        float v0 = float(row) / fontRows;

        float u1 = float(column + 1) / fontColumns;
        float v1 = float(row + 1) / fontRows;

        unsigned int first = static_cast<unsigned int>(vertices.size());

        mesh::STATIC_VERTEX vertex = {};
        vertex.pos = Vec3(currentX, currentY, 0.0f);
        vertex.tu = u0;
        vertex.tv = v0;
        vertices.push_back(vertex);

        vertex.pos = Vec3(currentX, currentY - charHeight, 0.0f);
        vertex.tu = u0;
        vertex.tv = v1;
        vertices.push_back(vertex);

        vertex.pos = Vec3(currentX + charWidth, currentY, 0.0f);
        vertex.tu = u1;
        vertex.tv = v0;
        vertices.push_back(vertex);

        
        vertex.pos = Vec3(currentX + charWidth, currentY - charHeight, 0.0f);
        vertex.tu = u1;
        vertex.tv = v1;
        vertices.push_back(vertex);

        indices.push_back(first);
        indices.push_back(first + 1);
        indices.push_back(first + 2);

        indices.push_back(first + 2);
        indices.push_back(first + 1);
        indices.push_back(first + 3);

        currentX += charWidth;
    }

    if (!vertices.empty())
    {
        textMesh.init(core, vertices, indices);
    }


}

void UI::drawText(Core* core, Shaders& shader,
    TextureManager& textures)
{
    if (!visible)
        return;

    shader.apply(core);

    shader.updateTexturePS(core, "tex", textures.find(fontTexture));

    textMesh.Draw(core);
}