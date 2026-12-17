// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/room_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "app/room/floor_shadow.hpp"
#include "app/room/head_dial.hpp"
#include "app/room/stand_guides.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/instrument_name.hpp"
#include "constants/angles.hpp"
#include "constants/catalogue.hpp"
#include "constants/handpan/body.hpp"
#include "constants/session.hpp"
#include "session/players/stand_installer.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "models/vector3.hpp"
#include "modules/instruments/instrument_bodies.hpp"

namespace grms::ui
{
RoomView::RoomView(StudioAudio& audio) : audio_(audio), frames_(this, [this](double seconds) { advance(seconds); }) {}

void RoomView::refresh()
{
    poses_.clear();
    figures_.clear();
    StudioSession* session = audio_.session();
    if (session == nullptr)
    {
        repaint();
        return;
    }
    for (std::size_t i = 0; i < session->setup().project.instruments.size(); ++i)
    {
        poses_.push_back(session->setup().project.instruments[i].pose);
        if (const auto model = session->hand_pan(i))
            figures_.emplace_back(model->sound(), poses_.back(), i);
    }
    glow_db_.resize(figures_.size(), room_view::RADIATED_FLOOR_DB);
    marks_.clear();
    repaint();
}

RoomCamera RoomView::camera() const { return {eyes(), getLocalBounds().toFloat()}; }

Pose RoomView::listener() const
{
    const StudioSession* session = audio_.session();
    return session != nullptr ? session->setup().project.listener : session::FIRST_LISTENER;
}

Pose RoomView::eyes() const
{
    const Pose listener = this->listener();
    if (depth_ <= 0.0 || dived_ >= poses_.size())
        return listener;
    const Pose& pan = poses_[dived_];
    const double yaw = pan.yaw * angles::RADIANS_PER_DEGREE;
    Pose player;
    player.position = {pan.position.x - room_view::DIVE_DISTANCE * std::cos(yaw),
                       pan.position.y - room_view::DIVE_DISTANCE * std::sin(yaw), listener.position.z};
    player.yaw = pan.yaw;
    const double t = depth_ * depth_ * (3.0 - 2.0 * depth_); // eased in and out
    const double turn = std::remainder(player.yaw - listener.yaw, 360.0); // the shorter way round
    Pose seen;
    seen.position = {listener.position.x + t * (player.position.x - listener.position.x),
                     listener.position.y + t * (player.position.y - listener.position.y),
                     listener.position.z + t * (player.position.z - listener.position.z)};
    seen.yaw = listener.yaw + t * turn;
    return seen;
}

void RoomView::dive(std::size_t instrument)
{
    dived_ = instrument;
    deep_ = 1.0;
}

void RoomView::surface() { deep_ = 0.0; }

void RoomView::glide(double elapsed)
{
    if (depth_ == deep_)
        return;
    const double step = elapsed / room_view::DIVE_SECONDS;
    depth_ = deep_ > depth_ ? std::min(deep_, depth_ + step) : std::max(deep_, depth_ - step);
    repaint();
    if (on_depth)
        on_depth(depth_);
}

void RoomView::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (on_dial(event.position))
    {
        move_listener(session::FIRST_LISTENER); // back to where the studio starts them
        return;
    }
    const RoomCamera view = camera();
    for (std::size_t i = figures_.size(); i-- > 0;)
        if (figures_[i].under(event.position, view))
        {
            if (on_open)
                on_open(figures_[i].instrument());
            return;
        }
}

void RoomView::set_picked(std::size_t instrument)
{
    if (instrument == picked_)
        return;
    picked_ = instrument;
    repaint();
}

