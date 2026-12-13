#define _USE_MATH_DEFINES
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#include <Windows.h>
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include "Mesh.h"
#include "Level.h"
#include "Collision.h"
#include "Light.h"
#include "Player.h"
#include "Texture.h"
#include "Camera.h"
#include "Item.h"
#include "Game.h"
#include "UI.h"


class Timer 
{
private:
    LARGE_INTEGER freq;   // Frequency of the performance counter
    LARGE_INTEGER start;  // Starting time

public:
    // Constructor that initializes the frequency
    Timer()
    {
        QueryPerformanceFrequency(&freq);
        reset();
    }

    // Resets the timer
    void reset()
    {
        QueryPerformanceCounter(&start);
    }

    // Returns the elapsed time since the last reset in seconds. Note this should only be called once per frame as it resets the timer.
    float dt()
    {
        LARGE_INTEGER cur;
        QueryPerformanceCounter(&cur);
        float value = static_cast<float>(cur.QuadPart - start.QuadPart) / freq.QuadPart;
        reset();
        return value;
    }
};



int WINAPI WinMain(HINSTANCE, HINSTANCE, PSTR, int) {

    try {
        Window win;
        win.create(1024, 768, "Little Sortland", 0, 0);
 
        Core core;
        core.init(win.hwnd, win.width, win.height);

       
        ShadersManager shadersManager;
        shadersManager.init(&core);

        Shaders& shader = shadersManager.get("StaticModel");
        Shaders& collisionShader = shadersManager.get("Collision");
        Shaders& groundShader = shadersManager.get("Ground");
        Shaders& instancedShader = shadersManager.get("InstancedModel");
        Shaders& animatedShader = shadersManager.get("AnimatedModel");
        Shaders& transparentShader =shadersManager.get("TransparentModel");
        Shaders& skyShader = shadersManager.get("Sky");
        Shaders& uiShader = shadersManager.get("UI");
        Shaders& fontShader = shadersManager.get("Font");

        TextureManager textures;


        Player player;
        player.init(&core, textures, "../Resource/Player/PlayerSpaceTest.gem", "../Resource/Player/Textures/");
        
        ItemPool itemPool;
        itemPool.init(&core, textures);
        srand(static_cast<unsigned int> (std::time(nullptr)));//initialise random seed
        Vec3 spawnPosition(0.0f, 0.5f, 0.0f);
    

        DirectionalLight sunLight;


        level level;
        level.load(&core, textures, "../Resource/level.txt", "../Resource/");
        level.initInstances(&core);

        Game game;
        game.init(level);

        // Spawn the first required item
        game.spawnItem(itemPool, spawnPosition);

        //initialise the ground mesh, set size and position
        plane ground;
        ground.init(&core);

        Matrix groundWorld = Matrix::Translation(-0.5f, -0.2f, 0.0f) * Matrix::Scaling(2.0f, 1.0f, 2.0f);
        std::string groundAlbedo = "../Resource/Ground/Textures/Ground_alb.png";
        std::string groundNormal = "../Resource/Ground/Textures/Ground_nh.png";


        textures.load(&core, groundAlbedo);
        textures.load(&core, groundNormal, DXGI_FORMAT_R8G8B8A8_UNORM);
        textures.setNormalMap(&core, groundAlbedo, groundNormal);

        sphere sky;
        sky.init(&core, 32, 64, 1.0f);

        Matrix skyWorld = Matrix::Translation(0.0f, -0.3f, 0.0f) * Matrix::Scaling(100.0f, 100.0f, 100.0f);
        std::string skyTexture = "../Resource/Sky/Textures/Sky.png";
        textures.load(&core, skyTexture);


        CollisionRenderer collisionRenderer;
        collisionRenderer.init(&core);

        
        Matrix projection = Matrix::Perspective_Proj(1000.0f, 0.1f, 45.0f * float(M_PI) / 180.0f, float(win.width) / win.height);

        Timer timer;
        float time = 0.0f;
        Camera camera;

        UI ui;
        ui.init(&core);
        ui.initFont(&core, textures);
        ui.buildText(&core,"Little Sortland\n"
            "\n"
            "How to Play\n"
            "Sort and deliver items.\n"
            "Decorate your island!\n"
            "\n"
            "WASD - Move\n"
            "E - Pick up / Deliver\n"
            "LMB - Rotate camera\n"
            "ESC - Resume\n"
            "F12 - Quit",-0.48f, 0.55f, 0.05f);

        //press Tab to show collision
        bool showCollision = false;

        bool previousTab = false;

        
        while (true) 
        {
            win.processMessages();

            bool currentTab = win.keys[VK_TAB];

            if (currentTab && !previousTab)
            {
                showCollision = !showCollision;

                
            }

            previousTab = currentTab;

            ui.update(win);
            if (win.keys[VK_F12])break;
            float dt = timer.dt();
            time += dt;// Accumulate elapsed time for vertex animation

            if (!ui.isPaused())
            {
                time += dt;

                camera.updateInput(win);
                camera.update(player.position);

                player.move(win, camera.forward, camera.right,
                    dt, level.objects);

                player.update(dt);

                if (player.interact(win))
                {
                    if (game.submitItem(&core, level,
                        itemPool, player.worldBounds))
                    {
                        game.spawnItem(itemPool, spawnPosition);
                    }
                    else
                    {
                        itemPool.pickup(player.position);
                    }
                }

                itemPool.update(player.position);

                camera.update(player.position);
            }
            else
            {
                camera.stopRotation();
            }




            Matrix view = camera.getView();
            Matrix vp = projection * view;

            core.beginFrame();
            core.beginRenderPass();
           
            shadersManager.bind(&core, "Ground");

            //render ground
            groundShader.updateConstantBuffers("W", &groundWorld);
            groundShader.updateConstantBuffers("VP", &vp);

            sunLight.apply(groundShader);


            groundShader.apply(&core);
            groundShader.updateTexturePS(&core, "tex", textures.find(groundAlbedo));

            ground.Draw(&core);


            shadersManager.bind(&core, "InstancedModel");
         
            level.drawInstanced(&core, instancedShader, textures, vp, time);

            shadersManager.bind(&core, "AnimatedModel");
    

            player.draw(&core, animatedShader, textures, vp);

            // Render sky dome
            shadersManager.bind(&core, "Sky");

            skyShader.updateConstantBuffers("W", &skyWorld);
            skyShader.updateConstantBuffers("VP", &vp);

            skyShader.apply(&core);
            skyShader.updateTexturePS(&core, "tex",  textures.find(skyTexture));
            sky.Draw(&core);

            //select pso when create items in itemPool
            if (itemPool.activeIndex != -1)
            {
               
                if (itemPool.items[itemPool.activeIndex].type
                    == ItemType::TrashCup01)
                {
                    shadersManager.bind(&core, "TransparentModel");

                    itemPool.draw(&core, transparentShader, textures, vp);
                }
                else
                {
                    shadersManager.bind(&core, "StaticModel");

                    itemPool.draw(&core, shader, textures, vp);
                }
            }


            if (showCollision)
            {
                shadersManager.bind(&core, "Collision");

                collisionRenderer.Draw(&core, collisionShader, player.worldBounds, vp);

                for (const LevelObject& object : level.objects)
                {
                    collisionRenderer.Draw(&core, collisionShader, object.worldBounds, vp);
                }
            }

            if (ui.visible)
            {
                shadersManager.bind(&core, "UI");

                ui.draw(&core, uiShader);

                shadersManager.bind(&core, "Font");
                ui.drawText(&core, fontShader, textures);
            }

            core.finishFrame();
        }
        camera.stopRotation();
        core.flushGraphicsQueue();

    } catch (const std::exception& e) {
        MessageBoxA(nullptr, e.what(), "Scene error", MB_OK);
        
        return 1;
    }

    return 0;
}
