//
// Created by Miguel on 30/12/2026.
//

#include "ImageLoader.h"

#include "stbImage/stb_image.h"

ImageLoader::~ImageLoader()
{
    for (auto image : loadedImages)
    {
        stbi_image_free(image);
    }
}

void ImageLoader::freeImage(unsigned char*& data)
{
    for (auto image : loadedImages)
    {
        if (data == image) stbi_image_free(image);
    }
    throw std::invalid_argument("Given image is not registered.");
}

void ImageLoader::loadImage(std::filesystem::path filePath, int& width, int& height, int& channels,
                            unsigned char*& data, int desiredChannels)
{

    stbi_uc* pixels = stbi_load(reinterpret_cast<char const*>(filePath.c_str()), &width, &height, &channels, desiredChannels);

    if (!pixels)
    {
        throw std::runtime_error("No se pudo cargar la imagen \""+filePath.string()+"\" por el motivo: "+stbi_failure_reason());
    }
    data = pixels;
}
