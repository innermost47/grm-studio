// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/hand_pan_roll.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "app/roll/ghost_layout.hpp"
#include "app/roll/ghost_painter.hpp"
#include "app/roll/roll_layout.hpp"
#include "app/roll/roll_painter.hpp"
#include "constants/handpan/parts.hpp"
#include "constants/transport.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "kit/note_names.hpp"

namespace grms::ui
{
using handpan::Pattern;
using handpan::PatternEditor;
using handpan::PatternHit;

HandPanRoll::HandPanRoll(StudioAudio& audio)
    : audio_(audio), frames_(this, [this](double seconds) { advance(seconds); })
{
    setWantsKeyboardFocus(true);
}

// ------------------------------------------------------------------ the part shown

const Pattern& HandPanRoll::pattern() const
{
    static const Pattern none;
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* pan = session != nullptr ? session->hand_pan_body(instrument_) : nullptr;
    if (pan == nullptr)
        return none;
    const auto& parts = pan->parts;
    return part_ >= 0 && part_ < static_cast<int>(parts.size()) ? parts[static_cast<std::size_t>(part_)].pattern : none;
}

void HandPanRoll::show(std::size_t instrument, int part)
{
    instrument_ = instrument;
    part_ = part;
    edits_.reset();
    glow_.clear();
    bottom_ = target_ = 0.0;
    reload();
}

bool HandPanRoll::stale() const
{
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* body = session != nullptr ? session->hand_pan_body(instrument_) : nullptr;
    if (body == nullptr)
        return !columns_.empty();
    const StudioSetup& setup = session->setup();
    const PlacedInstrument& pan = setup.project.instruments[instrument_];
    return pattern() != shown_ || setup.project.tempo != shown_tempo_ ||
           setup.project.players.at(pan.player).hands != shown_player_ || pan.pose != shown_pose_ ||
           columns_.size() != body->settings.notes.size();
}

void HandPanRoll::reload()
{
    shown_ = pattern();
    columns_.clear();
    gaps_.clear();
    pitches_.clear();
    names_.clear();
    hands_.assign(shown_.hits.size(), std::nullopt);
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* body = session != nullptr ? session->hand_pan_body(instrument_) : nullptr;
    if (body != nullptr)
    {
        const StudioSetup& setup = session->setup();
        const PlacedInstrument& pan = setup.project.instruments[instrument_];
        const std::vector<int>& notes = body->settings.notes;
        shown_tempo_ = setup.project.tempo;
        shown_player_ = setup.project.players.at(pan.player).hands;
        shown_pose_ = pan.pose;
        pitches_ = GhostLayout::pitches(notes, ghosts_);
        const std::vector<int> laid = GhostLayout::columns(pitches_, shown_player_.handedness);
        columns_.assign(laid.begin(), laid.begin() + static_cast<std::ptrdiff_t>(notes.size()));
        gaps_.assign(laid.begin() + static_cast<std::ptrdiff_t>(notes.size()), laid.end());
        for (const int note : notes)
            names_.push_back(notes::name_of_midi(note));
        if (part_ >= 0)
            hands_ = session->rehearse(instrument_, part_);
        hands_.resize(shown_.hits.size());
    }
    glow_.resize(shown_.hits.size(), 0.0f);
    edits_.keep_within(shown_);
    scroll_to(target_); // where it glides, not where it is: a change mid-glide never sends it back
    repaint();
}

bool HandPanRoll::offers(RollToolbar::Command command) const
{
    return command != RollToolbar::undo && command != RollToolbar::redo && command != RollToolbar::count;
}

void HandPanRoll::command(RollToolbar::Command command)
{
    switch (command)
    {
    case RollToolbar::select_all:
        select_all();
        break;
    case RollToolbar::copy:
        copy();
        break;
    case RollToolbar::paste:
        paste();
        break;
    case RollToolbar::clone:
        clone();
        break;
    case RollToolbar::clear:
        clear();
        break;
    case RollToolbar::undo:
    case RollToolbar::redo:
    case RollToolbar::count:
        break;
    }
}

void HandPanRoll::set_ghosts(std::vector<GhostNote> ghosts)
{
    if (ghosts == ghosts_)
        return;
    ghosts_ = std::move(ghosts);
    reload();
}

void HandPanRoll::apply(const Pattern& changed)
{
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* pan = session != nullptr ? session->hand_pan_body(instrument_) : nullptr;
    if (pan == nullptr || part_ < 0)
        return;
    std::vector<handpan::HandPanPart> parts = pan->parts;
    if (part_ >= static_cast<int>(parts.size()))
        return;
    parts[static_cast<std::size_t>(part_)].pattern = changed;
    session->set_parts(instrument_, parts);
    reload();
    if (on_changed)
        on_changed();
}

// ------------------------------------------------------------------ scrolling and playing

RollGeometry HandPanRoll::geometry() const
{
    return RollGeometry(roll_area_.getWidth(), roll_area_.getHeight(), shown_.steps_per_bar(),
                        std::max(RollLayout::reach(columns_), RollLayout::reach(gaps_)), bottom_);
}

void HandPanRoll::scroll_to(double bottom)
{
    const int per_bar = std::max(1, shown_.steps_per_bar());
    const double last = RollGeometry::last_bottom(shown_.step_count(), per_bar);
    target_ = std::clamp(std::round(bottom / per_bar) * per_bar, 0.0, last);
    if (bottom_ < 0.0 || bottom_ > last) // the part grew shorter under it: no glide from nowhere
        bottom_ = target_;
    repaint();
}

int HandPanRoll::shown_bar() const
{
    return static_cast<int>(std::lround(target_)) / std::max(1, shown_.steps_per_bar());
}

void HandPanRoll::scroll_bars(int bars) { scroll_to(target_ + static_cast<double>(bars) * shown_.steps_per_bar()); }

void HandPanRoll::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    // every event through the gestures: Windows reports a touchpad's scroll as notches; a burst is a gesture, a bar
    const float delta = wheel.isReversed ? -wheel.deltaY : wheel.deltaY;
    scroll_bars(wheel_.feed(delta, juce::Time::getMillisecondCounterHiRes()));
}

