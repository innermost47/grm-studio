// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/place_view.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "app/room/floor_shadow.hpp"
#include "app/room/material_tint.hpp"
#include "app/room/room_steps.hpp"
#include "app/room/touch_marks.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/room_text.hpp"
#include "constants/angles.hpp"
#include "constants/catalogue.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_creator.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "kit/vector_math.hpp"
#include "scene/geometry/room_meshes.hpp"
#include "session/room/room_editor.hpp"

namespace grms::ui
{
PlaceView::PlaceView(StudioAudio& audio)
    : audio_(audio), azimuth_(room_creator::AZIMUTH), elevation_(room_creator::ELEVATION)
{
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}

void PlaceView::refresh()
{
    figures_.clear();
    poses_.clear();
    if (StudioSession* session = audio_.session())
    {
        const StudioProject& project = session->setup().project;
        mesh_ = RoomMeshes::of(project.room);
        size_ = project.room.size;
        if (!dragged_)
            framed_ = size_;
        listener_ = project.listener;
        for (std::size_t i = 0; i < project.instruments.size(); ++i)
        {
            poses_.push_back(project.instruments[i].pose);
            if (const auto model = session->hand_pan(i))
                figures_.emplace_back(model->sound(), poses_.back(), i);
        }
    }
    repaint();
}

void PlaceView::set_picked(std::optional<RoomFace> face)
{
    picked_ = face;
    repaint();
}

RoomCamera PlaceView::camera() const
{
    // the eyes on a sphere round a point above the floor's middle, far enough for the place's diagonal to fill the view
    const auto bounds = getLocalBounds().toFloat();
    const Vector3 target{framed_.x / 2.0, framed_.y / 2.0, framed_.z * room_creator::TARGET_HEIGHT};
    const double half_field = room_creator::FIELD_OF_VIEW / 2.0 * angles::RADIANS_PER_DEGREE;
    const double aspect =
        bounds.getWidth() > 0.0f ? std::min(1.0, static_cast<double>(bounds.getHeight() / bounds.getWidth())) : 1.0;
    const double diagonal = VectorMath::length(framed_);
    const double distance = room_creator::FIT * diagonal / (2.0 * std::tan(half_field) * aspect) / zoom_;
    const double a = azimuth_ * angles::RADIANS_PER_DEGREE, e = elevation_ * angles::RADIANS_PER_DEGREE;
    const Vector3 eyes{target.x + distance * std::cos(e) * std::cos(a), target.y + distance * std::cos(e) * std::sin(a),
                       target.z + distance * std::sin(e)};
    return {{eyes, azimuth_ + 180.0, -elevation_}, bounds, room_creator::FIELD_OF_VIEW, 0.5};
}

std::vector<std::size_t> PlaceView::seen(const RoomCamera& camera) const
{
    std::vector<std::size_t> faces;
    std::vector<double> depth(mesh_.faces.size(), 0.0);
    for (std::size_t f = 0; f < mesh_.faces.size(); ++f)
    {
        const RoomPolygon& face = mesh_.faces[f];
        const Vector3 towards = VectorMath::subtract(camera.eyes(), face.corners.front());
        if (VectorMath::dot(RoomMeshes::normal(face), towards) <= 0.0)
            continue; // its inside turned away: it stands between the eyes and the place
        depth[f] = VectorMath::length(VectorMath::subtract(RoomMeshes::centre(face), camera.eyes()));
        faces.push_back(f);
    }
    std::ranges::sort(faces, [&](std::size_t a, std::size_t b) { return depth[a] > depth[b]; });
    return faces;
}

std::optional<RoomFace> PlaceView::face_at(juce::Point<float> point) const
{
    const RoomCamera view = camera();
    const std::vector<std::size_t> faces = seen(view);
    for (auto f = faces.rbegin(); f != faces.rend(); ++f)
        if (view.polygon(mesh_.faces[*f].corners).contains(point))
            return static_cast<RoomFace>(*f);
    return std::nullopt;
}

std::optional<juce::Point<float>> PlaceView::handle_point(const RoomCamera& camera, RoomFace face) const
{
    const auto f = static_cast<std::size_t>(face);
    if (face == RoomFace::floor || f >= mesh_.faces.size())
        return std::nullopt;
    return camera.project(RoomMeshes::centre(mesh_.faces[f]));
}

std::optional<juce::Point<float>> PlaceView::handle_point(RoomFace face) const { return handle_point(camera(), face); }

std::optional<RoomFace> PlaceView::handle_at(juce::Point<float> point) const
{
    const RoomCamera view = camera();
    std::optional<RoomFace> nearest;
    float best = room_creator::HANDLE_GRAB;
    for (std::size_t f = 0; f < mesh_.faces.size(); ++f)
        if (const auto at = handle_point(view, static_cast<RoomFace>(f)); at && at->getDistanceFrom(point) <= best)
        {
            best = at->getDistanceFrom(point);
            nearest = static_cast<RoomFace>(f);
        }
    return nearest;
}

std::optional<juce::Point<float>> PlaceView::listener_point() const { return camera().project(listener_.position); }

bool PlaceView::on_listener(juce::Point<float> point) const
{
    const auto head = listener_point();
    return head && head->getDistanceFrom(point) <= room_creator::HANDLE_GRAB;
}

void PlaceView::paint_handles(juce::Graphics& g, const RoomCamera& view) const
{
    for (std::size_t f = 0; f < mesh_.faces.size(); ++f)
    {
        const auto face = static_cast<RoomFace>(f);
        const auto at = handle_point(view, face);
        if (!at)
            continue;
        // a stub out of the face: the way it goes when pulled
        const Vector3 centre = RoomMeshes::centre(mesh_.faces[f]);
        const Vector3 out = VectorMath::scale(RoomMeshes::normal(mesh_.faces[f]), -room_creator::HANDLE_STUB);
        const bool lit = face == dragged_ || (!dragged_ && face == hovered_);
        g.setColour(juce::Colour(colours::ACCENT));
        if (const auto stub = view.project(centre, VectorMath::add(centre, out)))
            g.drawLine(*stub, room_creator::HANDLE_LINE);
        const float across = 2.0f * room_creator::HANDLE;
        const auto dot = juce::Rectangle<float>(across, across).withCentre(*at);
        g.setColour(juce::Colour(lit ? colours::ACCENT : colours::WINDOW));
        g.fillEllipse(dot);
        g.setColour(juce::Colour(colours::ACCENT));
        g.drawEllipse(dot, room_creator::HANDLE_LINE);
        if (face != dragged_)
            continue;
        // its measure told while it is dragged
        const juce::String told = RoomText::metres(VectorMath::component(size_, RoomEditor::axis_of(face)));
        const juce::Font font = Typefaces::get().strong(typography::SMALL);
        const float width = juce::GlyphArrangement::getStringWidth(font, told) + 2.0f * spacing::SM;
        const float above = room_creator::HANDLE + spacing::MD + font.getHeight() / 2.0f;
        const auto pill =
            juce::Rectangle<float>(width, font.getHeight() + spacing::XS).withCentre(at->translated(0.0f, -above));
        g.setColour(juce::Colour(colours::WINDOW).withAlpha(room_creator::FACE_FILL));
        g.fillRoundedRectangle(pill, borders::CORNER);
        g.setColour(juce::Colour(colours::ACCENT));
        g.setFont(font);
        g.drawText(told, pill, juce::Justification::centred, false);
    }
}

void PlaceView::paint(juce::Graphics& g)
{
    if (mesh_.faces.empty())
        return;
    const RoomCamera view = camera();
    const std::vector<std::size_t> faces = seen(view);

    // the outlines of the faces between the eyes and the inside, under everything
    g.setColour(juce::Colour(colours::TEXT_DIM).withAlpha(room_creator::FACE_HIDDEN));
    for (std::size_t f = 0; f < mesh_.faces.size(); ++f)
        if (std::ranges::find(faces, f) == faces.end())
            g.strokePath(view.polygon(mesh_.faces[f].corners), juce::PathStrokeType(borders::HAIRLINE));

    for (const std::size_t f : faces)
    {
        const juce::Path drawn = view.polygon(mesh_.faces[f].corners);
        g.setColour(juce::Colour(MaterialTint::of(mesh_.faces[f].material)).withAlpha(room_creator::FACE_FILL));
        g.fillPath(drawn);
        g.setColour(juce::Colour(colours::PANEL));
        g.strokePath(drawn, juce::PathStrokeType(borders::HAIRLINE));
        if (static_cast<RoomFace>(f) == RoomFace::floor) // the metre grid, to read the place's size
        {
            g.setColour(juce::Colour(colours::PANEL).withAlpha(room_creator::GRID));
            for (double x = room_creator::GRID_STEP; x < size_.x; x += room_creator::GRID_STEP)
                if (const auto line = view.project({x, 0.0, 0.0}, {x, size_.y, 0.0}))
                    g.drawLine(*line, borders::HAIRLINE);
            for (double y = room_creator::GRID_STEP; y < size_.y; y += room_creator::GRID_STEP)
                if (const auto line = view.project({0.0, y, 0.0}, {size_.x, y, 0.0}))
                    g.drawLine(*line, borders::HAIRLINE);
        }
    }
    if (picked_)
    {
        g.setColour(juce::Colour(colours::ACCENT));
        g.strokePath(view.polygon(mesh_.faces[static_cast<std::size_t>(*picked_)].corners),
                     juce::PathStrokeType(room_creator::PICKED));
    }

    // the instruments, the farthest first, over their shadows
    std::vector<std::size_t> order(figures_.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::sort(order, [&](std::size_t a, std::size_t b) {
        return view.scale_at(poses_[figures_[a].instrument()].position) <
               view.scale_at(poses_[figures_[b].instrument()].position);
    });
    for (const std::size_t i : order)
        FloorShadow::paint(g, view, poses_[figures_[i].instrument()].position, catalogue::HAND_PAN.installation.radius);
    for (const std::size_t i : order)
        figures_[i].paint(g, view, 0.0f, TouchMarks{});

    // the listener's head, and where it faces
    if (const auto head = view.project(listener_.position))
    {
        const double yaw = listener_.yaw * angles::RADIANS_PER_DEGREE;
        const Vector3 nose{listener_.position.x + 0.3 * std::cos(yaw), listener_.position.y + 0.3 * std::sin(yaw),
                           listener_.position.z};
        g.setColour(juce::Colour(colours::SIGNAL));
        if (const auto ahead = view.project(nose))
            g.drawLine({*head, *ahead}, borders::RING);
        const auto dot = juce::Rectangle<float>(2.0f * room_creator::HEAD, 2.0f * room_creator::HEAD).withCentre(*head);
        g.fillEllipse(dot);
        if (listener_hovered_ || moving_listener_) // grabbed, or under the mouse
            g.drawEllipse(dot.expanded(room_creator::HANDLE_LINE * 2.0f), room_creator::HANDLE_LINE);
    }
    paint_handles(g, view);
}

void PlaceView::mouseMove(const juce::MouseEvent& e)
{
    const bool listener = on_listener(e.position);
    const auto under = listener ? std::nullopt : handle_at(e.position);
    setMouseCursor(listener ? juce::MouseCursor::PointingHandCursor
                   : under  ? juce::MouseCursor::UpDownLeftRightResizeCursor
                            : juce::MouseCursor::DraggingHandCursor);
    if (under != hovered_ || listener != listener_hovered_)
    {
        hovered_ = under;
        listener_hovered_ = listener;
        repaint();
    }
}

void PlaceView::mouseExit(const juce::MouseEvent&)
{
    hovered_.reset();
    listener_hovered_ = false;
    repaint();
}

void PlaceView::mouseDown(const juce::MouseEvent& e)
{
    azimuth_at_press_ = azimuth_;
    elevation_at_press_ = elevation_;
    StudioSession* session = audio_.session();
    if (session != nullptr && on_listener(e.position))
    {
        moving_listener_ = true;
        repaint();
        return;
    }
    const auto grabbed = handle_at(e.position);
    if (session == nullptr || !grabbed)
        return;
    // the way out of the face on the screen, for a metre: what the mouse's travel is read along
    const RoomCamera view = camera();
    const RoomPolygon& face = mesh_.faces[static_cast<std::size_t>(*grabbed)];
    const Vector3 centre = RoomMeshes::centre(face);
    const auto from = view.project(centre);
    const auto to = view.project(VectorMath::subtract(centre, RoomMeshes::normal(face)));
    if (!from || !to || from->getDistanceFrom(*to) <= 0.0f)
        return;
    dragged_ = grabbed;
    per_metre_ = *to - *from;
    length_at_press_ = VectorMath::component(size_, RoomEditor::axis_of(*grabbed));
    session->begin_gesture();
    if (on_face)
        on_face(*grabbed);
    repaint();
}

void PlaceView::mouseDrag(const juce::MouseEvent& e)
{
    if (moving_listener_)
    {
        StudioSession* session = audio_.session();
        const auto on_floor = camera().on_plane(e.position, listener_.position.z);
        if (session == nullptr || !on_floor)
            return;
        Pose moved = listener_;
        moved.position = {on_floor->x, on_floor->y, listener_.position.z};
        listener_ = RoomEditor::inside(moved, size_);
        session->move_listener(listener_);
        repaint();
        return;
    }
    if (dragged_)
    {
        StudioSession* session = audio_.session();
        if (session == nullptr)
            return;
        const juce::Point<float> travel = e.position - e.mouseDownPosition;
        const double out = static_cast<double>(travel.getDotProduct(per_metre_) / per_metre_.getDotProduct(per_metre_));
        const double now = VectorMath::component(size_, RoomEditor::axis_of(*dragged_));
        const double wanted = RoomSteps::stepped(length_at_press_ + out, 0);
        if (std::fabs(wanted - now) < 1e-9)
            return;
        session->move_room_face(*dragged_, wanted - now);
        refresh();
        if (on_room)
            on_room();
        return;
    }
    azimuth_ = azimuth_at_press_ - room_creator::DRAG * static_cast<double>(e.getDistanceFromDragStartX());
    const double lifted = room_creator::DRAG * static_cast<double>(e.getDistanceFromDragStartY());
    elevation_ = std::clamp(elevation_at_press_ + lifted, room_creator::ELEVATION_MIN, room_creator::ELEVATION_MAX);
    repaint();
}

void PlaceView::mouseUp(const juce::MouseEvent& e)
{
    if (moving_listener_)
    {
        moving_listener_ = false;
        if (on_room) // what shows the listener elsewhere drawn again
            on_room();
        repaint();
        return;
    }
    if (dragged_)
    {
        if (StudioSession* session = audio_.session())
            session->end_gesture();
        dragged_.reset();
        framed_ = size_; // the eyes frame the place as it now is
        repaint();
        return;
    }
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    if (const auto face = face_at(e.position))
    {
        set_picked(face);
        if (on_face)
            on_face(*face);
    }
}

void PlaceView::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;
    zoom_ = std::clamp(wheel.deltaY > 0.0f ? zoom_ * room_creator::ZOOM_STEP : zoom_ / room_creator::ZOOM_STEP,
                       room_creator::ZOOM_MIN, room_creator::ZOOM_MAX);
    repaint();
}
} // namespace grms::ui
