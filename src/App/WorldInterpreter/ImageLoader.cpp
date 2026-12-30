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
    const auto it = std::ranges::find(loadedImages, data);
    if (it == loadedImages.end()) throw std::invalid_argument("Given image is not registered.");
    stbi_image_free(data);
    loadedImages.erase(it);
    data = nullptr;
}

void ImageLoader::loadImage(std::filesystem::path filePath, int& width, int& height, int& channels,
                            unsigned char*& data, int desiredChannels)
{

    data = stbi_load(filePath.string().c_str(), &width, &height, &channels, desiredChannels);
    if (!data) throw std::runtime_error("No se pudo cargar \"" + filePath.string() + "\": " + stbi_failure_reason());
    loadedImages.push_back(data);
}
