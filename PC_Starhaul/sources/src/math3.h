// STARHAUL (native): vectors, quaternions and matrices with the formulas of three.js, in double precision like
// JavaScript, so that the flight follows the browser version step by step.
#pragma once
#include <algorithm>
#include <cmath>
#include "core.h"

constexpr double EPS = 2.220446049250313e-16;

struct Vec3 {
  double x = 0, y = 0, z = 0;
  Vec3() = default;
  Vec3(double a, double b, double c) : x(a), y(b), z(c) {}
  Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(double k) const { return {x * k, y * k, z * k}; }
  Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
  double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
  double lengthSq() const { return x * x + y * y + z * z; }
  double length() const { return std::sqrt(x * x + y * y + z * z); }
  double distanceTo(const Vec3& o) const { double a = x - o.x, b = y - o.y, c = z - o.z; return std::sqrt(a * a + b * b + c * c); }
  Vec3 normalized() const { double l = length(); return *this * (1 / (l ? l : 1)); }
  Vec3 withLength(double l) const { return normalized() * l; }
  Vec3 cross(const Vec3& b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
  Vec3 addScaled(const Vec3& v, double k) const { return {x + v.x * k, y + v.y * k, z + v.z * k}; }
  double angleTo(const Vec3& v) const {
    double d = std::sqrt(lengthSq() * v.lengthSq());
    if (d == 0) return U::PI / 2;
    return std::acos(U::clamp(dot(v) / d, -1, 1));
  }
};

struct Mat3 { double m[3][3]; };  // m[row][column]
struct Euler { double x = 0, y = 0, z = 0; };  // order XYZ

struct Quat {
  double x = 0, y = 0, z = 0, w = 1;
  double dot(const Quat& q) const { return x * q.x + y * q.y + z * q.z + w * q.w; }
  Quat normalized() const {
    double l = std::sqrt(x * x + y * y + z * z + w * w);
    if (l == 0) return Quat();
    l = 1 / l;
    return {x * l, y * l, z * l, w * l};
  }
  Quat inverse() const { return {-x, -y, -z, w}; }
  Quat operator*(const Quat& b) const {
    return {x * b.w + w * b.x + y * b.z - z * b.y, y * b.w + w * b.y + z * b.x - x * b.z, z * b.w + w * b.z + x * b.y - y * b.x, w * b.w - x * b.x - y * b.y - z * b.z};
  }
  Vec3 rotate(const Vec3& v) const {
    double tx = 2 * (y * v.z - z * v.y), ty = 2 * (z * v.x - x * v.z), tz = 2 * (x * v.y - y * v.x);
    return {v.x + w * tx + y * tz - z * ty, v.y + w * ty + z * tx - x * tz, v.z + w * tz + x * ty - y * tx};
  }
  double angleTo(const Quat& q) const { return 2 * std::acos(std::fabs(U::clamp(dot(q), -1, 1))); }
  Quat slerp(const Quat& b, double t) const {
    if (t == 0) return *this;
    if (t == 1) return b;
    double c = w * b.w + x * b.x + y * b.y + z * b.z;
    Quat q = b;
    if (c < 0) { q = {-b.x, -b.y, -b.z, -b.w}; c = -c; }
    if (c >= 1.0) return *this;
    double s2 = 1.0 - c * c;
    if (s2 <= EPS) { double s = 1 - t; return Quat{s * x + t * q.x, s * y + t * q.y, s * z + t * q.z, s * w + t * q.w}.normalized(); }
    double sh = std::sqrt(s2), h = std::atan2(sh, c), ra = std::sin((1 - t) * h) / sh, rb = std::sin(t * h) / sh;
    return {x * ra + q.x * rb, y * ra + q.y * rb, z * ra + q.z * rb, w * ra + q.w * rb};
  }
  Quat rotateTowards(const Quat& q, double step) const {
    double a = angleTo(q);
    if (a == 0) return *this;
    return slerp(q, std::min(1.0, step / a));
  }
  static Quat axis(const Vec3& a, double ang) { double h = ang / 2, s = std::sin(h); return {a.x * s, a.y * s, a.z * s, std::cos(h)}; }
  Quat rotatedX(double a) const { return *this * axis({1, 0, 0}, a); }
  Quat rotatedY(double a) const { return *this * axis({0, 1, 0}, a); }
  Quat rotatedZ(double a) const { return *this * axis({0, 0, 1}, a); }
  static Quat euler(double ex, double ey, double ez) {
    double c1 = std::cos(ex / 2), c2 = std::cos(ey / 2), c3 = std::cos(ez / 2), s1 = std::sin(ex / 2), s2 = std::sin(ey / 2), s3 = std::sin(ez / 2);
    return {s1 * c2 * c3 + c1 * s2 * s3, c1 * s2 * c3 - s1 * c2 * s3, c1 * c2 * s3 + s1 * s2 * c3, c1 * c2 * c3 - s1 * s2 * s3};
  }
  static Quat euler(const Euler& e) { return euler(e.x, e.y, e.z); }
  Mat3 matrix() const {
    double x2 = x + x, y2 = y + y, z2 = z + z, xx = x * x2, xy = x * y2, xz = x * z2, yy = y * y2, yz = y * z2, zz = z * z2, wx = w * x2, wy = w * y2, wz = w * z2;
    return {{{1 - (yy + zz), xy - wz, xz + wy}, {xy + wz, 1 - (xx + zz), yz - wx}, {xz - wy, yz + wx, 1 - (xx + yy)}}};
  }
  Euler toEuler() const {
    Mat3 a = matrix();
    Euler e;
    e.y = std::asin(U::clamp(a.m[0][2], -1, 1));
    if (std::fabs(a.m[0][2]) < 0.9999999) { e.x = std::atan2(-a.m[1][2], a.m[2][2]); e.z = std::atan2(-a.m[0][1], a.m[0][0]); }
    else { e.x = std::atan2(a.m[2][1], a.m[1][1]); e.z = 0; }
    return e;
  }
  static Quat fromMatrix(const Mat3& a) {
    double m11 = a.m[0][0], m12 = a.m[0][1], m13 = a.m[0][2], m21 = a.m[1][0], m22 = a.m[1][1], m23 = a.m[1][2], m31 = a.m[2][0], m32 = a.m[2][1], m33 = a.m[2][2], tr = m11 + m22 + m33;
    if (tr > 0) { double s = 0.5 / std::sqrt(tr + 1.0); return {(m32 - m23) * s, (m13 - m31) * s, (m21 - m12) * s, 0.25 / s}; }
    if (m11 > m22 && m11 > m33) { double s = 2.0 * std::sqrt(1.0 + m11 - m22 - m33); return {0.25 * s, (m12 + m21) / s, (m13 + m31) / s, (m32 - m23) / s}; }
    if (m22 > m33) { double s = 2.0 * std::sqrt(1.0 + m22 - m11 - m33); return {(m12 + m21) / s, 0.25 * s, (m23 + m32) / s, (m13 - m31) / s}; }
    double s = 2.0 * std::sqrt(1.0 + m33 - m11 - m22);
    return {(m13 + m31) / s, (m23 + m32) / s, 0.25 * s, (m21 - m12) / s};
  }
  // looking from eye to target (−Z forward), as Matrix4.lookAt + setFromRotationMatrix
  static Quat lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
    Vec3 z = eye - target;
    if (z.lengthSq() == 0) z.z = 1;
    z = z.normalized();
    Vec3 x = up.cross(z);
    if (x.lengthSq() == 0) {
      if (std::fabs(up.z) == 1) z.x += 0.0001; else z.z += 0.0001;
      z = z.normalized();
      x = up.cross(z);
    }
    x = x.normalized();
    Vec3 y = z.cross(x);
    return fromMatrix({{{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}}});
  }
  static Quat unitVectors(const Vec3& f, const Vec3& t) {
    double r = f.dot(t) + 1;
    Quat q;
    if (r < EPS) { r = 0; if (std::fabs(f.x) > std::fabs(f.z)) q = {-f.y, f.x, 0, r}; else q = {0, -f.z, f.y, r}; }
    else q = {f.y * t.z - f.z * t.y, f.z * t.x - f.x * t.z, f.x * t.y - f.y * t.x, r};
    return q.normalized();
  }
};

