//
// Created by Miguel on 29/12/2026.
//

#include "World.h"
#include "Camera.h"
World::World()
{
}

World::~World()
{
}

Camera& World::createCamera()
{
     auto camera = std::make_unique<Camera>();
    cameras.push_back(std::move(camera));
    return *cameras.back().get();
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
