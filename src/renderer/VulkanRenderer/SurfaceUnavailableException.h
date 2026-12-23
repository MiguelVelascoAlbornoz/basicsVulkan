//
// Created by Miguel on 23/12/2026.
//

#ifndef BASICSVULKAN_SURFACEUNAVAILABLEEXCEPTION_H
#define BASICSVULKAN_SURFACEUNAVAILABLEEXCEPTION_H
#include "VulkanException.h"


class SurfaceUnavailableException : std::runtime_error
{
    public:
        SurfaceUnavailableException() : std::runtime_error("SurfaceUnavailableException") {};
};


#endif //BASICSVULKAN_SURFACEUNAVAILABLEEXCEPTION_H
