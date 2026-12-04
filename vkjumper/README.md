# VkJumper (Vulkan + GLFW, Ubuntu)

A big world: travel from the start island to the golden destination flag (head right).
Platforms rise forever - stand still and the ceiling spikes crush you, fall and the lava burns you.
Jumpers pause off-screen and only pursue when you get close. The camera only follows the player.

## Build & run
    sudo apt update
    sudo apt install build-essential cmake libglfw3-dev libvulkan-dev libopenal-dev vulkan-tools glslang-tools mesa-vulkan-drivers
    cmake -S . -B out/desktop && cmake --build out/desktop -j
    ./out/desktop/vkjumper

## Project layout
- `src/app/`: desktop and Android entry point
- `src/game/`: gameplay rules, simulation, and game interface
- `src/render/`: Vulkan renderer
- `src/audio/`: audio playback and interface
- `src/platform/android/`: Android NativeActivity input and GLFW compatibility
- `shaders/`: shared GLSL shader sources
- `android/`: Gradle app, manifest, and packaged Android shader assets
- `CMake/`: cross-compilation toolchain files
- `dist/`: portable release packages; generated local build trees are kept out of Git
- `out/`: local generated builds (ignored by Git)

## Android
An Android Vulkan build is provided in `android/`. Open that folder in Android Studio and build/install the `app` configuration. It targets landscape ARM64 devices with Android 7.0 (API 24) or newer and requires a Vulkan-capable graphics driver. Touch controls are shown in-game; use Android Back to open/close Settings. OpenAL Soft is fetched and built as part of the Android CMake configuration.

## Controls
Press Enter or Space to advance through the four opening prologue pages; the final page begins the game.
Set `SHOW_PREQUEL` in `src/game/game.cpp` to `false` to skip all four pages.

A/D or arrows = move | Space/W/Up = jump | S/Down = drop through | R = glowing saber slash (only while jumping; short range, cooldown) | C = summon a one-use space car | Y = one-use rocket ride | F = one-use fire shot | X = one-use 4-second flamethrower | G = one-use net grapple | B = one-use catapult | H = one-use rope pull | V = one-use temporary bridge | T = pause and choose a platform type | Z = one-use 5-second slow time; the player stays at normal speed
Enter = retry after game over | Esc = open/close Settings | Mouse: click/drag the HUD volume slider to adjust audio; click the SHADERS ON/OFF button to toggle visual shader effects | -/= or keypad -/+ = adjust audio volume. Stomp Jumpers from above to defeat them (+100); armored types need extra stomps.

Settings menu: use Up/Down to choose an option, Left/Right to change it, and Enter to select. Set fullscreen/windowed mode and a resolution supported by your display, choose a 30/60/120/240/480/500 FPS cap, toggle shaders and sound, adjust master volume, resume, or quit. Opening Settings pauses gameplay.

Level-select cheat: press 1–9 to start a fresh run at that level; press 0 for level 10. Keypad digits work too.

Contact with Jumper enemies, flying hazards, and spike platforms drains the player's health bar over time. Damage increases with level. Stylized blood droplets appear when damage is taken. When health empties, the player loses a life; health refills on respawn.

Background music is a procedurally generated cinematic score with an eight-bar progression and alternating melodic variations. It stays in a consistent minor-key palette, while its tempo increases slightly with the level.

## Gameplay features
- Set `ENABLE_AIS` near the top of `src/game/game.cpp` to `false` to disable all Jumpers, including the prison guard and Pursuer. The kill objective is skipped; the point objective remains.
- Land on gold checkpoint pads to set your respawn point.
- Some orange balancing platforms tip toward your landing and spring back upright; their surface tilts with them.
- The HUD timer shows elapsed time in the current level and resets when a new level begins.
- Press Z once per run to slow enemies, projectiles, hazards, and moving platforms to 25% speed for 5 seconds; the player and player-fired attacks remain at normal speed.
- Jumpers spawn across safe platforms, pause off-screen, and only pursue within 260 pixels. Level 1 starts with 50 Jumpers scattered evenly across the world; each later level adds four. They pursue and attack normally instead of mirroring airborne player jumps; they jump to cross gaps or reach a higher platform when the player is grounded. Only when falling below the player's platform do they use up to three recovery jumps to return to a nearby safe platform at the player's height. Jumpers that still fall into lava or ceiling spikes return after 4-7 seconds; Jumpers you stomp or defeat with fire stay gone for that level. To clear a level, reach the exit after personally killing at least a quarter of its AI roster (minimum 5 kills) and earning the point goal. The HUD tracks both goals, which reset each level; the point goal starts at 800 and rises by 200 per level up to 3,000.
- The Pursuer appears once in every world and remembers your habits across levels. It watches how often you jump, then telegraphs either an aimed leap or a high-speed ground rush; break its armor with stomps or fire and earn a large score bonus.
- Level 1 includes Stalkers, high-jumping Hoppers, and Dashers, scattered throughout the world. New species appear as you progress: Fire Spitter (2), armored Bulwark (3; two stomps), fast Skitter (4), floating Glider (5), platform-blinking Blinker (6), Frostling and Toxic Jumper (7), combined-ability Alpha (8), Wraith and Gale Jumper (9), and slow, armored Titan (10; three stomps). Spitters and Alphas throw fireballs; Frostlings launch ice bolts that briefly freeze then slow you; Toxic Jumpers poison you over time; Gale Jumpers fire gusts that damage and knock you back.
- Collect floating power-ups for a temporary shield, speed boost, stronger jumps, a parachute that slows your fall, or a heart that restores up to 30 health. Hearts can appear from Level 1; other power-ups join from Level 2.
- Watch for falling supply drops: collect power-ups in the air or from platforms, and avoid bombs that explode after landing.
- Avoid the red flying hazards as they move across the world.
- Stomp the prison guard, hit them with the one-use F fire shot, or use the one-use 4-second X flamethrower to free a ghost companion that follows you and grants one temporary extra life for 15 seconds.
- Press X once per run to throw a stream of fireballs for 4 seconds.
- Press Y once per run to wear a rocket and fly the same distance and duration as the space car.
- Use the one-time net grapple to pull yourself to a safe platform in the direction you are facing.
- Press H once per run to throw a rope at a normal platform ahead and pull the platform closer to you.
- Press V while standing on a platform to build a bridge to a nearby platform at a similar height. The bridge lasts 8 seconds.
- Use the one-time catapult to launch yourself to a safe normal platform ahead; its launcher is twice the player's width and height, and the flight moves at about 85% of normal speed.
- Press T once per run to pause the game, then click a platform to change it to a random regular type. Press T or Esc to cancel without using the ability.

## Levels (each level is one journey; level 1 is a shorter opening, later worlds use the standard lengths up to 16000px)
1 guided escape: coin trail, a few broken and spring platforms, staged moving platforms, prison finale | 2 more broken + spring + moving platforms | 3 more hazards | 4 teleport | 5 ice + double jump | 6 conveyor | 7 blinking | 8 spikes | 9 more moving platforms | 10+ more of everything

Each level has its own sky, cloud, celestial, and mountain palette: 1 Verdant Dawn | 2 Emberlands | 3 Stormfront | 4 Astral Gates | 5 Crystal Ice | 6 Dune Sunset | 7 Twilight | 8 Volcanic | 9 Deep Cosmos. Themes cycle every nine levels.
The animated background shader adds procedural nebulae, aurora wisps, twinkling stars, and subtle film grain while preserving each level's palette. Player armor, enemy hide, stone, metal, ice, and energy surfaces use scale-adaptive high-detail shader materials, so they gain texture without large image assets or changing the game art between desktop and Android.
