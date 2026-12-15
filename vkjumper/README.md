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
- `src/game/`: public game interface plus separately compiled settings/input, world/platform, enemy, world-rendering, actor-rendering, and UI modules; shared internal game state is declared in `game_impl.h`
- `src/render/`: Vulkan renderer
- `src/audio/`: audio playback and interface
- `src/platform/android/`: Android NativeActivity input and GLFW compatibility
- `shaders/`: shared GLSL shader sources
- `assets/fonts/`: bundled Ubuntu Sans font and licence; glyph masks are baked into `src/game/ubuntu_sans_glyphs.h` by `tools/generate_bitmap_font.py`
- `android/`: Gradle app, manifest, and packaged Android shader assets
- `CMake/`: cross-compilation toolchain files
- `dist/`: portable release packages; generated local build trees are kept out of Git
- `out/`: local generated builds (ignored by Git)

## Android
An Android Vulkan build is provided in `android/`. Open that folder in Android Studio and build/install the `app` configuration. It targets landscape ARM64 devices with Android 7.0 (API 24) or newer and requires a Vulkan-capable graphics driver. Touch controls are shown in-game; use Android Back to open/close Settings. OpenAL Soft is fetched and built as part of the Android CMake configuration.

## Controls
Press Enter or Space to advance through the four opening prologue pages; the final page begins the game.
Set `SHOW_PREQUEL` in `src/game/game.cpp` to `false` to skip all four pages.

A/D or arrows = move | Space/W/Up = jump | S/Down = drop through | The sword stays equipped and automatically slashes nearby enemies; R = manual glowing saber slash while airborne | C = summon a space car (3 uses per level) | Y = rocket ride (3 uses per level) | F = fire shot (3 uses per level) | X = 4-second flamethrower (3 uses per level) | G = net (3 uses per level): catch a nearby enemy and press G again to throw it, or grapple to a platform | B = catapult (3 uses per level) | H = rope pull (3 uses per level) | V = temporary bridge (3 uses per level) | T = choose a platform type (3 uses per level) | Z = 5-second slow time (3 uses per level); the player stays at normal speed
Each ability's three charges refill when a new level begins; remaining charges are shown in the HUD.
Enter = retry after game over | Esc = open/close Settings | Mouse: click/drag the HUD volume slider to adjust audio; click the SHADERS ON/OFF button to toggle visual shader effects | -/= or keypad -/+ = adjust audio volume. Stomp Jumpers from above to defeat them (+100); armored types need extra stomps.

Settings menu: use Up/Down to choose an option, Left/Right to change it, and Enter to select. Set fullscreen/windowed mode and a resolution supported by your display, choose a 30/60/120/240/480/500 FPS cap, toggle shaders and sound, adjust master volume, switch English/Turkish UI, choose a complete world art style, edit control bindings, resume, or quit. Opening Settings pauses gameplay. Bindings, language, and world style are saved in `vkjumper.cfg` in the game's working directory. In Controls, choose an action and press Enter/Space to rebind; Backspace restores that action's default, and Escape cancels a capture or returns.

Level-select cheat: press 1–9 to start a fresh run at that level; press 0 for level 10. Keypad digits work too.

Contact with Jumper enemies, flying hazards, and spike platforms drains the player's health bar over time. Damage increases with level. Stylized blood droplets appear when damage is taken. When health empties, the player loses a life; health refills on respawn.

Background music is a procedurally generated cinematic score with an eight-bar progression and alternating melodic variations. It stays in a consistent minor-key palette, while its tempo increases slightly with the level.

