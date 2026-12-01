# Amnesia: The Bunker VR Mod

A native full-VR conversion mod for Amnesia: The Bunker, created using its existing HPL3.5 engine. Includes 6DOF Motion controls, manual/physical interactions, native VR settings, and stereoscopic rendering.

<img width="1734" height="907" alt="Bunker VR default controls" src="https://github.com/user-attachments/assets/86d620e5-debe-418e-9919-e57dd4f1745e" />

<img width="1024" height="1536" alt="Bunker VR storage and gestures" src="https://github.com/user-attachments/assets/c9b398fe-b25d-4965-9f07-37b981ecb837" />

# Features and validation status

This inventory describes included implementation, not a claim that every interaction or hardware combination has passed physical testing.

## Rendering and presentation

- OpenXR stereoscopic rendering with runtime-provided per-eye FOV and recommended image sizes.
- Tracked head rotation and translation, world-size control and recentering.
- Spatial subtitles and hints, subtitle distance, follow and width settings, and adjustable menu panel distance.
- Presentation routes for menus, loading, startup sequences, pause and death/retry.
- Cutscene view options: Full 3D, 3D with comfort, or 2D flatscreen. Full-motion death scenes can be watched in the headset or on a flat screen.
- Comfort controls for selected post effects, distortion, chromatic aberration, radial blur, vignette, camera shake, head bobbing, screen overlays, and more.
- Dynamic Foveated Rendering for performance improvement under heavy GPU loads.
- Texture Budget Boost increase to have textures load in quicker.
- Custom contextualised VR hints, including Alyx-style lessons that point at the object or controller button to use.

## Movement, body and input

- Smooth and snap turning; movement direction, movement hand, room movement and sprint options.
- Physical crouching (Standing physical), plus seated and standing button crouch modes.
- Body heading and holster tracking/recentering logic, with standing and seated holster presets and a placeable revolver holster.
- Native-styled VR SETTINGS menus, including button bindings, grip/trigger swap per hand, and slider settings.
- Left-handed mode, which mirrors the body zones and hints. The mod supports using both your left or right hand to manipulate objects, shoot, and use items.
- Analog grip/trigger finger animation, with additional tracked-finger paths gated by available hardware/runtime data.
- Optional hip tracker and eye-gaze integration. Eye gaze is not a replacement for the rendered headset FOV.
- Finger tracking for controllers that have finger tracking capabilities, like Valve Index Kunckles, Steam Frame controllers, etc.

## Physical interactions

- Physical hands with native collision queries and articulated contact handling.
- Loose-object grabbing, two-hand ownership handling and multi-body object support.
- Hinged/sliding doors, drawers, cabinet latches, wheels, valves, levers, door locks and other lock mechanisms.
- Locker and combination dials operated with your fingertips.
- Physical readables such as notes and dog tags, with authored interaction callbacks. A dog tag's code is recorded when you turn its back to face you.
- Manual key-item acquisition, use, storage, retrieval, insertion and removal, with story-specific script bridges and save/reload recovery.
- Guiding holograms for key items at the places they can be used.
- Authored-animation suppression and physical-hand visibility rules for story sequences, like ladders.
- Controller haptics whenever something is interactable, or as a reference to the shoulder stowing radius. Pulses vary in intensity depending on the interaction.
- Optional remote grabbing for loose objects (experimental).

## Weapons and equipment

Everything Henri does with his hands, you do with yours. Native noise, AI reactions and damage still apply.

- Revolver: open the cylinder with a flick of the wrist, tip out spent casings, load rounds one at a time from your left shoulder, and close it with a flick or by pushing it shut with your other hand. Includes a revolver spin.
- Shotgun: pump the slide, pull it halfway to check for a chambered shell, and load shells one at a time through the loading port. Racking a live shell ejects it, and it can be picked up again.
- Grenades and flares: pull the grenade's pin, or pull the flare to ignite it, then throw.
- Flashlight: pull the ripcord to charge it. The chest holster keeps the light on.
- Lighter, petrol bomb and torch: light the petrol bomb's cloth, poured fuel or a torch with the lighter.
- Fuel canister: remove the cap, then tilt it to pour onto the ground or into the generator. A part-poured canister keeps what is left.
- Bricks, gunfire and explosives break wooden doors and padlocks as they do natively.
- The revolver, shotgun, pocket watch and flashlight can't be dropped by accident.

