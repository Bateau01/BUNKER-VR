// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
namespace bvr {
// A synchronous snapshot only. Keys are borrowed native identities, not leases.
// The native reader must prove current world/owner membership on every read.
struct HeldGraphBody {uintptr_t world=0,owner=0;float mass=0;unsigned joints=0;};
struct HeldGraphJoint {uintptr_t identity=0,parent=0,child=0;};
struct HeldGraph {
    uintptr_t dynamic[128]{};
    unsigned count=0,staticAnchors=0,joints=0;
    float mass=0;
};
// S26T: capture the complete connected set before changing any body flags.
// Static bodies terminate traversal; they must never gain dynamic ownership.
template<class ReadBody,class ReadJoint>
bool captureHeldGraph(uintptr_t seed,uintptr_t world,uintptr_t owner,
                      ReadBody&& readBody,ReadJoint&& readJoint,HeldGraph& out) {
    out={};if(!seed||!world||!owner)return false;
    uintptr_t pending[128]{seed};unsigned discovered=1;
    HeldGraphJoint edges[256]{};unsigned edgeCount=0;
    unsigned endpointSeen[256]{};
    uintptr_t fixedBodies[128]{};unsigned fixedCount=0;
    HeldGraph result;double mass=0;
    for(unsigned cursor=0;cursor<discovered;++cursor) {
        const auto body=pending[cursor];HeldGraphBody info;
        if(!readBody(body,info)||info.world!=world||!std::isfinite(info.mass)||info.mass<0||
           info.joints>128||(info.owner&&info.owner!=owner))return false;
        if(info.mass<=.001f) {
            if(!cursor)return false;
            fixedBodies[fixedCount++]=body;++result.staticAnchors;continue;
        }
        if(info.owner!=owner)return false;
        result.dynamic[result.count++]=body;mass+=info.mass;
        if(mass>std::numeric_limits<float>::max())return false;
        for(unsigned i=0;i<info.joints;++i) {
            HeldGraphJoint edge;
            if(!readJoint(body,i,edge)||!edge.identity||
               (edge.parent!=body&&edge.child!=body)||edge.parent==edge.child)return false;
            bool known=false;unsigned edgeIndex=edgeCount;
            for(unsigned j=0;j<edgeCount;++j)if(edges[j].identity==edge.identity) {
                if(edges[j].parent!=edge.parent||edges[j].child!=edge.child)return false;
                known=true;edgeIndex=j;break;
            }
            if(!known) {
                if(edgeCount==256)return false;
                edges[edgeCount++]=edge;
            }
            const unsigned endpointBit=edge.parent==body?1u:2u;
            if(endpointSeen[edgeIndex]&endpointBit)return false;
            endpointSeen[edgeIndex]|=endpointBit;
            const auto other=edge.parent==body?edge.child:edge.parent;
            // A null endpoint denotes a fixed world anchor, counted once/joint.
            if(!other){if(!known)++result.staticAnchors;continue;}
            bool seen=false;for(unsigned j=0;j<discovered;++j)if(pending[j]==other){seen=true;break;}
            if(!seen){if(discovered==128)return false;pending[discovered++]=other;}
        }
    }
    // Each discovered joint must appear exactly once in BOTH endpoint lists,
    // including static endpoints where traversal stops. A stale one-sided link
    // must not give us permission to change a disconnected body's flags.
    // Dynamic endpoint lists were already read once during traversal. Read
    // each static boundary once after all expected links have been discovered;
    // never rescan a hub's entire native list separately for every joint.
    for(unsigned f=0;f<fixedCount;++f) {
        const auto endpoint=fixedBodies[f];HeldGraphBody info;
        if(!readBody(endpoint,info)||info.world!=world||info.joints>128||
           !std::isfinite(info.mass)||info.mass<0||info.mass>.001f||
           (info.owner&&info.owner!=owner))return false;
        for(unsigned j=0;j<info.joints;++j) {
            HeldGraphJoint candidate;
            if(!readJoint(endpoint,j,candidate)||!candidate.identity||candidate.parent==candidate.child||
               (candidate.parent!=endpoint&&candidate.child!=endpoint))return false;
            for(unsigned e=0;e<edgeCount;++e)if(candidate.identity==edges[e].identity) {
                if(candidate.parent!=edges[e].parent||candidate.child!=edges[e].child)return false;
                const unsigned bit=candidate.parent==endpoint?1u:2u;
                if(endpointSeen[e]&bit)return false;
                endpointSeen[e]|=bit;break;
            }
        }
    }
    for(unsigned e=0;e<edgeCount;++e)
        if(endpointSeen[e]!=((edges[e].parent?1u:0u)|(edges[e].child?2u:0u)))return false;
    result.mass=static_cast<float>(mass);result.joints=edgeCount;out=result;return true;
}
}
