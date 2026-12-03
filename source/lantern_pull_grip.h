// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
namespace bvr {
// Native pull_1 starting grip, observed with original Steam scripts.
// Metres, hand mesh/physical root -> normalized ring bone frame.
// Evidence: audit/lantern-native-grip-original-start-analysis.json and the
// two lantern-native-start-grip rendered resource reports. This is a pose
// reference, not proof of acquisition or controller ergonomics.
inline constexpr Matrix lanternPullGrip={{
    -.314254725f,-.929824112f,-.191496969f,-.142732962f,
     .428997942f, .040855693f,-.902381061f, .020838942f,
     .846879409f,-.365729318f, .386053535f,-.028036716f,
     0,0,0,1}};
// Skin bounds in normalized ring-local metres, not the bone origin.
// Evidence: audit/lantern-ring-skin-geometry.json (429 fully weighted vertices).
inline constexpr Vec3 lanternRingCenter{0,-.01236222f,0};
inline bool lanternPullRingPose(const Matrix& physicalRoot,Matrix& ring) {
    if(!rigidMatrix(physicalRoot))return false;
    ring=multiply(physicalRoot,lanternPullGrip);return rigidMatrix(ring);
}
}
#include "hand_pose_transfer.h"
namespace bvr {
// Batch D-b: the pulling hand may be the left one (lantern in the right hand).
inline bool lanternPullRingPoseForHand(unsigned side,const Matrix& physicalRoot,Matrix& ring) {
    if(side>1||!rigidMatrix(physicalRoot))return false;
    Matrix grip;if(!transferLateralItemFrame(1,side,lanternPullGrip,grip))return false;
    ring=multiply(physicalRoot,grip);return rigidMatrix(ring);
}
// R23: Henri pulling the cord while his right hand holds the revolver
// (player_magnetlampe_chargeup_gun_pull_1_rarm with magnetlampe_chargeup_gun_pull_1,
// PlayerState_UsingLantern bHoldingGun), pull start (sample 0). Same frames
// and units as lanternPullGrip. Evidence: audit/lantern-native-gun-grip-run.txt,
// audit/lantern-native-gun-grip-start-analysis.json (17 samples agree with the
// exported finger curves; basis error 1e-6, finger centres < 0.01 mm).
inline constexpr Matrix lanternGunPullGrip={{
    -.114036917f,-.960092437f,-.255378334f,-.156268063f,
    -.629470485f,-.129046514f, .766233584f,-.006535272f,
    -.768610753f, .248132040f,-.589633786f, .016180797f,
     0,0,0,1}};
inline bool lanternItemPullRingPoseForHand(unsigned side,bool gun,const Matrix& physicalRoot,Matrix& ring) {
    if(side>1||!rigidMatrix(physicalRoot))return false;
    Matrix grip;if(!transferLateralItemFrame(1,side,gun?lanternGunPullGrip:lanternPullGrip,grip))return false;
    ring=multiply(physicalRoot,grip);return rigidMatrix(ring);
}
}
