#pragma once
#include "Item.h"
#include "Level.h"

enum class BuildingType
{
    FlowerNursery,
    CoffeeShop,
    SeafoodShop,
    TrashStation
};

struct Building
{
    BuildingType type;
    std::string name;
    AABB worldBounds;

    int progress = 0;
    int target = 4;

    float interacRange = 0.3f;

    std::string decorations[4];

    bool isCompleted()
    {
        return progress >= target;
    }
    //check if the building accepts the item
    bool accepts(ItemType itemType)
    {
        switch (type)
        {
                case BuildingType::FlowerNursery: return itemType == ItemType::Plants;
                case BuildingType::CoffeeShop: return itemType == ItemType::Apple || itemType == ItemType::Cake;
                case BuildingType::SeafoodShop: return itemType == ItemType::Fish || itemType == ItemType::Shell || itemType == ItemType::Octopus;
                case BuildingType::TrashStation: return itemType == ItemType::TrashCup01 || itemType == ItemType::TrashCup02;
        }

        return false;


    }
    void setBounds(const AABB& bounds)
    {
        worldBounds = bounds;

        // Expand bounds for interaction
        worldBounds.min.x -= 0.3f;
        worldBounds.min.z -= 0.3f;

        worldBounds.max.x += 0.3f;
        worldBounds.max.z += 0.3f;
    }

    bool canInteract(const AABB& playerBounds)
    {
        return worldBounds.intersects(playerBounds);
    }

};

class Game
{
public:
    static constexpr int buildingCount = 4;

    Building buildings[buildingCount];

    void init(level& level)
    {
        buildings[0].type = BuildingType::FlowerNursery;
        buildings[0].name = "FlowerNursery";

        buildings[1].type = BuildingType::CoffeeShop;
        buildings[1].name = "CoffeeShop";

        buildings[2].type = BuildingType::SeafoodShop;
        buildings[2].name = "SeaFoodFloor";

        buildings[3].type = BuildingType::TrashStation;
        buildings[3].name = "BinFloor";

        //reward of collecting right items
        // Flower Nursery decorations
        buildings[0].decorations[0] = "Tree01";
        buildings[0].decorations[1] = "Tree02";
        buildings[0].decorations[2] = "Tree03";
        buildings[0].decorations[3] = "Tree04";

        // Coffee Shop decorations
        buildings[1].decorations[0] = "CoffeePack";
        buildings[1].decorations[1] = "CoffeeDeco";
        buildings[1].decorations[2] = "CoffeeFont";
        buildings[1].decorations[3] = "CoffeeCup";

        // Seafood Shop decorations
        buildings[2].decorations[0] = "SeaFoodDeco01";
        buildings[2].decorations[1] = "SeaFoodDeco02";
        buildings[2].decorations[2] = "SeaFoodDeco03";
        buildings[2].decorations[3] = "SeaFoodDeco04";

        // Trash Station decorations
        buildings[3].decorations[0] = "TrashDeco01";
        buildings[3].decorations[1] = "TrashDeco02";
        buildings[3].decorations[2] = "TrashDeco03";
        buildings[3].decorations[3] = "TrashDeco04";

        for (int i = 0; i < buildingCount; i++)
        {
            for (auto& object : level.objects)
            {
                if (object.name == buildings[i].name)
                {
                    buildings[i].setBounds(object.worldBounds);
                    break;
                }
            }
        }

    }

    bool submitItem(Core* core, level& level, ItemPool& itemPool, const AABB& playerBounds)
    {
        if (itemPool.activeIndex == -1)
            return false;

        Item& item = itemPool.items[itemPool.activeIndex];

        //player must be carrying an item
        if (item.state != ItemState::Carried)
            return false;
        for (int i = 0; i < buildingCount; i++)
        {
            Building& building = buildings[i];

            if (!building.canInteract(playerBounds))
            
                continue;
            if (building.isCompleted())
                continue;
            if (building.accepts(item.type))
            {

                building.progress++;
                
                //unlock decoration
                level.setVisible(core, building.decorations[building.progress - 1], true);
              
                itemPool.release();
                
                return true;
            }

        }
        return false;
    }

    //check whether an item is still required
    bool isItemRequired(ItemType itemType)
    {
        for (int i = 0; i < buildingCount; i++)
        {
            if (buildings[i].accepts(itemType) &&
                !buildings[i].isCompleted())
            {
                return true;
            }
        }

        return false;
    }

    void spawnItem(ItemPool& itemPool, const Vec3& spawnPosition)
    {
        int availableItems[ItemPool::itemCount];
        int availableCount = 0;

        for (int i = 0; i < ItemPool::itemCount; i++)
        {
            if (isItemRequired(itemPool.items[i].type))
            {
                availableItems[availableCount] = i;
                availableCount++;
            }
        }

        itemPool.spawnRandom(spawnPosition,
            availableItems, availableCount);
    }
};