// a place and a direction in space (an Object3D without children)
struct Pose {
  Vec3 pos;
  Quat q;
  Vec3 toWorld(const Vec3& v) const { return q.rotate(v) + pos; }
  Vec3 toLocal(const Vec3& v) const { return q.inverse().rotate(v - pos); }
  Vec3 fwd() const { return q.rotate({0, 0, -1}); }
};

// linear colour (three.js works in linear light, colours are given in sRGB)
struct Col {
  double r = 1, g = 1, b = 1;
  static double lin(double c) { return c < 0.04045 ? c * 0.0773993808 : std::pow(c * 0.9478672986 + 0.0521327014, 2.4); }
  static Col hex(uint32_t h) { return {lin((h >> 16 & 255) / 255.0), lin((h >> 8 & 255) / 255.0), lin((h & 255) / 255.0)}; }
  // setHSL (0..1 each)
  static Col hsl(double h, double s, double l) {
    auto part = [](double p, double q, double t) { if (t < 0) t += 1; if (t > 1) t -= 1; return t < 1.0 / 6 ? p + (q - p) * 6 * t : t < 0.5 ? q : t < 2.0 / 3 ? p + (q - p) * 6 * (2.0 / 3 - t) : p; };
    double p = l <= 0.5 ? l * (1 + s) : l + s - l * s, q = 2 * l - p;
    return {lin(part(q, p, h + 1.0 / 3)), lin(part(q, p, h)), lin(part(q, p, h - 1.0 / 3))};
  }
  Col operator*(double k) const { return {r * k, g * k, b * k}; }
  Col lerp(const Col& c, double t) const { return {r + (c.r - r) * t, g + (c.g - g) * t, b + (c.b - b) * t}; }
};