int HandPanRoll::playing_step() const
{
    StudioSession* session = audio_.session();
    if (session == nullptr || part_ < 0 || shown_.step_count() <= 0)
        return -1;
    const Transport& transport = session->transport();
    const double beat = transport.shown_beat();
    if (!transport.shown_playing() && beat <= 0.0)
        return -1;
    const double in_part = session->part_beat(instrument_, part_, beat);
    if (in_part < 0.0)
        return -1;
    return std::clamp(static_cast<int>(std::floor(in_part / shown_.step_beats() + 1e-9)), 0, shown_.step_count() - 1);
}

void HandPanRoll::advance(double seconds)
{
    const double elapsed = last_frame_ >= 0.0 ? seconds - last_frame_ : 0.0;
    last_frame_ = seconds;
    StudioSession* session = audio_.session();
    if (heard_note_ && (seconds >= heard_until_ || session == nullptr))
    {
        if (session != nullptr)
            session->play({instrument_, 0, *heard_note_, 0, TouchKind::lift});
        heard_note_.reset();
    }
    if (std::abs(target_ - bottom_) > 0.001)
    {
        const double t = 1.0 - std::exp(-elapsed * roll::SCROLL_RATE);
        bottom_ += (target_ - bottom_) * std::clamp(t, 0.05, 1.0);
        if (std::abs(target_ - bottom_) < 0.05)
            bottom_ = target_;
        repaint();
    }
    if (drag_ == Drag::none && stale())
        reload();
    const bool glowing = fade(elapsed);
    const int step = playing_step();
    if (step == shown_step_)
    {
        if (glowing)
            repaint();
        return;
    }
    shown_step_ = step;
    const bool playing = session != nullptr && session->transport().shown_playing();
    if (step >= 0 && playing)
    {
        light_step(step);
        const int per_bar = std::max(1, shown_.steps_per_bar());
        if (drag_ == Drag::none && (step < bottom_ || step >= bottom_ + per_bar)) // the view follows the playhead
            scroll_to(static_cast<double>(step / per_bar * per_bar));
    }
    repaint();
}

