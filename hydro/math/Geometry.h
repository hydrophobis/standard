#pragma once

#include <cmath>

namespace math
{

struct Vec2
{
    float X = 0.0f;
    float Y = 0.0f;
};

inline Vec2 Sub(Vec2 a, Vec2 b)
{
    return Vec2{ a.X - b.X, a.Y - b.Y };
}

inline float Dot(Vec2 a, Vec2 b)
{
    return a.X * b.X + a.Y * b.Y;
}

inline float Length(Vec2 v)
{
    return std::sqrt(v.X * v.X + v.Y * v.Y);
}

inline float Distance(Vec2 a, Vec2 b)
{
    return Length(Sub(a, b));
}

inline Vec2 Normalize(Vec2 v)
{
    float len = Length(v);
    if (len == 0.0f)
    {
        return Vec2{};
    }
    return Vec2{ v.X / len, v.Y / len };
}

inline bool PointInCircle(Vec2 point, Vec2 center, float radius)
{
    float dx = point.X - center.X;
    float dy = point.Y - center.Y;
    return dx * dx + dy * dy <= radius * radius;
}

inline bool RectContains(Vec2 position, Vec2 size, Vec2 point)
{
    return point.X >= position.X && point.X <= position.X + size.X
        && point.Y >= position.Y && point.Y <= position.Y + size.Y;
}

inline float DistancePointSegment(Vec2 point, Vec2 a, Vec2 b)
{
    Vec2 ab = Sub(b, a);
    float lengthSquared = Dot(ab, ab);
    if (lengthSquared == 0.0f)
    {
        return Distance(point, a);
    }

    float t = Dot(Sub(point, a), ab) / lengthSquared;
    if (t < 0.0f)
    {
        t = 0.0f;
    }
    else if (t > 1.0f)
    {
        t = 1.0f;
    }

    Vec2 projection{ a.X + ab.X * t, a.Y + ab.Y * t };
    return Distance(point, projection);
}

inline float Cross(Vec2 a, Vec2 b)
{
    return a.X * b.Y - a.Y * b.X;
}

inline float Orient(Vec2 p, Vec2 q, Vec2 r)
{
    return Cross(Sub(q, p), Sub(r, p));
}

inline bool OnSegment(Vec2 p, Vec2 q, Vec2 r)
{
    return q.X <= (p.X > r.X ? p.X : r.X) && q.X >= (p.X < r.X ? p.X : r.X)
        && q.Y <= (p.Y > r.Y ? p.Y : r.Y) && q.Y >= (p.Y < r.Y ? p.Y : r.Y);
}

inline int Sign(float value)
{
    if (value > 0.0f)
    {
        return 1;
    }
    if (value < 0.0f)
    {
        return -1;
    }
    return 0;
}

inline bool SegmentsIntersect(Vec2 a1, Vec2 a2, Vec2 b1, Vec2 b2)
{
    int o1 = Sign(Orient(a1, a2, b1));
    int o2 = Sign(Orient(a1, a2, b2));
    int o3 = Sign(Orient(b1, b2, a1));
    int o4 = Sign(Orient(b1, b2, a2));

    if (o1 != o2 && o3 != o4)
    {
        return true;
    }
    if (o1 == 0 && OnSegment(a1, b1, a2))
    {
        return true;
    }
    if (o2 == 0 && OnSegment(a1, b2, a2))
    {
        return true;
    }
    if (o3 == 0 && OnSegment(b1, a1, b2))
    {
        return true;
    }
    if (o4 == 0 && OnSegment(b1, a2, b2))
    {
        return true;
    }
    return false;
}

} // namespace math
