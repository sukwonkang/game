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
- `kanban.html`: self-contained offline Kanban dashboard tracking feature stories, status, and delivery progress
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

A/D or arrows = move | Space/W/Up = jump | S/Down = drop through | R = glowing saber slash (only while jumping; short range, cooldown) | C = summon a space car (3 uses per level) | Y = rocket ride (3 uses per level) | F = fire shot (3 uses per level) | X = 4-second flamethrower (3 uses per level) | G = net (3 uses per level): catch a nearby enemy and press G again to throw it, or grapple to a platform | B = catapult (3 uses per level) | H = rope pull (3 uses per level) | V = temporary bridge (3 uses per level) | T = choose a platform type (3 uses per level) | Z = 5-second slow time (3 uses per level); the player stays at normal speed
Each ability's three charges refill when a new level begins; remaining charges are shown in the HUD.
Enter = retry after game over | Esc = open/close Settings | Mouse: click/drag the HUD volume slider to adjust audio; click the SHADERS ON/OFF button to toggle visual shader effects | -/= or keypad -/+ = adjust audio volume. Stomp Jumpers from above to defeat them (+100); armored types need extra stomps.

Settings menu: use Up/Down to choose an option, Left/Right to change it, and Enter to select. Set fullscreen/windowed mode and a resolution supported by your display, choose a 30/60/120/240/480/500 FPS cap, toggle shaders and sound, adjust master volume, switch English/Turkish UI, choose a complete world art style, edit control bindings, resume, or quit. Opening Settings pauses gameplay. Bindings, language, world style, and per-level personal bests are saved in `vkjumper.cfg` in the game's working directory. In Controls, choose an action and press Enter/Space to rebind; Backspace restores that action's default, and Escape cancels a capture or returns.

Level-select cheat: press 1–9 to start a fresh run at that level; press 0 for level 10. Keypad digits work too.

Contact with Jumper enemies, flying hazards, and spike platforms drains the player's health bar over time. Damage increases with level. Stylized blood droplets appear when damage is taken. When health empties, the player loses a life; health refills on respawn. Jumpers, patrol sentinels, and other enemies are solid bodies that never overlap the player: an advancing enemy stops at touching distance and nudges the player along at only 26 units per second (far slower than running speed), whether the player is standing still, running, or airborne. Contact never launches the player, never reduces steering, and stays a gentle steady push while bodies remain in contact, so you can always walk or jump free. Walking into an enemy edge keeps the bodies touching without overlap; falling onto an enemy from above still performs the usual stomp. Contact damage is applied at the touching edge, so enemies cost health while slowly nudging the player instead of passing through or shoving them at high speed.

Background music is a 24 kHz stereo procedural cinematic score with an eight-bar minor-key progression: warm detuned string pads, a bowed string melody, felt-piano answers, rounded sub bass, distant bells, and a soft heartbeat pulse, mixed through a stereo hall reverb that leaves the low end tight. The loop folds its reverb tail into the opening so it repeats seamlessly, and its key, tempo, and harmonic pattern shift slightly from level to level. It replaces the earlier sparse sine/harmonic loop; the score is generated once per level and reused when the loop restarts.

