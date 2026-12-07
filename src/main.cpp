#include <chrono>
#include <exception>
#include <iostream>
#include <string>

#include "image/image.h"
#include "output/jpeg_saver.h"
#include "scenefile/scene_file.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: raytracer <scene file>\n";
        return 1;
    }

    try {
        SceneFile file = loadSceneFile(argv[1]);

        auto start = std::chrono::steady_clock::now();
        Image image = file.camera.render(file.scene, file.width, file.height);
        std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;

        std::string path = "image.jpg";
        JpegSaver saver;
        saver.save(image, path);

        std::cout << "Rendered " << file.width << " x " << file.height << " pixels in "
                  << seconds.count() << " s\n";
        std::cout << "Saved " << path << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