void RoomView::advance(double seconds)
{
    const auto elapsed = static_cast<float>(last_frame_ > 0.0 ? seconds - last_frame_ : 0.0);
    last_frame_ = seconds;
    glide(elapsed);
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    take_touches(*session, elapsed);
    const NowPlaying now = session->now_playing();
    const StudioProject& project = session->setup().project;
    states_.resize(project.instruments.size());
    for (std::size_t i = 0; i < states_.size(); ++i)
        states_[i] = InstrumentName::state(project.instruments, i, project.conductor, now);
    for (std::size_t i = 0; i < glow_db_.size(); ++i)
    {
        const float peak = session->radiated(figures_[i].instrument());
        const float db = peak > 0.0f ? 20.0f * std::log10(peak) : room_view::RADIATED_FLOOR_DB;
        glow_db_[i] = std::max({db, glow_db_[i] - room_view::GLOW_DECAY_DB_PER_SECOND * elapsed,
                                room_view::RADIATED_FLOOR_DB});
    }
    repaint();
}

void RoomView::take_touches(StudioSession& session, double elapsed)
{
    marks_.advance(elapsed);
    const std::int64_t now = session.graph().samples_played();
    const double rate = session.setup().sample_rate;
    for (std::size_t p = 0; p < session.player_count(); ++p)
        while (const std::optional<PlayedTouch> touch = session.played(p))
            marks_.take(*touch, static_cast<double>(now - touch->sample) / rate);
}

void RoomView::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::WINDOW));
    StudioSession* session = audio_.session();
    if (session == nullptr)
    {
        paint_hint(g, audio_.status());
        return;
    }
    const RoomCamera view = camera();
    paint_room(g, view);
    // the farthest instrument first
    std::vector<std::size_t> order(figures_.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return view.scale_at(poses_[figures_[a].instrument()].position) <
               view.scale_at(poses_[figures_[b].instrument()].position);
    });
    const auto glow = [this](std::size_t i) {
        return std::clamp(1.0f - glow_db_[i] / room_view::RADIATED_FLOOR_DB, 0.0f, 1.0f);
    };
    for (const std::size_t i : order) // every ring under every instrument
        figures_[i].paint_rings(g, view, glow(i));
    for (const std::size_t i : order) // each instrument's shadow on the floor, under them all
        FloorShadow::paint(g, view, poses_[figures_[i].instrument()].position, catalogue::HAND_PAN.installation.radius);
    paint_guides(g, view, StandGuides::Layer::lines); // among the instruments: their domes hide what is behind
    for (const std::size_t i : order)
        figures_[i].paint(g, view, glow(i), marks_);
    paint_guides(g, view, StandGuides::Layer::text);
    paint_labels(g, view);
    paint_head(g);
    paint_hint(g, juce::String::fromUTF8("Seen from the listener  \xc2\xb7  drag the room or the dial to turn your "
                                         "head (double-click the dial: back home), drag an instrument to move its "
                                         "player (Shift: turn the stand, Ctrl: raise the instrument, Ctrl+Alt: the "
                                         "whole stand), click a field to strike it, or play keys 1 to 9 or MIDI"));
}

void RoomView::paint_room(juce::Graphics& g, const RoomCamera& view) const
{
    const Vector3 size = audio_.session()->setup().project.room.size;
    g.setColour(juce::Colour(colours::FLOOR));
    g.fillPath(view.polygon({{0.0, 0.0, 0.0}, {size.x, 0.0, 0.0}, {size.x, size.y, 0.0}, {0.0, size.y, 0.0}}));
    const juce::Colour line = juce::Colour(colours::LINE).withAlpha(room_view::LINE_ALPHA);
    g.setColour(line);
    const auto draw = [&](const Vector3& a, const Vector3& b, float width) {
        if (const auto segment = view.project(a, b))
            g.drawLine(*segment, width);
    };
    // the floor's grid
    for (double x = 0.0; x <= size.x + 1e-9; x += room_view::FLOOR_GRID)
        draw({x, 0.0, 0.0}, {x, size.y, 0.0}, borders::HAIRLINE);
    for (double y = 0.0; y <= size.y + 1e-9; y += room_view::FLOOR_GRID)
        draw({0.0, y, 0.0}, {size.x, y, 0.0}, borders::HAIRLINE);
    // the edges of the walls and the ceiling
    g.setColour(juce::Colour(colours::TEXT_DIM).withAlpha(room_view::LINE_ALPHA));
    const Vector3 corners[] = {{0.0, 0.0, 0.0}, {size.x, 0.0, 0.0}, {size.x, size.y, 0.0}, {0.0, size.y, 0.0}};
    for (std::size_t c = 0; c < 4; ++c)
    {
        const Vector3& a = corners[c];
        const Vector3& b = corners[(c + 1) % 4];
        draw(a, b, borders::RING);
        draw({a.x, a.y, size.z}, {b.x, b.y, size.z}, borders::RING);
        draw(a, {a.x, a.y, size.z}, borders::RING);
    }
}

