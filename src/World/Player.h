//
// Created by Miguel on 30/12/2026.
//

#ifndef BASICSVULKAN_PLAYER_H
#define BASICSVULKAN_PLAYER_H
#include <memory>

#include "Camera.h"
#include "glm/vec3.hpp"
using namespace glm;


class Player
{
public:
    Player();
    ~Player(){}
    void setVelocity(const vec3 v){velocity=v;}
    void acelerate(const vec3 a){ velocity+=a; }
    void move(const vec3 v) { camera->setPosition(v+pos);}
     Camera& getCamera(){return *camera.get();}
    const vec3& getVelocity(){return velocity;}
    vec3 getRight(){return normalize(cross(camera->getViewDirection(), camera->getUp()));}
private:

    vec3 velocity = vec3(0.0f);
    std::unique_ptr<Camera> camera = std::make_unique<Camera>();
    const vec3& pos = camera->getPosition(); //Propietario es la camara

};


#endif //BASICSVULKAN_PLAYER_H
