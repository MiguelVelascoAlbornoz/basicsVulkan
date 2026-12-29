//
// Created by Miguel on 29/12/2026.
//

#include "World.h"
#include "Camera.h"
World::World()
{
}

Camera& World::createCamera()
{
    const auto camera = std::make_unique<Camera>();
    cameras.push_back(std::move(camera));
    return *camera.get();
}

Entity& World::createEntity()
{
    auto entity = std::make_unique<Entity>();
    entities.push_back(std::move(entity));
    return *entity.get();
}

LightEntity& World::createLightEntity()
{
    auto light = std::make_unique<LightEntity>();
    lightEntities.push_back(std::move(light));
    return *light.get();
}
