# Domain model

First model of the ray tracer, built from the client's explanation of ray tracing (milestone m1,
"Understanding the domain"). It shows the things of the domain and how they relate, not the code.

## How the renderer works

A scene file (JSON, in the partner studio's format) describes the picture's size, the camera and
the scene; its models are OBJ files, each read into a mesh of triangles.

For each pixel of the image, the camera casts one ray from the eye through the pixel
(*backward tracing*). The scene finds the nearest shape the ray hits (a sphere, a plane, a triangle
or a mesh). The colour of the pixel is then:

- **the surface's own colour:** its material's colour × (ambient + max(0, N·L)) (Lambert's law).
  The sun's part counts only if a *shadow ray* from the point towards the sun hits nothing;
  otherwise the point is in shadow and keeps the ambient part alone;
- **plus what it reflects**, if its material is polished: reflectivity × the colour seen by the
  *reflected ray*, which is traced the same way, up to the scene's number of reflections.

If a ray hits nothing, it takes the background colour (the sky). The finished image is then saved
to a file by an image saver (JPEG for `make run`, PNG also available), which keeps every colour
within 0 and 1.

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
        reflected()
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
        ambient light
        background colour
        number of reflections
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
    Mesh "1" --> "*" Triangle : holds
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
is chosen by `trace` (a function, so not a box): the nearest hit's own colour, in the sun or in
shadow, plus its reflection, or the background colour. Two more functions are not boxes:
`readObj` turns an OBJ file into a `Mesh`, and `loadSceneFile` turns a scene file into a
`SceneFile`.

## The things

| Thing  | Knows                               | Can be asked                                   |
|--------|-------------------------------------|------------------------------------------------|
| Vector | x, y, z                             | add, subtract, scale, dot, cross, reflected (after a bounce off a surface), length, normalised |
| Ray    | an origin, a direction              | the point at distance t: P(t) = O + t·D; a hit counts only for t > 0 |
| Shape  | nothing: it is a role (sphere, plane, triangle, mesh) | the nearest hit of a ray in front of its origin, or nothing |
| Sphere | a centre, a radius, a material      | where a ray hits it: t, point, unit normal      |
| Plane  | a point, a unit normal, a material  | where a ray hits it: t, point, unit normal      |
| Triangle | three corners, a material; its unit normal comes from the order of the corners | where a ray hits it: t, point, unit normal |
| Mesh   | its triangles (a model read from an OBJ file, moved to its position) | the nearest hit among its triangles; how many triangles it holds |
| Hit    | t, the point, the unit normal, the material | (data only)                            |
| Material | a colour, a reflectivity from 0 (not polished) to 1 (a perfect mirror) | the colour seen for a normal and a light: max(0, N·L) × colour |
| Scene  | the shapes, the direction to the sun, the ambient light, the background colour, the number of reflections | the nearest hit of a ray among all shapes |
| SceneFile | the picture's width and height, the camera, the scene | (data only: what a scene file describes) |
| Camera | the eye, the screen centre and width | the ray through a given pixel: D = pixel − eye; render a scene to an image |
| Image  | a width, a height, a colour per pixel | the colour of a pixel; set it                 |
| ImageSaver | nothing: it is a role           | save an image to a file                        |
| PngSaver | how to write PNG (through LodePNG) | save an image as a PNG file                   |
| JpegSaver | how to write JPEG (through stb_image_write) | save an image as a JPEG file          |
| Colour | r, g, b, from 0 to 1 in a file; a sum of reflections can go above 1 until it is saved | its r, g, b; scaled by a number; added to another colour |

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
| How does a polished surface look?           | One `Material` with a reflectivity; own colour + reflectivity × reflection (proposed) | [0017](../adr/0017-mirrors-with-a-reflectivity.md) |
| How are shadows, the dark side and the sky coloured? | A shadow ray towards the sun; ambient + N·L; a background colour (proposed) | [0018](../adr/0018-shadows-ambient-and-sky.md) |
| How does a model fit in the scene?          | A `Mesh` is a `Shape` holding triangles, read by our own OBJ reader (proposed) | [0019](../adr/0019-mesh-and-obj-reader.md) |
| How do we read JSON?                        | nlohmann/json, only in `src/scenefile/` (proposed) | [0020](../adr/0020-json-with-nlohmann.md) |
| Where does the scene come from?             | A scene file given to the program; `make run SCENE=...` (proposed) | [0021](../adr/0021-main-reads-a-scene-file.md) |
