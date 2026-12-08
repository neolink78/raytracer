#include <iostream>
#include <memory>
#include <string>

#include "colour/colour.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "image/image.h"
#include "material/material.h"
#include "math/vector.h"
#include "output/jpeg_saver.h"
#include "render/camera.h"
#include "scene/scene.h"

int main() {
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);

    Scene scene(Vector(-1, 1, -1));
    scene.setAmbient(0.1);
    scene.setBackground(Colour(0.45, 0.62, 0.85));
    scene.setReflections(4);
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));
    // A polished floor, like the partner's set: the sphere and the triangle show in it, faintly.
    scene.add(std::make_unique<Plane>(Vector(0, -5, 0), Vector(0, 1, 0),
                                      Material(Colour(0.8, 0.8, 0.8), 0.3)));
    // Right of the sphere and in front of it; clockwise as seen from the eye, so it faces the eye
    // (ADR 0014).
    scene.add(std::make_unique<Triangle>(Vector(3, -2, 4), Vector(3.75, 1, 4), Vector(4.5, -2, 4),
                                         Material(Colour(0.2, 0.4, 1))));

    Image image = camera.render(scene, 400, 300);

    std::string path = "image.jpg";
    JpegSaver saver;
    saver.save(image, path);

    std::cout << "Saved " << path << '\n';
    return 0;
}
