// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bunker_edition.h"
#include "target_profile.generated.h"

namespace bvr::renderRva {
// Fixed at compile time after selecting the hash-verified retail image.
inline constexpr auto edition=bunkerEdition(targetSha256);
static_assert(edition!=BunkerEdition::unknown,"Unknown Bunker renderer");
inline constexpr uintptr_t cameraView=retailAddress(edition,0x3cd430,0x3c5dd0);
inline constexpr uintptr_t cameraProjection=retailAddress(edition,0x3cd2f0,0x3c5c90);
inline constexpr uintptr_t cameraFrustum=retailAddress(edition,0x3cd100,0x3c5aa0);
inline constexpr uintptr_t cameraExtendedFrustum=retailAddress(edition,0x3ccae0,0x3c5480);
inline constexpr uintptr_t resize=retailAddress(edition,0x348ae0,0x343fb0);
inline constexpr uintptr_t deferredVtable=retailAddress(edition,0x858f48,0x83eef8);
inline constexpr uintptr_t ambientClock=retailAddress(edition,0x9948ec,0x95d4ac);
inline constexpr uintptr_t ambientEnabled=retailAddress(edition,0x993c48,0x95c808);
inline constexpr uintptr_t sceneRender=retailAddress(edition,0x42c900,0x424b20);
inline constexpr uintptr_t sceneViewport=retailAddress(edition,0x42cca0,0x424ec0);
inline constexpr uintptr_t gameRoot=retailAddress(edition,0x9928f8,0x95b4b8);
inline constexpr uintptr_t guiRoot=retailAddress(edition,0x9a6d00,0x96f8c0);
inline constexpr uintptr_t findGuiSet=retailAddress(edition,0x3b0fb0,0x3a9d70);
inline constexpr uintptr_t createGuiSet=retailAddress(edition,0x3ad390,0x3a6150);
inline constexpr uintptr_t attachGuiSet=retailAddress(edition,0x3cf8c0,0x3c8260);
inline constexpr uintptr_t drawFont=retailAddress(edition,0x33f690,0x33afe0);
inline constexpr uintptr_t drawGraphic=retailAddress(edition,0x6cae80,0x6c0b90);
inline constexpr uintptr_t sceneGui=retailAddress(edition,0x42ca80,0x424ca0);
inline constexpr uintptr_t drawGuiSet=retailAddress(edition,0x341a60,0x33d3b0);
inline constexpr uintptr_t drawGuiObjects=retailAddress(edition,0x341fc0,0x33d910);
inline constexpr uintptr_t copyBack=retailAddress(edition,0x42b9a0,0x423bc0);
inline constexpr uintptr_t drawSubtitles=retailAddress(edition,0x2e5a50,0x2e2180);
inline constexpr uintptr_t wrapVoice=retailAddress(edition,0x2ebd70,0x2e87c0);
}
