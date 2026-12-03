// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

namespace bvr::ammo {
// Value-only identities. Addresses are lookup keys, never evidence that an
// engine object is alive. The native owner adapter must validate every field
// before publishing, and retire the record BEFORE native replacement/listeners.
struct WorldKey {
    uint64_t epoch{}, serial{};
    uintptr_t logical{}, physics{}, native{};
    bool valid() const { return epoch && serial && logical && physics && native; }
    bool operator==(const WorldKey& b) const {
        return epoch == b.epoch && serial == b.serial && logical == b.logical &&
            physics == b.physics && native == b.native;
    }
};

enum class Resource : uint8_t { Pending, SavedLive, DebitedLive, NativeSpent, WeaponLive };
struct MetricReceipt {
    uint64_t factory{}, clone{};
    float original{}, corrected{};
    // Exact c214 compound-derived padding contract; not an arbitrary radius
    // adjustment. Receipts are minted by the verified fresh native adapter.
    bool valid() const {
        return factory && clone && std::isfinite(original) &&
            std::isfinite(corrected) && corrected > 0 &&
            std::fabs(double(original) - corrected - .125) <= 2e-7;
    }
};

struct Lease {
    static constexpr unsigned maxChildren = 16;
    WorldKey world{};
    EntityIdentity owner{}, body{};
    uintptr_t ownerWrapper{}, bodyWrapper{}, rawBody{}, root{};
    std::array<uintptr_t, maxChildren> children{};
    unsigned childCount{}, profile{}; // 0/1 revolver live/spent; 2/3 shotgun
    std::array<uint8_t, 32> provenance{}; // verified generated hull manifest
    MetricReceipt metric{};
    Resource resource{Resource::Pending};
    uint64_t resourceRevision{};
    bool hasChild(uintptr_t child) const {
        if (!child) return false;
        for (unsigned i = 0; i < childCount; ++i) if (children[i] == child) return true;
        return false;
    }
    bool eligible() const {
        return (profile & 1) ? resource == Resource::NativeSpent :
            resource == Resource::SavedLive || resource == Resource::DebitedLive || resource == Resource::WeaponLive;
    }
    bool valid() const {
        if (!world.valid() || owner.isInvalid() || body.isInvalid() ||
            !ownerWrapper || !bodyWrapper || !rawBody || !root || profile > 3 ||
            !childCount || childCount > maxChildren || !metric.valid() || !resourceRevision)
            return false;
        bool digest = false;
        for (auto byte : provenance) digest = digest || byte;
        if (!digest) return false;
        for (unsigned i = 0; i < childCount; ++i) {
            if (!children[i]) return false;
            for (unsigned j = 0; j < i; ++j) if (children[i] == children[j]) return false;
        }
        if (resource == Resource::Pending) return true;
        return eligible();
    }
};

struct Handle {
    uint64_t serial{};
    WorldKey world{};
    EntityIdentity owner{}, body{};
    uintptr_t ownerWrapper{}, bodyWrapper{}, rawBody{}, root{};
    explicit operator bool() const { return serial != 0; }
};
enum class Result { Accepted, Existing, Busy, Invalid, Conflict, Full, Stale };

// Only the owner thread publishes/starts/ends actual synchronous NewtonUpdate.
// Workers acquire Read scopes during that update. No memory allocation, engine
// access, cached-pointer validation, mutex wait, or worker-side publication.
// End refuses active readers; native integration must join its workers before
// ending. A returned Lease pointer is valid only while its Read remains alive.
template<unsigned Capacity = 128> class Leases {
    static_assert(Capacity > 0);
    static constexpr uint64_t editing = uint64_t(1) << 63;
    static constexpr uint64_t updating = uint64_t(1) << 62;
    static constexpr uint64_t readers = updating - 1;
    struct Slot { Lease lease{}; uint64_t serial{}; };
    std::array<Slot, Capacity> slots{};
    std::atomic<uint64_t> access{0};
    uint64_t nextSerial{1}, updateSerial{}, nextUpdate{1};
    WorldKey current{};
    float delta{};

    bool edit() {
        uint64_t idle = 0;
        return access.compare_exchange_strong(idle, editing, std::memory_order_acq_rel);
    }
    struct Edit {
        Leases& owner;
        ~Edit() { owner.access.store(0, std::memory_order_release); }
    };
    static Handle handle(const Slot& slot) {
        const auto& x = slot.lease;
        return {slot.serial, x.world, x.owner, x.body, x.ownerWrapper,
            x.bodyWrapper, x.rawBody, x.root};
    }
    static bool matches(const Slot& slot, const Handle& h) {
        const auto& x = slot.lease;
        return slot.serial && slot.serial == h.serial && x.world == h.world &&
            x.owner == h.owner && x.body == h.body && x.ownerWrapper == h.ownerWrapper &&
            x.bodyWrapper == h.bodyWrapper && x.rawBody == h.rawBody && x.root == h.root;
    }
    static bool sameSource(const Lease& a, const Lease& b) {
        return a.world == b.world && a.owner == b.owner && a.body == b.body &&
            a.ownerWrapper == b.ownerWrapper && a.bodyWrapper == b.bodyWrapper &&
            a.rawBody == b.rawBody && a.root == b.root && a.children == b.children &&
            a.childCount == b.childCount && a.profile == b.profile &&
            a.provenance == b.provenance && a.metric.factory == b.metric.factory &&
            a.metric.clone == b.metric.clone && a.metric.original == b.metric.original &&
            a.metric.corrected == b.metric.corrected;
    }
public:
    Leases() = default;
    Leases(const Leases&) = delete;
    Leases& operator=(const Leases&) = delete;
    Result publish(const Lease& lease, Handle& out) {
        out = {};
        if (!lease.valid()) return Result::Invalid;
        if (!edit()) return Result::Busy;
        Edit unlock{*this};
        Slot* empty = nullptr;
        for (auto& s : slots) {
            if (!s.serial) { if (!empty) empty = &s; continue; }
            if (sameSource(s.lease, lease)) {
                if (s.lease.resource != lease.resource || s.lease.resourceRevision != lease.resourceRevision)
                    return Result::Conflict; // explicit resource commit, never incidental republish
                out = handle(s); return Result::Existing;
            }
            const auto& x = s.lease;
            // Raw native identities must not alias even if a caller supplies a
            // different world serial. A legitimate reuse needs prior retirement.
            if (x.rawBody == lease.rawBody || x.bodyWrapper == lease.bodyWrapper ||
                x.ownerWrapper == lease.ownerWrapper || x.root == lease.root ||
                (x.world == lease.world && (x.owner == lease.owner || x.body == lease.body)))
                return Result::Conflict;
        }
        if (!empty) return Result::Full;
        if (!nextSerial) return Result::Full; // monotonic identity never wraps to an old handle
        empty->lease = lease; empty->serial = nextSerial++;
        out = handle(*empty); return Result::Accepted;
    }
    Result commit(const Handle& h, uint64_t expectedRevision, Resource to, uint64_t revision) {
        if (!h || !expectedRevision || revision <= expectedRevision) return Result::Invalid;
        if (!edit()) return Result::Busy;
        Edit unlock{*this};
        for (auto& s : slots) if (matches(s, h)) {
            if (s.lease.resourceRevision != expectedRevision) return Result::Stale;
            // Authorization comes from the native resource owner, not the
            // collider factory. No transition back to Pending or live/spent conversion.
            if (s.lease.resource != Resource::Pending || to == Resource::Pending)
                return Result::Invalid;
            auto candidate = s.lease; candidate.resource = to; candidate.resourceRevision = revision;
            if (!candidate.valid()) return Result::Invalid;
            s.lease = candidate; return Result::Accepted;
        }
        return Result::Stale;
    }
    Result retire(const Handle& h) {
        if (!h) return Result::Invalid;
        if (!edit()) return Result::Busy;
        Edit unlock{*this};
        for (auto& s : slots) if (matches(s, h)) { s = {}; return Result::Accepted; }
        return Result::Stale;
    }
    Result retireWorld(const WorldKey& world) {
        if (!world.valid()) return Result::Invalid;
        if (!edit()) return Result::Busy;
        Edit unlock{*this};
        bool found = false;
        for (auto& s : slots) if (s.serial && s.lease.world == world) { s = {}; found = true; }
        return found ? Result::Accepted : Result::Stale;
    }
    uint64_t beginUpdate(const WorldKey& world, float dt) {
        if (!world.valid() || !std::isfinite(dt) || dt <= 0 || dt > .016666668f || !edit()) return 0;
        if (!nextUpdate) { access.store(0, std::memory_order_release); return 0; }
        current = world; delta = dt; updateSerial = nextUpdate++;
        access.store(updating, std::memory_order_release); return updateSerial;
    }
    bool endUpdate(uint64_t serial) {
        // current/updateSerial are owner-only outside successful Read acquisition.
        if (!serial || serial != updateSerial) return false;
        uint64_t alone = updating;
        return access.compare_exchange_strong(alone, 0, std::memory_order_acq_rel);
    }

    struct Pair {
        const Lease* floating{};
        const Lease* reference{};
        // Deterministic native reference preference; never swap native pair
        // geometry/normal roles just to make a correction apply.
        const Lease* primary() const { return reference ? reference : floating; }
        unsigned primaryRole() const { return reference ? 1 : floating ? 0 : 2; }
    };
    class Read {
        Leases* owner{};
    public:
        explicit Read(Leases& registry, uint64_t expectedUpdate) {
            auto state = registry.access.load(std::memory_order_acquire);
            while ((state & ~readers) == updating && (state & readers) != readers) {
                if (registry.access.compare_exchange_weak(state, state + 1, std::memory_order_acq_rel)) {
                    // The writer cannot change the update view while this
                    // reader is counted, including failed serial acquisition.
                    if (expectedUpdate && registry.updateSerial == expectedUpdate) owner = &registry;
                    else registry.access.fetch_sub(1, std::memory_order_release);
                    return;
                }
            }
        }
        Read(const Read&) = delete;
        Read& operator=(const Read&) = delete;
        Read(Read&&) = delete;
        ~Read() { if (owner) owner->access.fetch_sub(1, std::memory_order_release); }
        explicit operator bool() const { return owner != nullptr; }
        float timestep() const { return owner ? owner->delta : 0; }
        const Lease* body(uintptr_t raw, uintptr_t root) const {
            if (!owner || !raw || !root) return nullptr;
            for (const auto& s : owner->slots) if (s.serial && s.lease.world == owner->current &&
                s.lease.rawBody == raw && s.lease.root == root && s.lease.eligible()) return &s.lease;
            return nullptr;
        }
        const Lease* child(uintptr_t raw, uintptr_t root, uintptr_t collision) const {
            const auto* x = body(raw, root); return x && x->hasChild(collision) ? x : nullptr;
        }
        Pair pair(uintptr_t body0, uintptr_t root0, uintptr_t child0,
                  uintptr_t body1, uintptr_t root1, uintptr_t child1) const {
            if (!body0 || !body1 || body0 == body1) return {};
            return {child(body0, root0, child0), child(body1, root1, child1)};
        }
    };
};
}