void RoomView::paint_labels(juce::Graphics& g, const RoomCamera& view) const
{
    StudioSession* session = audio_.session();
    for (std::size_t i = 0; i < figures_.size(); ++i)
    {
        const auto at = view.project(figures_[i].top());
        if (!at)
            continue;
        const std::size_t instrument = figures_[i].instrument();
        const PlacedInstrument& pan = session->setup().project.instruments[instrument];
        const juce::String name = juce::String::fromUTF8(pan.name.c_str()).toUpperCase();
        const juce::String detail = instrument < states_.size() ? states_[instrument] : juce::String();
        const juce::Font title = Typefaces::get().heading(typography::SMALL);
        const juce::Font body = Typefaces::get().body(typography::CAPTION);
        const float width = std::max(juce::GlyphArrangement::getStringWidth(title, name),
                                     juce::GlyphArrangement::getStringWidth(body, detail)) +
                            2.0f * spacing::LG;
        const float height = typography::SMALL + typography::CAPTION + 3.0f * spacing::SM;
        const juce::Rectangle<float> box(at->x - width / 2.0f, at->y - height - spacing::XXL, width, height);
        g.setColour(juce::Colour(colours::PANEL));
        g.fillRoundedRectangle(box, borders::CORNER);
        const bool picked = instrument == picked_;
        g.setColour(juce::Colour(picked ? colours::ACCENT : colours::LINE));
        g.drawRoundedRectangle(box, borders::CORNER, picked ? borders::RING : borders::HAIRLINE);
        auto text = box.reduced(spacing::SM);
        g.setColour(juce::Colour(picked ? colours::ACCENT : colours::TEXT));
        g.setFont(title);
        g.drawText(name, text.removeFromTop(typography::SMALL + spacing::SM), juce::Justification::centred);
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.setFont(body);
        g.drawText(detail, text, juce::Justification::centred);
    }
}

void RoomView::paint_guides(juce::Graphics& g, const RoomCamera& view, StandGuides::Layer layer) const
{
    if (!guiding())
        return;
    const StudioProject& project = audio_.session()->setup().project;
    const std::size_t pressed = figures_[*pressed_].instrument();
    const Player& player = project.players.at(project.instruments[pressed].player);
    const InstrumentKind& kind = InstrumentBodies::kind(project.instruments[pressed].body);
    const Installation& installation = kind.installation;
    if (drag_ == Drag::moving)
        StandGuides::paint_move(g, view, pose_at_press_, poses_[pressed], installation.radius, project.room.size,
                                layer);
    else if (drag_ == Drag::rotating)
        StandGuides::paint_turn(g, view, player.place, pose_at_press_, poses_[pressed],
                                player.place.yaw - player_at_press_.yaw, installation.radius, layer);
    else // raised: the instrument pressed, or every one of the stand on a stand
    {
        const HeightRange heights = StandInstaller::comfortable(kind, player.posture);
        const double at_elbow = StandInstaller::elbow_height(player.posture) - installation.hands_above;
        for (std::size_t i = 0; i < project.instruments.size(); ++i)
        {
            const PlacedInstrument& pan = project.instruments[i];
            const bool raised = drag_ == Drag::raising ? i == pressed
                                                       : pan.player == project.instruments[pressed].player &&
                                                             !InstrumentBodies::on_body(pan.body);
            if (raised)
                StandGuides::paint_height(g, view, pan.pose, installation.radius, heights, at_elbow, layer);
        }
    }
}