## Body zones

| Zone | Contents |
|---|---|
| Right shoulder | Shotgun |
| Right hip | Revolver |
| Right chest | Pocket watch |
| Left chest | Flashlight |
| Left shoulder | Store a held item, take a revolver round or shotgun shell while reloading, take the lighter for a petrol bomb, or pull out your bag |

## Inventory, crafting and healing

- Bag: reach over your left shoulder to pull out Henri's bag. The front of the bag shows your inventory. Take items out or store them with your other hand, by touch or with a laser.
- Storing: release a held item over your left shoulder to store it.
- Crafting: hold an item over a compatible item in the bag to craft it.
- Safe-room item box, and a journal button for your notes, photos and codes.
- Bandages: open the capsule, unroll the bandage and bring it to your body to heal.
- Medkit: open the kit, take out the bottle, uncork it and drink it.
- Gas mask: bring it to your face to put it on. Grip your face with a free hand to take it off.
- Keys, valve, dynamite, detonator, wrench and bolt cutters are used physically at their places in the world.

## Audio and dual mode

- VR audio setting with Off, Head tracked and Binaural modes. Binaural mode uses Steam Audio through the SOMA VR FMOD Ex adapter.
- The adapter retains Bunker's authored attenuation, occlusion, reverb and event handling. This is not a new geometry-based acoustic simulation of every room.
- Script bridges distinguish an active VR runtime from ordinary flatscreen gameplay. Launch Amnesia: The Bunker without the VR launcher for flatscreen; the modified scripts retain their non-VR paths.

## Download and install

Download the latest `BUNKER-VR-1.xx-xxxxx-Setup.exe` from this repository's **Releases** section. Each release also includes the update manifest (`BUNKER-VR-update.json`), which installed copies use to update automatically. Consider creating a backup of your existing Amnesia: The Bunker game folder. I tried to implement dual-mode functionality, but that hasn't been fully tested yet.

1. Download the latest release of Bunker VR in the "Releases" section.
2. Run the BUNKER-VR setup.exe file.
3. Ensure that the path to your Amnesia: The Bunker game directory, as well as the folder containing your user settings, are detected. Setup looks for Steam, Epic and GOG installations. If the setup isn't able to automatically detect those folders, you can manually search for them.
4. Press "Install / update / repair". If done correctly, you should receive a confirmation that the VR mod was successfully installed.
5. To launch Bunker VR, navigate to your Amnesia: The Bunker game directory, and run the "BunkerVR\Launch-Bunker-VR.cmd" file. It should run as an administrator. Ensure that your VR headset and controllers are connected, and SteamVR or VD is running using the OpenXR or VDXR runtime.

The same setup can update, repair or uninstall the mod.

## Compatibility and status

The Windows launcher selects native support for the verified Steam executable (`0ff4a67d332fe8490f69d3a8219bacef120195729a7fcd62b1399455256ae519`) or the identical Epic/GOG executable (`377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5`). Other engine layouts require a separate native port.

This mod was created using my existing hardware setup, which includes a Steam Frame, with an RTX 5080. OpenXR runtime discovery, eye projections and render dimensions are dynamic; that does not establish compatibility with every headset, runtime or controller. Eye gaze, finger tracking and tracker support depend on both hardware and runtime exposure.

## Repository layout

- `source/`: the native runtime and launcher C++ code, used by all three storefronts with the two executable profiles in `store-source/`.
- `scripts/game/`: the AngelScript sources. `scripts/tools/`: build, packaging and development tools.
- `launcher/`: launcher support files.
- `assets/` and `authoring/`: meshes, textures, sounds, animation data, the test map and Blender projects.
- `installer/`: the Windows setup source and artwork.
- `reference/`: the SOMA VR audio adapter source.
- `docs/`: build instructions, adaptation notes and native compiler receipts.

See [BUILD.md](docs/BUILD.md) for the verified native build.

## Reporting a problem

