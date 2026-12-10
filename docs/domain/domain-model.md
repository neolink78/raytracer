# Domain model

First model of the ray tracer, built from the client's explanation of ray tracing (milestone m1,
"Understanding the domain"). It shows the things of the domain and how they relate, not the code.

## How the renderer works

A scene file (JSON, in the partner studio's format) describes the picture's size, the camera and
the scene.

For each pixel of the image, the camera casts one ray from the eye through the pixel
(*backward tracing*). The scene finds the nearest shape the ray hits (a sphere, a plane, a triangle
or a mesh of triangles read from an OBJ file). The
material of that shape gives the pixel its colour, lit by the sun with Lambert's law:
brightness = max(0, N·L). If the ray hits nothing, the pixel takes the background colour (black
for now). The finished image is then saved to a file by an image saver (JPEG for `make run`, PNG also available).

## Diagram

```mermaid
classDiagram
    class Vector {
        x
        y
        z
        add()
        subtract()
        scale()
        dot()
        cross()
        length()
        normalised()
    }
    class Ray {
        origin
        direction
    }
    class Shape {
        <<interface>>
    }
    class Sphere {
        centre
        radius
    }
    class Plane {
        point
        normal
    }
    class Triangle {
        corners a, b, c
        normal
    }
    class Mesh {
        triangles
        box
    }
    class Box {
        smallest corner
        largest corner
    }
    class ObjReader {
        <<function>>
    }
    class Material {
        colour
        reflectivity
    }
    class Hit {
        t
        point
        normal
    }
    class Scene {
        direction to the sun
    }
    class SceneFile {
        picture width and height
    }
    class Camera {
        eye
        screen centre
        screen width
    }
    class Image {
        width
        height
    }
    class ImageSaver {
        <<interface>>
    }
    class PngSaver
    class JpegSaver
    class Colour {
        r
        g
        b
    }

    Camera "1" --> "*" Ray : sends
    Camera ..> Scene : renders
    Scene "1" --> "*" Shape : holds
    Sphere ..|> Shape : is a
    Plane ..|> Shape : is a
    Triangle ..|> Shape : is a
    Mesh ..|> Shape : is a
    Mesh "1" --> "*" Triangle : made of
    Mesh "1" --> "1" Box : tests first
    ObjReader ..> Mesh : builds from an OBJ file
    SceneFile "1" --> "1" Camera : gives
    SceneFile "1" --> "1" Scene : gives
    Shape "1" --> "1" Material : has
    Ray "*" --> "0..1" Hit : nearest
    Hit --> Material : carries
    Material "1" --> "1" Colour : has
    Ray "*" --> "1" Image : passes through one pixel of
    Image "1" --> "*" Colour : holds one per pixel
    Camera ..> Image : renders
    ImageSaver ..> Image : saves to a file
    PngSaver ..|> ImageSaver : is a
    JpegSaver ..|> ImageSaver : is a
    Camera ..> Vector : uses
    Ray ..> Vector : uses
    Sphere ..> Vector : uses
    Plane ..> Vector : uses
    Triangle ..> Vector : uses
```

Only `Vector` shows operations: the other boxes show what each thing knows. The colour of a pixel
is chosen by `trace` (a function, so not a box): the material of the nearest hit, shaded by the
sun, or the background colour.

## The things

| Thing  | Knows                               | Can be asked                                   |
|--------|-------------------------------------|------------------------------------------------|
| Vector | x, y, z                             | add, subtract, scale, dot, cross, length, normalised, reflected (the direction after a bounce) |
| Ray    | an origin, a direction              | the point at distance t: P(t) = O + t·D; a hit counts only for t > 0 |
| Shape  | nothing: it is a role (sphere, plane, triangle) | the nearest hit of a ray in front of its origin, or nothing |
| Sphere | a centre, a radius, a material      | where a ray hits it: t, point, unit normal      |
| Plane  | a point, a unit normal, a material  | where a ray hits it: t, point, unit normal      |
| Triangle | three corners, a material; its unit normal comes from the order of the corners | where a ray hits it: t, point, unit normal; its corners |
| Mesh   | its triangles (a model, such as the studio's monkey), the box around them | the nearest hit among its triangles, testing none if the ray misses the box; how many triangles it holds |
| Box    | its smallest and largest corners, faces parallel to the axes | whether a ray meets it in front of its origin (yes or no, no hit) |
| OBJ reader | the OBJ lines a model needs: corners (`v`) and faces (`f`, negative indices counting back) | the mesh of a file, moved to a position, with one material |
| Hit    | t, the point, the unit normal, the material | (data only)                            |
| Material | a colour, a reflectivity (0 matte, 1 perfect mirror) | the colour seen for a normal and a light: max(0, N·L) × colour |
| Scene  | the shapes, the direction to the sun, how many times a ray may bounce | the nearest hit of a ray among all shapes     |
| SceneFile | the picture's width and height, the camera, the scene, warnings | read from a JSON file in the format of RFC part 01 (through nlohmann/json), refusing unknown, repeated or out-of-range fields; its meshes are read by the OBJ reader |
| Camera | the eye, the screen centre and width | the ray through a given pixel: D = pixel − eye; render a scene to an image |
| Image  | a width, a height, a colour per pixel | the colour of a pixel; set it                 |
| ImageSaver | nothing: it is a role           | save an image to a file; each colour becomes a byte: clamped to [0, 1], × 255, truncated |
| PngSaver | how to write PNG (through LodePNG) | save an image as a PNG file                   |
| JpegSaver | how to write JPEG (through stb_image_write) | save an image as a JPEG file          |
| Colour | r, g, b between 0 and 1             | its r, g, b; scaled by a number                |

## Decisions

The model left three questions open. Each one is recorded in an ADR:

| Question                                    | Decision                                  | ADR |
|---------------------------------------------|-------------------------------------------|-----|
| Is a colour a vector?                       | No: `Colour` is its own class             | [0006](../adr/0006-colour-is-not-a-vector.md) |
| Are points and directions the same class?   | Yes: both are `Vector`                    | [0007](../adr/0007-points-and-directions-are-vectors.md) |
| Who decides the colour of a pixel?          | A `trace` function, not the camera, shape or image | [0008](../adr/0008-who-colours-the-pixel.md) |

Later decisions that shaped the model:

| Question                                    | Decision                                  | ADR |
|---------------------------------------------|-------------------------------------------|-----|
| Which way do the axes point?                | x right, y up, z away from the eye; pixel rows go down | [0010](../adr/0010-coordinate-system.md) |
| How do we write image files?                | PNG with LodePNG, behind `ImageSaver`     | [0011](../adr/0011-png-with-lodepng.md) |
| How do a shape and a material relate?       | A shape has a material (composition)      | [0012](../adr/0012-a-shape-has-a-material.md) |
| Where does the cross product live?          | In `Vector`, next to `dot`                | [0013](../adr/0013-cross-product-on-vector.md) |
| How does a ray hit a triangle?              | A new `Shape`, with Möller-Trumbore; corners clockwise from the eye face it | [0014](../adr/0014-triangle-with-moller-trumbore.md) |
| How do we write JPEG files?                 | stb_image_write, behind `ImageSaver`      | [0015](../adr/0015-jpeg-with-stb-image-write.md) |
| Which file does `make run` write?           | `image.jpg`; `PngSaver` stays             | [0016](../adr/0016-make-run-writes-jpeg.md) |
| How is a model made and read?               | A `Mesh` of triangles, read by our own OBJ reader (`v` and `f` only) | [0020](../adr/0020-mesh-read-from-obj.md) |
| How does a mirror get its colour?           | `Material` has a reflectivity; `trace` adds reflectivity × what the bounce sees | [0019](../adr/0019-mirrors-with-a-reflectivity.md) |
| How do we read JSON?                        | nlohmann/json, only in `scenefile/`       | [0021](../adr/0021-json-with-nlohmann.md) |
| What makes a scene file valid? *(proposed)* | Part 01 of the RFC: unknown and repeated fields refused, versions, ranges, model paths | [0025](../adr/0025-scene-files-follow-rfc-part-01.md) |
| Where does the scene come from? | A scene file, chosen with `make run SCENE=...` | [0022](../adr/0022-main-reads-a-scene-file.md) |
| How is a big model drawn fast enough? | A box around each mesh, tested before its triangles | [0023](../adr/0023-a-box-around-each-mesh.md) |
| How does a colour become a byte? | Clamp, × 255, truncate, as RFC part 02 says | [0024](../adr/0024-bytes-are-truncated.md) |