juce::Rectangle<float> RoomView::dial() const
{
    const float size = room_view::HEAD_DIAL;
    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL);
    return {area.getRight() - size, area.getBottom() - size - typography::CAPTION - spacing::MD, size, size};
}

std::optional<juce::Point<float>> RoomView::seen_at(std::size_t instrument) const
{
    if (instrument >= poses_.size())
        return std::nullopt;
    Vector3 top = poses_[instrument].position;
    top.z += handpan::HANG_HEIGHT / 2.0;
    return camera().project(top);
}

bool RoomView::on_dial(juce::Point<float> point) const
{
    const juce::Rectangle<float> head = dial();
    return point.getDistanceFrom(head.getCentre()) <= 0.5f * head.getWidth();
}

void RoomView::aim(juce::Point<float> pointer)
{
    const juce::Point<float> from = pointer - dial().getCentre();
    if (from.getDistanceFromOrigin() < room_view::HEAD_DOT)
        return; // on the head itself: no direction
    Pose turned = listener();
    turned.yaw = HeadDial::yaw_toward(from);
    move_listener(turned);
}

void RoomView::move_listener(const Pose& listener)
{
    if (StudioSession* session = audio_.session())
        session->move_listener(listener);
    if (on_moved)
        on_moved();
    repaint();
}

void RoomView::paint_head(juce::Graphics& g) const
{
    const float size = room_view::HEAD_DIAL;
    const juce::Rectangle<float> dial = this->dial();
    g.setColour(juce::Colour(colours::LINE));
    g.drawEllipse(dial, borders::HAIRLINE);
    // the head seen from above, the room's x axis up: the wedge points where it faces
    const juce::Point<float> centre = dial.getCentre();
    const double facing_yaw = listener().yaw;
    const float facing = HeadDial::facing(facing_yaw);
    juce::Path wedge;
    wedge.addPieSegment(dial.reduced(spacing::SM), facing - room_view::HEAD_WEDGE, facing + room_view::HEAD_WEDGE,
                        0.0f);
    g.setColour(juce::Colour(colours::SIGNAL));
    g.fillPath(wedge);
    g.setColour(juce::Colour(colours::TEXT));
    g.fillEllipse(juce::Rectangle<float>(room_view::HEAD_DOT, room_view::HEAD_DOT).withCentre(centre));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().body(typography::CAPTION));
    const int yaw = static_cast<int>(std::lround(std::remainder(facing_yaw, 360.0)));
    g.drawText(juce::String::fromUTF8("you  \xc2\xb7  yaw ") + juce::String(yaw) + juce::String::fromUTF8("\xc2\xb0"),
               juce::Rectangle<float>(dial.getX() - size, dial.getBottom() + spacing::SM, 3.0f * size,
                                      typography::CAPTION + spacing::SM),
               juce::Justification::centred);
}

void RoomView::paint_hint(juce::Graphics& g, const juce::String& text) const
{
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(text,
               getLocalBounds().reduced(spacing::XXL, spacing::XL).removeFromTop(spacing::XXL),
               juce::Justification::centredLeft, true);
}