void HandPanRoll::light_step(int step)
{
    for (std::size_t i = 0; i < shown_.hits.size() && i < glow_.size(); ++i)
        if (shown_.hits[i].step == step && i < hands_.size() && hands_[i]) // a refused hit does not sound
            glow_[i] = 1.0f;
}

bool HandPanRoll::fade(double seconds)
{
    const auto keep = static_cast<float>(std::exp(-seconds / roll::GLOW_SECONDS));
    bool any = false;
    for (float& light : glow_)
    {
        light = light * keep < roll::GLOW_THRESHOLD ? 0.0f : light * keep;
        any = any || light > 0.0f;
    }
    return any;
}

void HandPanRoll::resized()
{
    juce::Rectangle<int> area = getLocalBounds();
    names_area_ = area.removeFromBottom(roll::NAMES);
    left_gutter_ = area.removeFromLeft(roll::GUTTER);
    right_gutter_ = area.removeFromRight(roll::GUTTER);
    roll_area_ = area.withTrimmedTop(spacing::MD);
    names_area_ = names_area_.withX(roll_area_.getX()).withWidth(roll_area_.getWidth());
}

// ------------------------------------------------------------------ where things are

RollPoint HandPanRoll::roll_point(juce::Point<float> view) const
{
    return {static_cast<double>(view.x) - roll_area_.getX(), static_cast<double>(view.y) - roll_area_.getY()};
}

int HandPanRoll::column_of(int field) const
{
    return field >= 0 && field < static_cast<int>(columns_.size()) ? columns_[static_cast<std::size_t>(field)] : 0;
}

juce::Point<float> HandPanRoll::field_point(int step, int field) const
{
    const RollPoint c = geometry().centre(step, column_of(field));
    return {static_cast<float>(c.x + roll_area_.getX()), static_cast<float>(c.y + roll_area_.getY())};
}

juce::Point<float> HandPanRoll::hit_point(int hit) const
{
    const PatternHit& h = shown_.hits.at(static_cast<std::size_t>(hit));
    const RollPoint c = geometry().hit_centre(h.step, column_of(h.field), h.x, h.y, h.size);
    return {static_cast<float>(c.x + roll_area_.getX()), static_cast<float>(c.y + roll_area_.getY())};
}

juce::Point<float> HandPanRoll::hit_rim_point(int hit) const
{
    const PatternHit& h = shown_.hits.at(static_cast<std::size_t>(hit));
    const auto radius = static_cast<float>(geometry().hit_radius(column_of(h.field), h.size));
    return hit_point(hit) + juce::Point<float>(0.85f * radius, 0.0f);
}

juce::Point<float> HandPanRoll::gutter_point(int step) const
{
    return {left_gutter_.toFloat().getCentreX(), static_cast<float>(roll_area_.getY() + geometry().row_y(step))};
}

int HandPanRoll::bar_under(float y) const
{
    const int step =
        std::clamp(geometry().step_at(static_cast<double>(y) - roll_area_.getY()), 0, std::max(0, shown_.step_count() - 1));
    return step / std::max(1, shown_.steps_per_bar());
}

int HandPanRoll::hit_under(RollPoint point) const
{
    const RollGeometry geo = geometry();
    const StepRange range = geo.visible(shown_.step_count());
    for (int i = static_cast<int>(shown_.hits.size()) - 1; i >= 0; --i) // the last drawn is on top
    {
        const PatternHit& h = shown_.hits[static_cast<std::size_t>(i)];
        if (h.step < range.first || h.step > range.last || h.field < 0 || h.field >= static_cast<int>(columns_.size()))
            continue;
        const int column = column_of(h.field);
        const RollPoint c = geo.hit_centre(h.step, column, h.x, h.y, h.size);
        if (std::hypot(point.x - c.x, point.y - c.y) <= geo.hit_radius(column, h.size) + roll::HIT_RIM_MARGIN)
            return i;
    }
    return -1;
}

