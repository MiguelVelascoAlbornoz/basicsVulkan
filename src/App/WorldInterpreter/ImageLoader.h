//
// Created by Miguel on 30/12/2026.
//

#ifndef BASICSVULKAN_IMAGELOADER_H
#define BASICSVULKAN_IMAGELOADER_H

#include <filesystem>
#include <vector>

class ImageLoader
{
public:
    ImageLoader() {}
    ~ImageLoader();
    /**
     * El numero de bytes de la imagen es width*height*desiredChannels
     * @param filePath in
     * @param width out
     * @param height out
     * @param channels out
     * @param data out
     * @param desiredChannels si la imagen cargada tenia 1 canal y se piden 4 todos se rellenan con el valor de ese canal, excepto el alfa que se rellena siempre con 1
     */
     void loadImage(std::filesystem::path filePath, int& width, int& height, int& channels, unsigned char*& data, int desiredChannels);
     void freeImage(unsigned char*& data);
private:
    std::vector<unsigned char*> loadedImages;
};


#endif //BASICSVULKAN_IMAGELOADER_H
