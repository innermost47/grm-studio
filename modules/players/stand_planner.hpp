// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One player's stand: which of their limbs (models/limb.hpp) meet what each of their instruments asks of them
// (models/limb_demand.hpp). A limb held by one instrument (a shaker shaken, lips on a didjeridoo, a foot on a pedal)
// plays nothing else; a limb that strikes can strike several instruments in turn (the travel between them is the
// player's: modules/players/hand_travel.hpp). The held limbs are chosen first, each demand on the side it prefers
// (its strong side or its weak one, by the player's handedness), and chosen again until every demand that strikes
// keeps the limbs it needs; each demand that strikes then takes all the limbs it may of those left, the strong side
// first. A demand a support takes (a didjeridoo on its stand) asks for no limb. The instruments join the stand in
// their order: the first that cannot join the ones before it is refused, with the demand no limb was left for.
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "models/hand.hpp"
#include "models/limb.hpp"
#include "models/limb_set.hpp"
#include "models/stand_entry.hpp"
#include "models/stand_plan.hpp"

namespace grms
{
class StandPlanner
{
public:
    static StandPlan plan(const std::vector<StandEntry>& stand, Handedness handedness)
    {
        StandPlan plan;
        for (std::size_t joined = 1; joined <= stand.size(); ++joined)
        {
            std::optional<StandPlan::Refusal> failing;
            Search search{stand, joined, handedness, plan, failing};
            if (!search.run())
            {
                const std::size_t refused = joined - 1;
                plan.limbs.clear();
                plan.refused = {refused, why(stand, refused, failing)};
                return plan;
            }
        }
        return plan;
    }

private:
    // the demand of the instrument refused that left no limb: the one that failed, or the one it holds that takes the
    // limbs another instrument's demand failed for
    static std::size_t why(const std::vector<StandEntry>& stand, std::size_t refused,
                           const std::optional<StandPlan::Refusal>& failing)
    {
        if (!failing)
            return 0;
        if (failing->instrument == refused)
            return failing->demand;
        const LimbSet wanted = stand[failing->instrument].kind->demands[failing->demand].limbs;
        const InstrumentKind& kind = *stand[refused].kind;
        for (std::size_t d = 0; d < kind.demand_count; ++d)
            if (kind.demands[d].use == LimbUse::holds && !(stand[refused].supported && kind.demands[d].supportable) &&
                kind.demands[d].limbs.without(wanted) != kind.demands[d].limbs) // they share a limb
                return d;
        return 0;
    }

    // the limbs in the order a demand takes them: the side it prefers first, the hands, then the feet
    static std::vector<Limb> ordered(LimbSet limbs, Side prefers, Handedness handedness)
    {
        const bool right_first = (handedness == Handedness::right_handed) == (prefers == Side::strong);
        const std::array<Limb, LIMB_COUNT> order =
            right_first ? std::array<Limb, LIMB_COUNT>{Limb::right_hand, Limb::left_hand, Limb::right_foot,
                                                       Limb::left_foot, Limb::mouth, Limb::voice}
                        : std::array<Limb, LIMB_COUNT>{Limb::left_hand, Limb::right_hand, Limb::left_foot,
                                                       Limb::right_foot, Limb::mouth, Limb::voice};
        std::vector<Limb> taken;
        for (const Limb limb : order)
            if (limbs.has(limb))
                taken.push_back(limb);
        return taken;
    }

    // one try at the first `joined` instruments of a stand
    struct Search
    {
        const std::vector<StandEntry>& stand;
        std::size_t joined;
        Handedness handedness;
        StandPlan& plan;
        std::optional<StandPlan::Refusal>& failing;
        std::vector<std::vector<LimbSet>> limbs{};
        std::vector<StandPlan::Refusal> holds{}; // the demands that must hold limbs

        bool run()
        {
            limbs.assign(joined, {});
            for (std::size_t i = 0; i < joined; ++i)
            {
                limbs[i].assign(stand[i].kind->demand_count, {});
                for (std::size_t d = 0; d < stand[i].kind->demand_count; ++d)
                    if (asks(i, d) && demand(i, d).use == LimbUse::holds && demand(i, d).least > 0)
                        holds.push_back({i, d});
            }
            return hold(0, {});
        }

        const LimbDemand& demand(std::size_t i, std::size_t d) const { return stand[i].kind->demands[d]; }

        // whether a demand asks for limbs (none: its support takes it)
        bool asks(std::size_t i, std::size_t d) const { return !(stand[i].supported && demand(i, d).supportable); }

        // the held demands from `next` on, given the limbs `held` already
        bool hold(std::size_t next, LimbSet held)
        {
            if (next == holds.size())
                return strike(held);
            const auto [i, d] = holds[next];
            const LimbDemand& asked = demand(i, d);
            const std::vector<Limb> free = ordered(asked.limbs.without(held), asked.prefers, handedness);
            if (static_cast<int>(free.size()) < asked.least)
            {
                failing = StandPlan::Refusal{i, d};
                return false;
            }
            return choose(free, 0, asked.least, {}, [&](LimbSet chosen) {
                limbs[i][d] = chosen;
                return hold(next + 1, held.joined(chosen));
            });
        }

        // the held demands met: the optional ones take what is left, then each demand that strikes
        bool strike(LimbSet held)
        {
            for (std::size_t i = 0; i < joined; ++i)
                for (std::size_t d = 0; d < stand[i].kind->demand_count; ++d)
                    if (asks(i, d) && demand(i, d).use == LimbUse::holds && demand(i, d).least == 0)
                        held = held.joined(limbs[i][d] = take(demand(i, d), held));
            for (std::size_t i = 0; i < joined; ++i)
                for (std::size_t d = 0; d < stand[i].kind->demand_count; ++d)
                    if (asks(i, d) && demand(i, d).use == LimbUse::strikes)
                    {
                        limbs[i][d] = take(demand(i, d), held);
                        if (limbs[i][d].count() < demand(i, d).least)
                        {
                            failing = StandPlan::Refusal{i, d};
                            return false;
                        }
                    }
            plan.limbs = limbs;
            return true;
        }

        // as many limbs as `asked` may take of those not held, in its order
        LimbSet take(const LimbDemand& asked, LimbSet held) const
        {
            LimbSet taken;
            for (const Limb limb : ordered(asked.limbs.without(held), asked.prefers, handedness))
                if (taken.count() < asked.most)
                    taken = taken.with(limb);
            return taken;
        }

        // each way of choosing `count` of `free` from `from` on (in their order), until `next` accepts one
        template <class Next>
        static bool choose(const std::vector<Limb>& free, std::size_t from, int count, LimbSet chosen, const Next& next)
        {
            if (count == 0)
                return next(chosen);
            for (std::size_t k = from; k < free.size(); ++k)
                if (choose(free, k + 1, count - 1, chosen.with(free[k]), next))
                    return true;
            return false;
        }
    };
};
} // namespace grms