bool HandPanRoll::on_rim(int hit, RollPoint point) const
{
    const PatternHit& h = shown_.hits[static_cast<std::size_t>(hit)];
    const RollGeometry geo = geometry();
    const int column = column_of(h.field);
    const RollPoint c = geo.hit_centre(h.step, column, h.x, h.y, h.size);
    return RollGeometry::on_rim(std::hypot(point.x - c.x, point.y - c.y), geo.hit_radius(column, h.size));
}

bool HandPanRoll::field_under(RollPoint point, int& step, int& field) const
{
    const RollGeometry geo = geometry();
    const StepRange range = geo.visible(shown_.step_count());
    for (int s = range.first; s <= range.last; ++s)
        for (std::size_t f = 0; f < columns_.size(); ++f)
            if (geo.on_field(s, columns_[f], point))
            {
                step = s;
                field = static_cast<int>(f);
                return true;
            }
    return false;
}

// ------------------------------------------------------------------ the commands

void HandPanRoll::select_bar(int bar, bool add)
{
    edits_.select_bar(shown_, bar, add);
    repaint();
}

void HandPanRoll::select_all()
{
    edits_.select_all(shown_);
    repaint();
}

void HandPanRoll::copy() { edits_.copy(shown_); }

void HandPanRoll::cut()
{
    Pattern p = shown_;
    if (edits_.cut(p))
        apply(p);
    repaint();
}

void HandPanRoll::paste()
{
    Pattern p = shown_;
    if (edits_.paste(p, shown_bar()))
        apply(p);
    repaint();
}

void HandPanRoll::clone()
{
    Pattern p = shown_;
    int filled = -1;
    if (edits_.clone(p, filled))
        apply(p);
    if (filled >= 0)
        scroll_to(static_cast<double>(filled) * shown_.steps_per_bar());
    repaint();
}

void HandPanRoll::clear()
{
    Pattern p = shown_;
    if (edits_.clear(p))
        apply(p);
    repaint();
}

void HandPanRoll::remove_selection()
{
    Pattern p = shown_;
    if (edits_.remove_selection(p))
        apply(p);
    repaint();
}

void HandPanRoll::gesture(bool begins)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    if (begins)
        session->begin_gesture();
    else
        session->end_gesture();
}

void HandPanRoll::change(const std::function<void(Pattern&)>& edit)
{
    Pattern p = shown_;
    if (edits_.commit(p, edit))
        apply(p);
}

void HandPanRoll::hear(const PatternHit& hit)
{
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* pan = session != nullptr ? session->hand_pan_body(instrument_) : nullptr;
    if (pan == nullptr || session->transport().shown_playing() || hit.field < 0 ||
        hit.field >= static_cast<int>(pan->settings.notes.size()))
        return;
    if (heard_note_) // the finger of the hit heard before lifted first
        session->play({instrument_, 0, *heard_note_, 0, TouchKind::lift});
    heard_note_.reset();
    // heard as the part plays it (a harmonic's finger laid, then its strike), its finger lifted when its length ends
    Pattern alone = shown_;
    PatternHit heard = hit;
    heard.step = 0;
    alone.hits = {heard};
    const std::vector<int>& notes = pan->settings.notes;
    for (const PartGesture& g : handpan::PatternCompiler::compile(alone, notes, instrument_, false))
        if (g.gesture.kind != TouchKind::lift)
            session->play(g.gesture);
    if (hit.kind != handpan::HitKind::strike)
    {
        heard_note_ = notes[static_cast<std::size_t>(hit.field)];
        heard_until_ = last_frame_ + std::max(1, hit.length) * shown_.step_beats() * transport::SECONDS_PER_MINUTE /
                                         std::max(1.0, session->setup().project.tempo);
    }
}