## Gameplay features
- Set `ENABLE_AIS` near the top of `src/game/game.cpp` to `false` to disable all Jumpers, including the prison guard and Pursuer. The kill objective is skipped; the point objective remains.
- Land on gold checkpoint pads to set your respawn point.
- Checkpoint activation gets a pulse and notification; respawns have a brief character-centered energy ring.
- Some orange balancing platforms tip toward your landing and settle back upright; their surface tilts with them. Their slabs show a fixed central axle, slab-mounted damping pods, and per-segment biome trim that follows the slope, with a pivot friction glow and drifting motes telegraphing motion while idle.
- The Settings menu's World Theme option selects one of six complete art directions: Fantasy Adventure, Ancient Civilizations, Stylized Nature, Dark Gothic, Futuristic Sci-Fi, or Arcane Dreamscape. The choice changes the sky, clouds, distant landscape, ambient details, foliage, platform materials and architecture, and danger-zone appearance. Special platform types keep their gameplay cues in every style.
- Platform types use different readable silhouettes and structures: teleporters have tall portal frames, ice platforms have crystal spires, springs expose large coil assemblies, moving platforms have engine pods, bridges have plank-and-rope rails, and spikes have taller teeth. House-bearing normal platforms are extended to 270-330 world units and place their theme-matched buildings at one edge, leaving the center open for landing.
- Every platform is styled as a living mythic ruin with a clear walkable top and a deep biome-matched understructure: carved corbels and swaying vines in Fantasy Adventure, stepped ziggurat plinths with gold and lapis in Ancient Civilizations, roots and shelf mushrooms in Stylized Nature, pointed ribs and lantern chains in Dark Gothic, trusses and hover pods in Futuristic Sci-Fi, and suspended crystal shards with a rune halo in Arcane Dreamscape. Swaying growth, flickering candles, traveling light strips, twinkling motes, and bobbing crystal keep platforms alive at idle without cluttering the landing surface.
- Landing kicks up biome-tinted dust and briefly lights the platform's edge pulse strip, with stronger bursts on heavy impacts; running leaves occasional light footstep puffs. Spring bounces throw magenta sparks, checkpoint activation releases gold sparks, and teleporting flashes both used pads white while sending cyan spark streaks from the source and destination, then leaves them dark and spent.
- Teleport pads are sparse and single-use. Levels 4-10 place exactly one source/destination pair in clean normal platforms (never from random platform generation or the T selector); using either pad warps you to its partner and spends both for the rest of the level. A spent pad keeps its frame but loses its glow, gains dark crossing bars over the landing surface, and cannot teleport again.
- Some extended house platforms hide a one-time treasure chest opposite the building. Chests reward coins, gems, power-ups, or an extra life; extra lives convert to coins when already at the life cap.
- Each level features a handcrafted mid-route challenge chain with a checkpoint, moving platform, spring launch, illuminated ruin gate, and an optional gem route. A patrol sentinel walks safe platforms, turns at their edges, and can be defeated by a stomp or saber slash.
- Chain kills within three seconds to build a combo multiplier. Each defeated enemy shows a `×N` popup and awards its base points multiplied by the chain; from `×2` upward, a timed combo chip appears at the top of the screen, while `×3` and higher add rotating mythic frames, brighter rays, and escalating colors.
- Some normal platforms are active mythic machinery. A bronze-rail sweeper blade oscillates across its slab, knocking you back and dealing contact damage; an edge-mounted rune turret tracks you with a dotted warning ray and locking reticle before firing a rune bolt; a centered geyser vent charges with rising motes before erupting into a column that launches you high; a spinning brass fan vents a timed updraft column that lifts you upward; a hidden spike strip flashes a warning before thrusting up for contact damage and a small pop; a ceiling-mounted crusher slams a heavy piston down with a readable charge glow; and an orbiting rune orb circles above a slab and brushes you back on contact. Action platforms never carry buildings, chests, gems, power-ups, or patrols, and the opening route stages every action type so the new hazards are introduced early.
- Platform columns leave a clear 160-unit gap between their edges, and successive rows are spaced 95-105 units vertically, leaving useful jump-height and horizontal-movement margin. The world keeps lower routes close to the starting island while opening room to cross, change altitude, and use traversal abilities.
- A very slow ash front starts at the world's left edge after an 8-second warning and sweeps right at 12 world units per second, leaving several minutes to explore each level and unlock its goals. Staying behind its edge steadily drains health; shields block its damage like other contact hazards.
- A FLOW meter sits at the bottom of the HUD. Sustained running and airborne speed fill it, kills add a burst, and standing still drains it. When it fills, a 6-second FLOW SURGE begins: kill score is multiplied by 1.5, the meter turns gold, and the surge grants a 150-point bonus. Taking a solid hit breaks the surge and drains part of the meter; small poison ticks only chip it.
- When health falls to 35% or less, ADRENALINE activates: kill score is multiplied by 1.25 and the flow meter fills 30% faster, shown as a pulsing red prompt under the health bar.
- After a level has a recorded personal best, the HUD shows a live pace line under the health bar (`BEST mm:ss` with a green time lead or red time deficit). Finishing a level updates best score and best time in `vkjumper.cfg`, so personal bests persist between sessions.
- The HUD timer shows elapsed time in the current level and resets when a new level begins. Finishing a level opens a results card with time, points, coins, gems, damage, a medal, and the saved best score/time, plus a banner calling out a new best score, new best time, or both; press Enter, Space, or Jump to continue.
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
- Press T up to three times per level to pause the game, then click a platform to change it to a random regular type (teleport pads are fixed and excluded). Press T or Esc to cancel without using a charge.

## Levels (each level is one journey; level 1 is a shorter opening, later worlds use the standard lengths up to 16000px)
1 guided escape: coin trail, a few broken and spring platforms, staged moving platforms, prison finale | 2 more broken + spring + moving platforms | 3 more hazards | 4 single-use teleport pair | 5 ice + double jump | 6 conveyor | 7 blinking | 8 spikes | 9 more moving platforms | 10+ more of everything

The six world styles are saved in the Settings file and can be changed at any time; their full-world art direction stays consistent across levels. Each style has a coordinated sky, celestial bodies, distant landscape, platform materials, foliage, and ambient effects.
The animated background shader adds procedural nebulae, aurora wisps, twinkling stars, and subtle film grain while preserving the selected world theme. Player armor, enemy hide, stone, metal, ice, and energy surfaces use scale-adaptive high-detail shader materials, so they gain texture without large image assets or changing the game art between desktop and Android.
On Linux desktop, the world has a 90-second day/night cycle with matching ambient lighting, animated shader-driven lava, and procedural water and lava pools.
Jumps, strong landings, spring launches, enemy hits, and nearby explosions drive damped camera shake, zoom/roll punches, expanding shockwaves, brief lightning-like strobes, and short hit-stop freezes.
Procedural trees are static and appear in broadleaf, pine, birch, and autumn varieties. Grass bends smoothly around the player and the saber cuts it. Weather cycles through rain or snow and gusts, with foreground mist, drifting daytime leaves, birds, and nighttime fireflies.
