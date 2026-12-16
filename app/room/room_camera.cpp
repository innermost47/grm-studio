// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/room_camera.hpp"

#include <cmath>

#include "constants/angles.hpp"
#include "constants/ui/room_view.hpp"

namespace grms::ui
{
RoomCamera::RoomCamera(const Pose& listener, juce::Rectangle<float> bounds)
    : eyes_(listener.position), cos_yaw_(std::cos(listener.yaw * angles::RADIANS_PER_DEGREE)),
      sin_yaw_(std::sin(listener.yaw * angles::RADIANS_PER_DEGREE)),
      focal_(bounds.getWidth() / 2.0 / std::tan(room_view::FIELD_OF_VIEW / 2.0 * angles::RADIANS_PER_DEGREE)),
      centre_(bounds.getCentreX(), bounds.getY() + static_cast<float>(room_view::HORIZON) * bounds.getHeight())
{
}

Vector3 RoomCamera::local(const Vector3& point) const
{
    const double dx = point.x - eyes_.x, dy = point.y - eyes_.y;
    return {cos_yaw_ * dx + sin_yaw_ * dy, -sin_yaw_ * dx + cos_yaw_ * dy, point.z - eyes_.z};
}

juce::Point<float> RoomCamera::screen(const Vector3& l) const
{
    return {centre_.x - static_cast<float>(focal_ * l.y / l.x), centre_.y - static_cast<float>(focal_ * l.z / l.x)};
}

std::optional<juce::Point<float>> RoomCamera::project(const Vector3& point) const
{
    const Vector3 l = local(point);
    if (l.x < room_view::NEAR)
        return std::nullopt;
    return screen(l);
}

std::optional<juce::Line<float>> RoomCamera::project(const Vector3& from, const Vector3& to) const
{
    Vector3 a = local(from), b = local(to);
    if (a.x < room_view::NEAR && b.x < room_view::NEAR)
        return std::nullopt;
    // the part behind the near plane cut away
    const auto cut = [](const Vector3& behind, const Vector3& ahead) {
        const double t = (room_view::NEAR - behind.x) / (ahead.x - behind.x);
        return Vector3{room_view::NEAR, behind.y + t * (ahead.y - behind.y), behind.z + t * (ahead.z - behind.z)};
    };
    if (a.x < room_view::NEAR)
        a = cut(a, b);
    else if (b.x < room_view::NEAR)
        b = cut(b, a);
    return juce::Line<float>(screen(a), screen(b));
}

juce::Path RoomCamera::polygon(const std::vector<Vector3>& corners) const
{
    // each edge cut by the near plane, in order: their ends, joined, are the polygon cut (one plane cuts a convex
    // polygon into a convex one)
    juce::Path path;
    bool started = false; // (a path holding only its start is empty to JUCE)
    for (std::size_t c = 0; c < corners.size(); ++c)
        if (const auto edge = project(corners[c], corners[(c + 1) % corners.size()]))
            for (const juce::Point<float> end : {edge->getStart(), edge->getEnd()})
            {
                if (!started)
                    path.startNewSubPath(end);
                else if (path.getCurrentPosition() != end)
                    path.lineTo(end);
                started = true;
            }
    path.closeSubPath();
    return path;
}

std::optional<Vector3> RoomCamera::on_plane(juce::Point<float> point, double height) const
{
    // the ray through the screen point, in the eyes' axes: (1, left, up)
    const double left = (centre_.x - point.x) / focal_, up = (centre_.y - point.y) / focal_;
    const double rise = height - eyes_.z;
    if (up == 0.0 || rise / up < room_view::NEAR)
        return std::nullopt; // the plane is not ahead along this ray
    const double ahead = rise / up;
    const double lx = ahead, ly = left * ahead;
    return Vector3{eyes_.x + cos_yaw_ * lx - sin_yaw_ * ly, eyes_.y + sin_yaw_ * lx + cos_yaw_ * ly, height};
}

float RoomCamera::scale_at(const Vector3& point) const
{
    const Vector3 l = local(point);
    return l.x < room_view::NEAR ? 0.0f : static_cast<float>(focal_ / l.x);
}
} // namespace grms::ui