void HandPanRoll::show_hit_menu()
{
    enum Item
    {
        automatic = 1,
        left,
        right,
        remove,
        strike,
        muted,
        fifth,
        octave
    };
    const PatternHit& chosen = shown_.hits.at(static_cast<std::size_t>(edits_.selection().front()));
    juce::PopupMenu menu;
    menu.addItem(automatic, "Hand: the player's choice", true, chosen.hand == HandChoice::automatic);
    menu.addItem(left, "Left hand", true, chosen.hand == HandChoice::left);
    menu.addItem(right, "Right hand", true, chosen.hand == HandChoice::right);
    menu.addSeparator();
    menu.addItem(strike, "Strike", true, chosen.kind == handpan::HitKind::strike);
    menu.addItem(muted, "Muted (the finger stays)", true, chosen.kind == handpan::HitKind::muted);
    menu.addItem(fifth, "Harmonic: fifth (both hands)", true, chosen.kind == handpan::HitKind::harmonic_fifth);
    menu.addItem(octave, "Harmonic: octave (both hands)", true, chosen.kind == handpan::HitKind::harmonic_octave);
    menu.addSeparator();
    menu.addItem(remove, "Delete");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
                       [self = juce::Component::SafePointer<HandPanRoll>(this)](int item) {
                           if (self == nullptr || item == 0)
                               return;
                           if (item == remove)
                           {
                               self->remove_selection();
                               return;
                           }
                           const std::vector<int> hits = self->edits_.selection();
                           Pattern p = self->shown_;
                           bool did = false;
                           if (item >= strike)
                           {
                               const handpan::HitKind kind = item == muted   ? handpan::HitKind::muted
                                                             : item == fifth ? handpan::HitKind::harmonic_fifth
                                                             : item == octave ? handpan::HitKind::harmonic_octave
                                                                              : handpan::HitKind::strike;
                               did = self->edits_.commit(p, [&](Pattern& q) { PatternEditor::set_kind(q, hits, kind); });
                           }
                           else
                           {
                               const HandChoice hand = item == left    ? HandChoice::left
                                                       : item == right ? HandChoice::right
                                                                       : HandChoice::automatic;
                               did = self->edits_.commit(p, [&](Pattern& q) { PatternEditor::set_hand(q, hits, hand); });
                           }
                           if (did)
                               self->apply(p);
                       });
}

// ------------------------------------------------------------------ gestures

void HandPanRoll::add_hit(RollPoint point, int step, int field)
{
    PatternHit added;
    added.step = step;
    added.field = field;
    added.size = handpan::HIT_SIZE_DEFAULT;
    const RollPoint place =
        RollGeometry::snapped(geometry().place_on_field(step, column_of(field), point, added.size), added.size);
    added.x = place.x;
    added.y = place.y;
    Pattern p = shown_;
    const int index = PatternEditor::add(p, added);
    if (index < 0)
        return; // no hand left at this step
    apply(p);
    edits_.select_only(index);
    anchor_ = index;
    drag_base_ = p;
    drag_ = Drag::size; // a drag up or down sets how loud
    hear(added);
}

void HandPanRoll::mouseMove(const juce::MouseEvent& e)
{
    if (left_gutter_.toFloat().contains(e.position))
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor); // a bar to select
        return;
    }
    const RollPoint point = roll_point(e.position);
    const int hit = hit_under(point);
    if (hit >= 0)
        setMouseCursor(on_rim(hit, point) ? juce::MouseCursor::UpDownResizeCursor
                                          : juce::MouseCursor::DraggingHandCursor);
    else
        setMouseCursor(juce::MouseCursor::NormalCursor);
}

juce::String HandPanRoll::getTooltip()
{
    const RollPoint point = roll_point(getMouseXYRelative().toFloat());
    int step = 0, field = 0;
    if (hit_under(point) >= 0 || !field_under(point, step, field))
        return {};
    const RollGeometry geo = geometry();
    const int column = column_of(field);
    const RollPoint c = geo.centre(step, column);
    const double r = geo.radius(column);
    const TouchPoint at{(point.x - c.x) / r, (point.y - c.y) / r};
    const TouchPoint o = handpan::FieldShapes::octave_antinode(), p = handpan::FieldShapes::fifth_antinode();
    const auto near = [&](TouchPoint spot) {
        return std::hypot(std::fabs(at.x) - spot.x, std::fabs(at.y) - spot.y) <= roll::SNAP_DISTANCE;
    };
    if (near({}))
        return "D: the fundamental's sweet spot";
    if (near(o))
        return "O: the octave rings louder struck here";
    if (near(p))
        return "P: the fifth rings louder struck here";
    return {};
}

