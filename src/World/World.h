//
// Created by Miguel on 29/12/2026.
//

#ifndef BASICSVULKAN_WORLD_H
#define BASICSVULKAN_WORLD_H
#include <memory>
#include <vector>

#include "glm/glm.hpp"
using namespace glm;

class Camera;
class Player;

struct Entity
{
    vec3 position;
    vec3 color;
    vec3 scale;
    vec3 rotation;
};
struct LightEntity
{
    Entity entity;
};
class World
{
public:
    World();
    ~World();
    Player& createPlayer();
    Entity& createEntity();
    LightEntity& createLightEntity();
    const std::vector<std::unique_ptr<Entity>>& getEntities() const{return entities;}
    const std::vector<std::unique_ptr<LightEntity>>& getLightEntities() const{return lightEntities;}
    void update();
    private:
    std::vector<std::unique_ptr<Player>> players;
    std::vector<std::unique_ptr<Entity>> entities;
    std::vector<std::unique_ptr<LightEntity>> lightEntities;
};


#endif //BASICSVULKAN_WORLD_H