void RoomView::mouseDown(const juce::MouseEvent& event)
{
    drag_ = Drag::none;
    pressed_.reset();
    yaw_at_press_ = listener().yaw;
    if (on_dial(event.position))
    {
        drag_ = Drag::aiming; // at once, no drag to wait for
        aim(event.position);
        return;
    }
    const RoomCamera view = camera();
    const bool handling = event.mods.isCommandDown() || event.mods.isShiftDown(); // raising or turning: no strike
    for (std::size_t i = figures_.size(); i-- > 0;)
    {
        if (const auto note = figures_[i].field_under(event.position, view); note && !handling)
            audio_.play(figures_[i].instrument(), *note, room_view::STRIKE_VELOCITY);
        if (figures_[i].under(event.position, view))
        {
            if (on_pick)
                on_pick(figures_[i].instrument());
            pressed_ = i;
            lifted_ = 0.0;
            const std::size_t instrument = figures_[i].instrument();
            const Pose& pose = poses_[instrument];
            pose_at_press_ = pose;
            height_at_press_ = pose.position.z;
            floor_at_press_ = view.on_plane(event.position, pose.position.z);
            if (StudioSession* session = audio_.session())
            {
                const StudioProject& project = session->setup().project;
                player_at_press_ = project.players.at(project.instruments[instrument].player).place;
            }
            return;
        }
    }
}

void RoomView::mouseDrag(const juce::MouseEvent& event)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    if (drag_ == Drag::none)
    {
        if (event.getDistanceFromDragStart() < room_view::DRAG_START)
            return;
        const juce::ModifierKeys mods = event.mods;
        drag_ = !pressed_                                  ? Drag::turning
                : mods.isCommandDown() && mods.isAltDown() ? Drag::lifting
                : mods.isCommandDown()                     ? Drag::raising
                : mods.isShiftDown()                       ? Drag::rotating
                : floor_at_press_                          ? Drag::moving
                                                           : Drag::turning;
        if (handles_stand()) // the whole move one step of the history
            session->begin_gesture();
    }
    if (drag_ == Drag::aiming)
    {
        aim(event.position);
        return;
    }
    if (drag_ == Drag::turning)
    {
        Pose turned = listener();
        turned.yaw = yaw_at_press_ - event.getDistanceFromDragStartX() * room_view::TURN_DEGREES_PER_PIXEL;
        move_listener(turned);
        return;
    }
    if (drag_ == Drag::raising || drag_ == Drag::lifting) // as high as the pointer went, at the instrument's depth
    {
        const std::size_t raised = figures_[*pressed_].instrument();
        const double up = -static_cast<double>(event.getDistanceFromDragStartY());
        const double metres = up / camera().scale_at(poses_[raised].position);
        if (drag_ == Drag::raising)
            session->set_height(raised, height_at_press_ + metres);
        else
            lifted_ += session->raise_stand(session->setup().project.instruments[raised].player, metres - lifted_);
        refresh();
        if (on_moved)
            on_moved();
        return;
    }
    const std::size_t instrument = figures_[*pressed_].instrument();
    const std::size_t player = session->setup().project.instruments[instrument].player;
    if (drag_ == Drag::rotating) // the player turned where they stand, their stand turning round them
    {
        Pose turned = player_at_press_;
        turned.yaw = player_at_press_.yaw - event.getDistanceFromDragStartX() * room_view::TURN_DEGREES_PER_PIXEL;
        session->move_player(player, turned);
        refresh();
        if (on_moved)
            on_moved();
        return;
    }
    // the instrument's player moved with their whole stand, as far as the pointer went at the instrument's height
    const auto on_floor = camera().on_plane(event.position, poses_[instrument].position.z);
    if (!on_floor)
        return;
    const Vector3 size = session->setup().project.room.size;
    Pose place = player_at_press_;
    place.position.x = std::clamp(place.position.x + on_floor->x - floor_at_press_->x, room_view::WALL_MARGIN,
                                  size.x - room_view::WALL_MARGIN);
    place.position.y = std::clamp(place.position.y + on_floor->y - floor_at_press_->y, room_view::WALL_MARGIN,
                                  size.y - room_view::WALL_MARGIN);
    session->move_player(player, place);
    refresh();
    if (on_moved)
        on_moved();
    repaint();
}

void RoomView::mouseUp(const juce::MouseEvent&)
{
    if (handles_stand())
        if (StudioSession* session = audio_.session())
            session->end_gesture();
    drag_ = Drag::none;
    pressed_.reset();
}
} // namespace grms::ui