void HandPanRoll::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    drag_ = Drag::none;
    if (left_gutter_.toFloat().contains(e.position)) // the bars' numbers: a bar selected whole
    {
        select_bar(bar_under(e.position.y), e.mods.isCommandDown());
        return;
    }
    drag_base_ = shown_;
    gesture(true); // what the press and the drag change, one step
    down_y_ = e.position.y;
    const RollPoint point = roll_point(e.position);
    const int hit = hit_under(point);
    int step = 0, field = 0;
    const bool on_field = field_under(point, step, field);
    if (e.mods.isPopupMenu())
    {
        if (hit >= 0)
        {
            if (!edits_.selected(hit))
                edits_.select_only(hit);
            repaint();
            show_hit_menu();
        }
        return;
    }
    anchor_ = hit;
    if (hit >= 0)
    {
        if (e.mods.isCommandDown())
            drag_ = Drag::move; // a click without a drag toggles it (mouseUp)
        else
        {
            if (!edits_.selected(hit))
                edits_.select_only(hit);
            drag_ = on_rim(hit, point) ? Drag::size : Drag::move; // its rim: how loud; its body: where
        }
        repaint();
        return;
    }
    if (e.mods.isCommandDown())
    {
        drag_ = Drag::rectangle;
        rectangle_ = {static_cast<float>(point.x), static_cast<float>(point.y), 0.0f, 0.0f};
        return;
    }
    if (on_field)
        add_hit(point, step, field);
    else
    {
        edits_.deselect();
        repaint();
    }
}

void HandPanRoll::drag_move(RollPoint point)
{
    edits_.include(anchor_);
    int step = 0, field = 0;
    if (!field_under(point, step, field))
        return;
    const PatternHit& from = drag_base_.hits[static_cast<std::size_t>(anchor_)];
    const bool single = edits_.selection().size() == 1;
    const int column = column_of(single ? field : from.field);
    RollPoint place = geometry().place_on_field(step, column, point, from.size);
    if (single)
        place = RollGeometry::snapped(place, from.size); // onto a sweet spot it comes close to
    Pattern p;
    if (PatternEditor::move(p, drag_base_, edits_.selection(), step - from.step, single ? field : -1,
                            place.x - from.x, place.y - from.y))
        apply(p);
}

void HandPanRoll::mouseDrag(const juce::MouseEvent& e)
{
    switch (drag_)
    {
    case Drag::size:
    {
        Pattern p;
        PatternEditor::resize(p, drag_base_, edits_.selection(), (down_y_ - e.position.y) / roll::HIT_SIZE_DRAG_PIXELS);
        apply(p);
        break;
    }
    case Drag::move:
        if (e.mouseWasDraggedSinceMouseDown() && anchor_ >= 0)
            drag_move(roll_point(e.position));
        break;
    case Drag::rectangle:
    {
        const RollPoint at = roll_point(e.position), from = roll_point(e.mouseDownPosition);
        rectangle_ = juce::Rectangle<float>(juce::Point<float>(static_cast<float>(from.x), static_cast<float>(from.y)),
                                            juce::Point<float>(static_cast<float>(at.x), static_cast<float>(at.y)));
        repaint();
        break;
    }
    case Drag::none:
        break;
    }
}

