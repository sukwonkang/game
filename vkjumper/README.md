# VkJumper (Vulkan + GLFW, Ubuntu)

A big world: travel from the start island to the golden destination flag (head right).
Platforms rise forever - stand still and the ceiling spikes crush you, fall and the lava burns you.
Jumpers pause off-screen and only pursue when you get close. The camera only follows the player.

## Build & run
    sudo apt update
    sudo apt install build-essential cmake libglfw3-dev libvulkan-dev libopenal-dev vulkan-tools glslang-tools mesa-vulkan-drivers
    cmake -B build && cmake --build build -j
    ./build/vkjumper

## Controls
A/D or arrows = move | Space/W/Up = jump | S/Down = drop through | R = respawn (costs a life) | C = summon a one-use space car | Y = one-use rocket ride | F = one-use fire shot | X = one-use 4-second flamethrower | G = one-use net grapple | B = one-use catapult | H = one-use rope pull | V = one-use temporary bridge | T = pause and choose a platform type
Enter = retry after game over | Esc = quit | Mouse: click/drag the HUD volume slider to adjust audio | -/= or keypad -/+ = adjust audio volume. Stomp Jumpers from above to defeat them (+100); armored types need extra stomps.

Level-select cheat: press 1–9 to start a fresh run at that level; press 0 for level 10. Keypad digits work too.

Contact with Jumper enemies, flying hazards, and spike platforms drains the player's health bar over time. Stylized blood droplets appear when damage is taken. When health empties, the player loses a life; health refills on respawn.

Background music is procedurally generated and randomized on startup, each level change, and whenever a track ends. Its mood and tempo change with the level.

## Gameplay features
- Land on gold checkpoint pads to set your respawn point.
- Jumpers spawn across safe platforms, pause off-screen, and only pursue within 260 pixels. There are 14 at level 1, with two more added per level up to 32. Stomped or hazard-killed Jumpers stay gone for the rest of that level; F/X fire attacks can defeat them too.
- Level 1 includes Stalkers, high-jumping Hoppers, and Dashers, with two encounters near the start. Each level from 2–10 unlocks another species: Fire Spitter (2), armored Bulwark (3; two stomps), fast Skitter (4), floating Glider (5), platform-blinking Blinker (6), slowing Frostling (7), combined-ability Alpha (8), phasing Wraith (9), and slow, armored Titan (10; three stomps). Spitters and Alphas throw fireballs; Frostlings launch slowing ice bolts.
- Collect floating power-ups for a temporary shield, speed boost, stronger jumps, or a parachute that slows your fall.
- Avoid the red flying hazards as they move across the world.
- Stomp the prison guard, hit them with the one-use F fire shot, or use the one-use 4-second X flamethrower to free a ghost companion that follows you and grants one temporary extra life for 15 seconds.
- Press X once per run to throw a stream of fireballs for 4 seconds.
- Press Y once per run to wear a rocket and fly the same distance and duration as the space car.
- Use the one-time net grapple to pull yourself to a safe platform in the direction you are facing.
- Press H once per run to throw a rope at a normal platform ahead and pull the platform closer to you.
- Press V while standing on a platform to build a bridge to a nearby platform at a similar height. The bridge lasts 8 seconds.
- Use the one-time catapult to launch yourself to a safe normal platform ahead; its launcher is twice the player's width and height, and the flight moves at about 85% of normal speed.
- Press T once per run to pause the game, then click a platform to change it to a random regular type. Press T or Esc to cancel without using the ability.

## Levels (each level is one journey; the world grows by 1400px per level, up to 16000px)
1 moving platforms | 2 broken + spring platforms | 3 more hazards | 4 teleport | 5 ice + double jump | 6 conveyor | 7 blinking | 8 spikes | 9 more moving platforms | 10+ more of everything

Each level has its own sky, cloud, celestial, and mountain palette: 1 Verdant Dawn | 2 Emberlands | 3 Stormfront | 4 Astral Gates | 5 Crystal Ice | 6 Dune Sunset | 7 Twilight | 8 Volcanic | 9 Deep Cosmos. Themes cycle every nine levels.
