// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_ammo_leases.h"
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace bvr::ammo {
// Value proof for the c214 native231d0 divide. The adapter supplies CURRENT
// actual-call predictions in native dynamic-body order (sentinel excluded).
// Squares must come from native Dot(v,v) AFTER the caller-local angular metric
// hook. Recomputing another body's physical velocity is not equivalent.
// This class never dereferences keys or authenticates an engine pointer.
struct BudgetPrediction {
    uintptr_t body{}, root{};
    uint64_t update{}, context{}, budget{};
    float square{};
    MetricReceipt metric{};
    uintptr_t enrolledRoot{};
    // angularAdmitted records the body's100marker for diagnostics. Native
    // continuous-island permission is separate; the winner need not own it.
    bool eligible{}, ccd{}, angularAdmitted{};
};
struct BudgetInput {
    uint64_t update{}, context{}, budget{};
    const uintptr_t* members{};
    unsigned count{};
    float duration{}, square{}, radius{}, factor{};
    int nativeCount{};
    bool continuous{}; // verified current island descriptor+0x10bit2
};
enum class BudgetReason {
    Correct, NoOverflow, Invalid, MissingPrediction, WrongFrame, WrongMember,
    ForeignWinner, UnsupportedOwner, WrongRadius, WrongNativeCount, OriginalOverflow
};
struct BudgetDecision {
    BudgetReason reason{BudgetReason::Invalid};
    unsigned winner{};
    uintptr_t body{};
    int originalCount{};
    bool correct() const { return reason == BudgetReason::Correct; }
};
inline int nativeBudgetCount(float square, float factor, float duration, float radius) {
    if (!std::isfinite(square) || square < 0 || !std::isfinite(factor) || factor >= 0 ||
        factor < -8 || !std::isfinite(duration) || duration <= 0 || duration > .016666668f ||
        !std::isfinite(radius) || radius <= 0) return 0;
    // Exact native scalar operation order; compile without fast-math/fusion.
    const float root = std::sqrt(square);
    const float scaled = root * factor;
    const float motion = scaled * duration;
    const float quotient = motion / radius;
    if (!std::isfinite(quotient) || quotient > 0 || quotient < -1000000) return 0;
    return 1 - static_cast<int>(quotient);
}
inline BudgetDecision proveBudget(const BudgetInput& in, const BudgetPrediction* predictions, unsigned count) {
    BudgetDecision result{};
    if (!in.update || !in.context || !in.budget || !in.members || !predictions ||
        !in.count || in.count > 63 || count != in.count) {
        result.reason = BudgetReason::MissingPrediction; return result;
    }
    if (in.nativeCount <= 8) { result.reason = BudgetReason::NoOverflow; return result; }
    float maximum = 0;
    bool winner = false;
    for (unsigned i = 0; i < count; ++i) {
        const auto& p = predictions[i];
        if (p.update != in.update || p.context != in.context || p.budget != in.budget) {
            result.reason = BudgetReason::WrongFrame; return result;
        }
        if (!p.body || p.body != in.members[i]) { result.reason = BudgetReason::WrongMember; return result; }
        for (unsigned j = 0; j < i; ++j) if (p.body == predictions[j].body) {
            result.reason = BudgetReason::WrongMember; return result;
        }
        if (!std::isfinite(p.square) || p.square < 0) return result;
        // Native22ff0 stores THIS winner's radius. It does not calculate a
        // global minimum. Equal speeds keep the first body in native order.
        if (maximum < p.square) { maximum = p.square; result.winner = i; winner = true; }
    }
    if (!winner || maximum != in.square || maximum <= 0) return result;
    const auto& selected = predictions[result.winner]; result.body = selected.body;
    if (!selected.eligible) { result.reason = BudgetReason::ForeignWinner; return result; }
    if (!in.continuous || !selected.ccd || !selected.metric.valid() ||
        !selected.root || selected.root != selected.enrolledRoot) {
        result.reason = BudgetReason::UnsupportedOwner; return result;
    }
    if (in.radius != selected.metric.corrected) { result.reason = BudgetReason::WrongRadius; return result; }
    if (nativeBudgetCount(in.square, in.factor, in.duration, in.radius) != in.nativeCount) {
        result.reason = BudgetReason::WrongNativeCount; return result;
    }
    result.originalCount = nativeBudgetCount(in.square, in.factor, in.duration, selected.metric.original);
    if (result.originalCount < 1 || result.originalCount > 8) {
        result.reason = BudgetReason::OriginalOverflow; return result;
    }
    result.reason = BudgetReason::Correct; return result;
}
}