void HandPanRoll::mouseUp(const juce::MouseEvent& e)
{
    const std::vector<PatternHit>& hits = shown_.hits;
    if (drag_ == Drag::size && anchor_ >= 0 && anchor_ < static_cast<int>(hits.size()) &&
        anchor_ < static_cast<int>(drag_base_.hits.size()) &&
        hits[static_cast<std::size_t>(anchor_)].size != drag_base_.hits[static_cast<std::size_t>(anchor_)].size)
        hear(hits[static_cast<std::size_t>(anchor_)]); // its new loudness
    if (drag_ == Drag::move && e.mods.isCommandDown() && !e.mouseWasDraggedSinceMouseDown() && anchor_ >= 0)
        edits_.toggle(anchor_);
    if (drag_ == Drag::rectangle && e.mouseWasDraggedSinceMouseDown())
    {
        std::vector<int> inside;
        const RollGeometry geo = geometry();
        const StepRange range = geo.visible(shown_.step_count());
        for (int i = 0; i < static_cast<int>(hits.size()); ++i)
        {
            const PatternHit& h = hits[static_cast<std::size_t>(i)];
            const RollPoint c = geo.hit_centre(h.step, column_of(h.field), h.x, h.y, h.size);
            if (h.step >= range.first && h.step <= range.last &&
                rectangle_.contains(static_cast<float>(c.x), static_cast<float>(c.y)))
                inside.push_back(i);
        }
        edits_.select(inside);
    }
    gesture(false);
    drag_ = Drag::none;
    repaint();
}

void HandPanRoll::mouseDoubleClick(const juce::MouseEvent& e)
{
    const int hit = hit_under(roll_point(e.position));
    if (hit < 0 || e.mods.isCommandDown())
        return;
    drag_ = Drag::none;
    edits_.select_only(hit);
    remove_selection();
}

bool HandPanRoll::keyPressed(const juce::KeyPress& key)
{
    const auto command = juce::ModifierKeys::commandModifier;
    const struct
    {
        juce::KeyPress key;
        std::function<void()> run;
    } shortcuts[] = {
        {juce::KeyPress(juce::KeyPress::deleteKey), [this] { remove_selection(); }},
        {juce::KeyPress(juce::KeyPress::backspaceKey), [this] { remove_selection(); }},
        {juce::KeyPress(juce::KeyPress::escapeKey),
         [this] {
             if (edits_.selection().empty() && edits_.selected_bars().empty())
             {
                 if (on_leave)
                     on_leave();
                 return;
             }
             edits_.deselect();
             repaint();
         }},
        {juce::KeyPress('a', command, 0), [this] { select_bar(shown_bar(), false); }}, // the bar on screen (Anthony)
        {juce::KeyPress('c', command, 0), [this] { copy(); }},
        {juce::KeyPress('x', command, 0), [this] { cut(); }},
        {juce::KeyPress('v', command, 0), [this] { paste(); }},
        {juce::KeyPress('d', command, 0), [this] { clone(); }},
    }; // undo and redo are the studio's (app/studio_application.hpp)
    for (const auto& s : shortcuts)
        if (key == s.key)
        {
            s.run();
            return true;
        }
    return false;
}

// ------------------------------------------------------------------ painting

void HandPanRoll::paint(juce::Graphics& g)
{
    const RollGeometry geo = geometry();
    const StepRange range = geo.visible(shown_.step_count());
    const RollPainter painter(shown_, columns_, hands_, glow_, edits_, shown_step_);
    std::vector<int> laid = columns_; // the fields' columns, then the gaps'
    laid.insert(laid.end(), gaps_.begin(), gaps_.end());
    const GhostPainter ghosts(ghosts_, pitches_, laid, columns_.size(), shown_.step_beats(), shown_.step_count());
    {
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(roll_area_);
        g.setOrigin(roll_area_.getPosition());
        painter.selected_bars(g, geo, static_cast<float>(roll_area_.getWidth()));
        painter.fields(g, geo, range);
        ghosts.gaps(g, geo, range);
        ghosts.notes(g, geo, range, static_cast<float>(roll_area_.getWidth()));
        painter.hits(g, geo, range);
        if (drag_ == Drag::rectangle)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(opacity::HOVER));
            g.fillRect(rectangle_);
            g.setColour(juce::Colour(colours::ACCENT));
            g.drawRect(rectangle_, borders::HAIRLINE);
        }
    }
    painter.gutters(g, geo, range, left_gutter_.toFloat(), right_gutter_.toFloat(), static_cast<float>(roll_area_.getY()));
    painter.names(g, geo, names_area_.toFloat(), static_cast<float>(roll_area_.getX()), names_);
    ghosts.gap_names(g, geo, names_area_.toFloat(), static_cast<float>(roll_area_.getX()));
}
} // namespace grms::ui