Describe the issue, map, object, steps to reproduce, headset/controllers, OpenXR runtime, refresh rate and build. Include whether it was a new game or an existing save. Additionally, please run "BunkerVR\Collect-Bunker-VR-Logs.cmd" in your game directory, and provide the folder that it generates.

## Credits and notices

Amnesia: The Bunker and its original scripts and assets are by Frictional Games. This is an unofficial mod. Steam Audio is by Valve; OpenXR is a Khronos standard. MinHook and SMAA notices are included.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). GPL3.0 Licensed.

# FAQ:

- Before reading this, ensure that you've reviewed your VR settings, as well as the button layout and body layout images shown on the GitHub page.

**Q: "My VR hands are stuck and won't come back!"**
A: Hold down your right thumbstick click for a second and it'll reset the position of your hands. This releases anything you're holding. This is shown on the "Button bindings" setting in your VR settings, under "CONTROLS".

**Q: "How do I use this item or mechanism?"**
A: Bring your VR hands and feel around it for a haptics vibration/pulse in your controller, once you feel that pulse, press grip. Alyx-style hints show you the first time, and when you have a key-item held, you can see a hologram of where that key-item can be used.

**Q: "My character isn't performing this [X] action!"**
A: You're probably missing something or haven't gone through a scripted sequence.

**Q: "I have limited space and I find interacting with things using my VR hands to be difficult."**
A: You can enable remote grabbing, found in your VR settings, under "GAMEPLAY" > "EQUIPMENT AND HOLSTERS". You can also choose a laser for selecting items in your bag there.

**Q: "[X] image effects are too jarring for me, how can I disable them?"**
A: In your VR settings, under "VIDEO", you have the option to selectively disable/enable various image effects, like disabling head bobbing, chromatic aberration, screen shake, distortions, etc, according to your preference.

**Q: "My holsters are too difficult to reach and feel out of place!" or "My VR camera/perspective doesn't seem to align with my view/character!"**
A: Recenter your view by pressing the dedicated VR controller bind for it. Normally, it's "Y", but for some controllers, that bind may be different. Check the button layout image on the GitHub, or view the "Button bindings" VR settings option, under "CONTROLS". You can also place your revolver holster and choose a standing or seated holster preset under "GAMEPLAY" > "EQUIPMENT AND HOLSTERS".

**Q: "My controller button layout isn't comfortable. How can I change it?"**
A: You can change your button layout in the "Button bindings" VR setting under "CONTROLS".

**Q: "The scale of objects look too large!" Or "The distance for subtitles/hints are too far/close!"**
A: You can change your world size, subtitle distance, and menu distance to be closer or further away in your VR settings, under "VIDEO". Each of them have their own dedicated settings.

**Q: "My game stutters a lot, despite having a high-end PC!"**
A: Bunker's HPL engine isn't well optimised. Physics don't utilise all of your CPU cores, and doesn't support multithreading. So, in heavy physics-demanding areas, your CPU frametime may spike, which can cause FPS drops in some areas. I recommend enabling "OpenGL Triple Buffering" in your Nvidia Control Panel, or the AMD equivalent. You also have access to Dynamic Foveated Rendering, found in the "EYE TRACKING" VR setting. If nothing else, you can still use reprojection.

**Q: "My game doesn't feel smooth!"**
A: Bunker's physics run at 60Hz, so things like turning, using your VR hands, performing interactions, enemies, etc, may not be as smooth as you'd like it to be. This is why I implemented a "Physics rate" option, found in your VR settings, under "VIDEO". Setting it to 120 Hz increases that physics rate from 60Hz to 120Hz, so everything should feel a lot smoother. However, using this mode may cause more stutters and hitches, as physics now has to update twice as often compared to 60Hz. You need to restart the game for it to take effect. Also, ideally, recommend using 120Hz as your VR headset's display refresh rate, if possible.

**Q: "I'd like to stream my gameplay, but my desktop view is black!"**
A: Enable "Desktop mirror" in your VR settings, under "VIDEO". You might need to restart Bunker VR for it to take effect.

## AI Disclaimer

This project was created with AI assistance. Despite that, I've already poured over 300 hours on this project. HPL3.5 is not an easy engine to work with, and this mod took a lot of iterating, testing, decompilation, fixing, and testing again.