## Gameplay features
- Set `ENABLE_AIS` near the top of `src/game/game.cpp` to `false` to disable all Jumpers, including the prison guard and Pursuer. The kill objective is skipped; the point objective remains.
- Land on gold checkpoint pads to set your respawn point.
- Checkpoint activation gets a pulse and notification; respawns have a brief character-centered energy ring.
- Some orange balancing platforms tip toward your landing and spring back upright; their surface tilts with them.
- The Settings menu's World Theme option selects one of six complete art directions: Fantasy Adventure, Ancient Civilizations, Stylized Nature, Dark Gothic, Futuristic Sci-Fi, or Arcane Dreamscape. The choice changes the sky, clouds, distant landscape, ambient details, foliage, platform materials and architecture, and danger-zone appearance. Special platform types keep their gameplay cues in every style.
- Platform types use different readable silhouettes and structures: teleporters have tall portal frames, ice platforms have crystal spires, springs expose large coil assemblies, moving platforms have engine pods, bridges have plank-and-rope rails, and spikes have taller teeth. House-bearing normal platforms are extended to 270-330 world units and place their theme-matched buildings at one edge, leaving the center open for landing.
- Some extended house platforms hide a one-time treasure chest opposite the building. Chests reward coins, gems, power-ups, or an extra life; extra lives convert to coins when already at the life cap.
- Each level features a handcrafted mid-route challenge chain with a checkpoint, moving platform, spring launch, illuminated ruin gate, and an optional gem route. A patrol sentinel walks safe platforms, turns at their edges, and can be defeated by a stomp or saber slash.
- Platform columns leave a clear 160-unit gap between their edges, and successive rows are spaced 95-105 units vertically, leaving useful jump-height and horizontal-movement margin. The world keeps lower routes close to the starting island while opening room to cross, change altitude, and use traversal abilities.
- A very slow ash front starts at the world's left edge after an 8-second warning and sweeps right at 12 world units per second, leaving several minutes to explore each level and unlock its goals. Staying behind its edge steadily drains health; shields block its damage like other contact hazards.
- The HUD timer shows elapsed time in the current level and resets when a new level begins. Finishing a level opens a results card with time, points, coins, gems, damage, a medal, and this-session best score/time; press Enter, Space, or Jump to continue.
- Rare bonus gems appear on some narrow, tilting, or moving platforms, rewarding optional riskier routes. Character animation reacts to idle breathing, running, rising, falling, landing, hurt, and defeated states.
- Press Z up to three times per level to slow enemies, projectiles, hazards, and moving platforms to 25% speed for 5 seconds; the player and player-fired attacks remain at normal speed.
- Jumpers spawn across safe platforms, pause off-screen, and only pursue within 260 pixels. Level 1 starts with 50 Jumpers scattered evenly across the world; each later level adds four. They pursue and attack normally instead of mirroring airborne player jumps; they jump to cross gaps or reach a higher platform when the player is grounded. Only when falling below the player's platform do they use up to three recovery jumps to return to a nearby safe platform at the player's height. Jumpers that still fall into lava or ceiling spikes return after 4-7 seconds; Jumpers you stomp or defeat with fire stay gone for that level. To clear a level, reach the exit after personally killing at least a quarter of its AI roster (minimum 5 kills) and earning the point goal. The HUD tracks both goals, which reset each level; the point goal starts at 800 and rises by 200 per level up to 3,000.
- The Pursuer appears once in every world and remembers your habits across levels. It watches how often you jump, then telegraphs either an aimed leap or a high-speed ground rush; break its armor with stomps or fire and earn a large score bonus.
- Level 1 includes Stalkers, high-jumping Hoppers, and Dashers, scattered throughout the world. New species appear as you progress: Fire Spitter (2), armored Bulwark (3; two stomps), fast Skitter and buzzing Bee (4), floating Glider (5), platform-blinking Blinker (6), Frostling and Toxic Jumper (7), combined-ability Alpha (8), Wraith and Gale Jumper (9), and slow, armored Titan (10; three stomps). Bees hover near their nests, orbit nearby players, and make short diving attacks. Spitters and Alphas throw fireballs; Frostlings launch ice bolts that briefly freeze then slow you; Toxic Jumpers poison you over time; Gale Jumpers fire gusts that damage and knock you back.
- Collect floating power-ups for a temporary shield, speed boost, stronger jumps, a parachute that slows your fall, or a heart that restores up to 30 health. Hearts can appear from Level 1; other power-ups join from Level 2.
- Watch for falling supply drops: collect power-ups in the air or from platforms, and avoid bombs that explode after landing.
- Avoid the red flying hazards as they move across the world.
- Stomp the prison guard, hit them with an F fire shot, or use the 4-second X flamethrower to free a ghost companion that follows you and grants one temporary extra life for 15 seconds.
- Press X up to three times per level to throw a stream of fireballs for 4 seconds per use.
- Press Y up to three times per level to wear a rocket and fly the same distance and duration as the space car.
- Use G up to three times per level to catch a nearby enemy, then press G again to throw and defeat it; if no enemy is in range, the net grapples to a safe platform in the direction you are facing.
- Press H up to three times per level to throw a rope at a normal platform ahead and pull the platform closer to you.
- Press V while standing on a platform to build a bridge to a nearby platform at a similar height. The bridge lasts 8 seconds; you can build up to three per level.
- Use B up to three times per level to launch yourself to a safe normal platform ahead; its launcher is twice the player's width and height, and the flight moves at about 85% of normal speed.
- Press T up to three times per level to pause the game, then click a platform to change it to a random regular type. Press T or Esc to cancel without using a charge.

## Levels (each level is one journey; level 1 is a shorter opening, later worlds use the standard lengths up to 16000px)
1 guided escape: coin trail, a few broken and spring platforms, staged moving platforms, prison finale | 2 more broken + spring + moving platforms | 3 more hazards | 4 teleport | 5 ice + double jump | 6 conveyor | 7 blinking | 8 spikes | 9 more moving platforms | 10+ more of everything

The six world styles are saved in the Settings file and can be changed at any time; their full-world art direction stays consistent across levels. Each style has a coordinated sky, celestial bodies, distant landscape, platform materials, foliage, and ambient effects.
The animated background shader adds procedural nebulae, aurora wisps, twinkling stars, and subtle film grain while preserving the selected world theme. Player armor, enemy hide, stone, metal, ice, and energy surfaces use scale-adaptive high-detail shader materials, so they gain texture without large image assets or changing the game art between desktop and Android.
On Linux desktop, the world has a 90-second day/night cycle with matching ambient lighting, animated shader-driven lava, and procedural water and lava pools.
Jumps, strong landings, spring launches, enemy hits, and nearby explosions drive damped camera shake, zoom/roll punches, expanding shockwaves, brief lightning-like strobes, and short hit-stop freezes.
Procedural trees are static and appear in broadleaf, pine, birch, and autumn varieties. Grass bends smoothly around the player and the saber cuts it. Weather cycles through rain or snow and gusts, with foreground mist, drifting daytime leaves, birds, and nighttime fireflies.
