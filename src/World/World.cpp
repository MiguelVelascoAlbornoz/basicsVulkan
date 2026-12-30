//
// Created by Miguel on 29/12/2026.
//

#include "World.h"
#include "Camera.h"
#include "Player.h"

World::World()
{
}

World::~World()
{
}

Player& World::createPlayer()
{
     auto camera = std::make_unique<Player>();
    players.push_back(std::move(camera));
    return *players.back().get();
}

Entity& World::createEntity()
{
    auto entity = std::make_unique<Entity>();
    entities.push_back(std::move(entity));
    return *entities.back().get();
}

LightEntity& World::createLightEntity()
{
    auto light = std::make_unique<LightEntity>();
    lightEntities.push_back(std::move(light));
    return *lightEntities.back().get();
}

void World::update()
{
    for (auto& player : players)
    {
        player->move(player->getVelocity());
    }
}
