// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scene for the solver worker (kit/solver_worker.hpp): a request (models/scene_request.hpp) designs the room and
// its sources as the listener hears them (scene/scene_designer.hpp). The scene's path budget goes to the most
// energetic reflections, whichever source they come from (scene/path_allocation.hpp), as long as the audio thread's
// time given allows (scene/time_budget.hpp). Only what a request changes is designed again: the room (its network,
// its calibration, the head's ear filters: the long part) only when the room, the air, the head or the sample rate
// change; a source only when it or the listener moved, or its share of the paths changed; what a source sends into
// the tail (its power over the sphere) once per directivity. Anything kept is what designing it again would give, bit
// for bit.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "kit/solver.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/solved.hpp"
#include "models/source_placement.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room/tail_send_design.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/directivity.hpp"
#include "scene/time_budget.hpp"

namespace grms
{
class SceneSolver : public Solver<SceneRequest, SceneDesign>
{
public:
    explicit SceneSolver(HeadFiles heads) : heads_(std::move(heads)) {}

    SceneDesign solve(const SceneRequest& request, const Solved<SceneRequest, SceneDesign>* last) override
    {
        if (request.path_budget == 0)
            throw std::invalid_argument("a scene's sources are heard along one path at least");
        for (const SourcePlacement& placement : request.sources)
            if (placement.directivity == nullptr)
                throw std::invalid_argument("a source of the scene has no directivity");
        if (designer_ == nullptr || !same_room(request, designed_))
            design_room(request);

        const std::vector<std::size_t> counts = allocate(*designer_, request);
        const bool kept = last != nullptr && same_room(request, last->settings) &&
                          request.listener == last->settings.listener;
        SceneDesign design;
        design.room = designer_->room();
        design.room_revision = room_revision_;
        design.places = request.places;
        design.roster = request.roster;
        design.sources.reserve(request.sources.size());
        design.source_revisions.reserve(request.sources.size());
        for (std::size_t s = 0; s < request.sources.size(); ++s)
        {
            const SourcePlacement& placement = request.sources[s];
            const std::optional<std::size_t> before = kept ? earlier(request, last->settings, s) : std::nullopt;
            if (before && last->settings.sources[*before] == placement &&
                last->model.sources[*before].paths.size() == counts[s])
            {
                design.sources.push_back(last->model.sources[*before]);
                design.source_revisions.push_back(last->model.source_revisions[*before]);
            }
            else
            {
                design.sources.push_back(designer_->source(placement.pose, *placement.directivity,
                                                           radiated(placement.directivity), request.listener,
                                                           counts[s]));
                design.source_revisions.push_back(++source_revision_);
            }
        }
        forget_radiations_but(request.sources);
        return design;
    }

    // how many paths each source of `request` is heard along: the scene's budget, by energy, within the audio thread's
    // time when the request gives it
    static std::vector<std::size_t> allocate(const SceneDesigner& designer, const SceneRequest& request)
    {
        if (!request.time)
            return designer.allocate(request.sources, request.listener, request.path_budget);
        if (request.time->costs.sample_rate != request.sample_rate)
            throw std::invalid_argument("the machine's costs were measured at another sample rate");
        const TimeBudget time(*request.time);
        return designer.allocate(request.sources, request.listener, request.path_budget,
                                 [&](const std::vector<std::size_t>& counts, std::size_t s) {
                                     return time.affords(counts, s);
                                 });
    }

    // source `s` of `request` in `last`, the request before: the one at the same place (or index, without places)
    static std::optional<std::size_t> earlier(const SceneRequest& request, const SceneRequest& last, std::size_t s)
    {
        if (request.places.empty() != last.places.empty())
            return std::nullopt;
        if (request.places.empty())
            return s < last.sources.size() ? std::optional<std::size_t>(s) : std::nullopt;
        for (std::size_t b = 0; b < last.places.size() && b < last.sources.size(); ++b)
            if (last.places[b] == request.places[s])
                return b;
        return std::nullopt;
    }

    // two requests whose room's design is the same
    static bool same_room(const SceneRequest& a, const SceneRequest& b)
    {
        return a.room == b.room && a.air == b.air && a.head == b.head && a.sample_rate == b.sample_rate;
    }

private:
    void design_room(const SceneRequest& request)
    {
        designer_.reset(); // it holds the head
        if (head_ == nullptr || request.head != loaded_head_ || request.sample_rate != loaded_rate_)
        {
            head_.reset();
            const auto file = heads_.at(request.head, request.sample_rate);
            if (!file)
                throw std::invalid_argument("no measured head for this sample rate");
            head_ = std::make_unique<HrirSet>(SofaReader::load(*file));
            loaded_head_ = request.head;
            loaded_rate_ = request.sample_rate;
        }
        designer_ = std::make_unique<SceneDesigner>(*head_, request.room, request.air, request.sample_rate);
        designed_ = request;
        ++room_revision_;
    }

    const TailSendDesign::Gains& radiated(const std::shared_ptr<const Directivity>& directivity)
    {
        const auto known = std::ranges::find(radiations_, directivity, &Radiation::directivity);
        if (known != radiations_.end())
            return known->radiated;
        radiations_.push_back({directivity, designer_->radiated(*directivity)});
        return radiations_.back().radiated;
    }

    // the radiations of directivities no source holds any more
    void forget_radiations_but(const std::vector<SourcePlacement>& sources)
    {
        std::erase_if(radiations_, [&](const Radiation& radiation) {
            return std::ranges::none_of(
                sources, [&](const SourcePlacement& p) { return p.directivity == radiation.directivity; });
        });
    }

    struct Radiation
    {
        std::shared_ptr<const Directivity> directivity;
        TailSendDesign::Gains radiated;
    };

    HeadFiles heads_;
    std::unique_ptr<HrirSet> head_;
    ListenerHead loaded_head_ = ListenerHead::kemar; // the head held, at this rate
    double loaded_rate_ = 0.0;
    std::unique_ptr<SceneDesigner> designer_;
    SceneRequest designed_; // the request the designer was made for
    std::vector<Radiation> radiations_;
    // the last revisions given: the room the designer holds, and the sources (never 0: 0 is a design never set)
    std::uint64_t room_revision_ = 0, source_revision_ = 0;
};
} // namespace grms
