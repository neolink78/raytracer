#include "geometry/triangle.h"

Triangle::Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material)
    : _a(a),
      _edgeAB(b - a),
      _edgeAC(c - a),
      _normal((b - a).cross(c - a).normalised()),
      _material(material) {}

// Möller-Trumbore: solves O + t·D = A + u·AB + v·AC for t, u and v with Cramer's rule.
// https://www.scratchapixel.com/lessons/3d-basic-rendering/ray-tracing-rendering-a-triangle/moller-trumbore-ray-triangle-intersection.html
std::optional<Hit> Triangle::hit(const Ray& ray) const {
    Vector p = ray.direction().cross(_edgeAC);
    double determinant = _edgeAB.dot(p);
    if (determinant == 0.0) {
        return std::nullopt;  // the ray is parallel to the triangle
    }

    Vector fromA = ray.origin() - _a;
    double u = fromA.dot(p) / determinant;
    if (u < 0.0 || u > 1.0) {
        return std::nullopt;
    }

    Vector q = fromA.cross(_edgeAB);
    double v = ray.direction().dot(q) / determinant;
    if (v < 0.0 || u + v > 1.0) {
        return std::nullopt;  // edges count as inside (ADR 0014)
    }

    double t = _edgeAC.dot(q) / determinant;
    if (t <= 0.0) {
        return std::nullopt;
    }
    return Hit{t, ray.at(t), _normal, _material};
}

std::array<Vector, 3> Triangle::corners() const { return {_a, _a + _edgeAB, _a + _edgeAC}; }
