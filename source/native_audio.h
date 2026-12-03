// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "vr_math.h"
namespace bvr {
bool prepareNativeAudio(uintptr_t base,LogFunction log);
bool configureNativeAudio(unsigned mode);
unsigned nativeAudioMode();
bool nativeAudioHeadActive();
void reportNativeAudio();
void beginNativeAudioFrame();
void finishNativeAudioFrame(bool success,uint64_t epoch,uint64_t generation);
void clearNativeAudioHead();
void publishNativeAudioHead(const Matrix& pose,uint64_t epoch,uint64_t world,uint64_t generation);
}
