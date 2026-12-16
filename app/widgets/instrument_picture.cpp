// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/instrument_picture.hpp"

#include <algorithm>
#include <cmath>

#include "app/room/room_camera.hpp"
#include "app/room/touch_marks.hpp"
#include "constants/angles.hpp"
#include "constants/handpan/body.hpp"
#include "constants/ui/load.hpp"
#include "constants/ui/room_view.hpp"

namespace grms::ui
{
void InstrumentPicture::show(const handpan::SoundModel& sound)
{
    figure_.emplace(sound, Pose{}, 0);
    repaint();
}

void InstrumentPicture::paint(juce::Graphics& g)
{
    if (!figure_)
        return;
    // the eyes far enough for a view as narrow as the eye's, above its player's side; the focal length that makes the
    // instrument span its share of the picture there (the room's camera given a view as much wider)
    const auto bounds = getLocalBounds().toFloat();
    const double elevation = load::PICTURE_ELEVATION * angles::RADIANS_PER_DEGREE;
    const Pose eyes{{-load::PICTURE_DISTANCE * std::cos(elevation), 0.0, load::PICTURE_DISTANCE * std::sin(elevation)},
                    0.0};
    const double focal = load::PICTURE_FILL * std::min(bounds.getWidth(), bounds.getHeight()) * load::PICTURE_DISTANCE / handpan::HANG_DIAMETER;
    const double wide = 2.0 * focal * std::tan(room_view::FIELD_OF_VIEW / 2.0 * angles::RADIANS_PER_DEGREE);
    const RoomCamera camera(eyes, bounds.withSizeKeepingCentre(static_cast<float>(wide), bounds.getHeight()));
    // its middle at the picture's middle
    if (const auto middle = camera.project({0.0, 0.0, 0.0}))
    {
        const juce::Graphics::ScopedSaveState saved(g);
        g.addTransform(juce::AffineTransform::translation(bounds.getCentre() - *middle));
        figure_->paint(g, camera, 0.0f, TouchMarks{});
    }
}
} // namespace grms::ui
