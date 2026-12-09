// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Designs a room and its sources as one listener's head hears them, on the solver thread (a hybrid rendering). Up to
// the room's mixing time after a source's direct sound (scene/room/mixing_time.hpp), every sound is a path: the
// direct sound and each image source (scene/room/image_sources.hpp), with what its walls leave of it
// (scene/room/wall_reflection.hpp). From the mixing time on, the room's late reverberation takes over
// (scene/room/room_tail.hpp): its network, its shaping and the head's ear filters are the room's, designed once; each
// source only sends into it (scene/room/tail_send_design.hpp).
#pragma once

#include <cmath>
#include <vector>

#include "models/absorption_settings.hpp"
#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/image_source.hpp"
#include "models/pose.hpp"
#include "models/room_design.hpp"
#include "models/shoebox_room.hpp"
#include "models/source_design.hpp"
#include "models/tail_levels.hpp"
#include "models/vector3.hpp"
#include "scene/listener/diffuse_field.hpp"
#include "scene/listener/path_designer.hpp"
#include "scene/listener/tail_ears_design.hpp"
#include "scene/room/face_reflectance.hpp"
#include "scene/room/image_sources.hpp"
#include "scene/room/mixing_time.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_calibration.hpp"
#include "scene/room/tail_network_design.hpp"
#include "scene/room/tail_send_design.hpp"
#include "scene/room/tail_shape_design.hpp"
#include "scene/room/wall_reflection.hpp"
#include "scene/sources/directivity.hpp"
#include "scene/sources/radiated_power.hpp"

namespace grms
{
class SceneDesigner
{
public:
    // `head` must outlive the designer
    SceneDesigner(const HrirSet& head, const ShoeboxRoom& room, const AirConditions& air, double sample_rate)
        : room_(room), air_(air), sample_rate_(sample_rate), acoustics_(room_, air_), paths_(head, air_),
          walls_(room_, paths_.frequencies()), mixing_time_(MixingTime::perceptual(room_))
    {
        design_.network = TailNetworkDesign::design(acoustics_, sample_rate_);
        const TailLevels levels = TailCalibration::late_levels(design_.network, acoustics_, sample_rate_);
        design_.shape = TailShapeDesign::design(acoustics_, levels, mixing_time_, sample_rate_);
        design_.ears = TailEarsDesign::design(DiffuseField(head, paths_.grid()), levels);
    }

    // the acoustics, the path designer and the walls hold the designer's own members
    SceneDesigner(const SceneDesigner&) = delete;
    SceneDesigner& operator=(const SceneDesigner&) = delete;

    const RoomDesign& room() const { return design_; }

    double mixing_time() const { return mixing_time_; } // s, from the direct sound

    // the longest delay a path or a send of this room can have, whatever the source's and the listener's places in
    // it: its diagonal travelled, then the mixing time (s)
    double max_delay() const
    {
        return distance({}, room_.size) / acoustics_.sound_speed() + mixing_time_;
    }

    // what a source radiating as `directivity` does sends into the tail, wherever it stands (long: once per source)
    AbsorptionSettings send_shape(const Directivity& directivity) const
    {
        return TailSendDesign::shape(RadiatedPower(directivity), sample_rate_);
    }

    // `source`, radiating as `directivity` does (sending `send_shape` into the tail), heard by `listener`
    SourceDesign source(const Pose& source, const Directivity& directivity, const AbsorptionSettings& send_shape,
                        const Pose& listener) const
    {
        const double direct = distance(source.position, listener.position);
        const std::vector<ImageSource> images = ImageSources::within(
            room_, source.position, listener.position, direct + acoustics_.sound_speed() * mixing_time_);
        SourceDesign design;
        design.paths.reserve(images.size());
        for (const ImageSource& image : images)
            design.paths.push_back(
                {image.copy, paths_.design(image, source, directivity, listener, WallReflection(walls_, image))});
        design.send.delay =
            TailSendDesign::delay(acoustics_, direct, mixing_time_, design_.ears.latency, sample_rate_);
        design.send.shape = send_shape;
        return design;
    }

    SourceDesign source(const Pose& source, const Directivity& directivity, const Pose& listener) const
    {
        return this->source(source, directivity, send_shape(directivity), listener);
    }

private:
    static double distance(const Vector3& a, const Vector3& b)
    {
        const double dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    ShoeboxRoom room_;
    AirConditions air_;
    double sample_rate_;
    RoomAcoustics acoustics_;
    PathDesigner paths_;
    FaceReflectance walls_;
    double mixing_time_;
    RoomDesign design_;
};
} // namespace grms
