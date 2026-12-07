#pragma once

class Vector {
  public:
    Vector(double x, double y, double z);

    double x() const;
    double y() const;
    double z() const;

    Vector operator+(const Vector& other) const;
    Vector operator-(const Vector& other) const;

    double dot(const Vector& other) const;
    // Gives a vector perpendicular to this one and to other (zero when they are parallel). Our
    // coordinates are left-handed (ADR 0010), so the result follows the left-hand rule (ADR 0013).
    Vector cross(const Vector& other) const;
    // Gives this direction after it bounces off a surface with the given unit normal:
    // D − 2 (D·N) N. The side the normal points to does not matter (ADR 0017).
    Vector reflected(const Vector& normal) const;
    double length() const;
    Vector normalised() const;

  private:
    double _x;
    double _y;
    double _z;
};

Vector operator*(double t, const Vector& v);
