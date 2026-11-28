# VkJumper (Vulkan + GLFW, Ubuntu)

A big world: travel from the start island to the golden destination flag (head right).
Platforms rise forever - stand still and the ceiling spikes crush you, fall and the lava burns you.
Jumpers chase you. The camera only follows the player.

## Build & run
    sudo apt update
    sudo apt install build-essential cmake libglfw3-dev libvulkan-dev vulkan-tools glslang-tools mesa-vulkan-drivers
    cmake -B build && cmake --build build -j
    ./build/vkjumper

## Controls
A/D or arrows = move | Space/W/Up = jump | S/Down = drop through | R = respawn (costs a life)
Enter = retry after game over | Esc = quit. Stomp Jumpers from above to stun them (+100).

## Levels (each level = one journey; world grows 5000px + 1400px per level, max 16000px)
1 plain | 2 broken | 3 spring | 4 teleport | 5 ice + double jump | 6 conveyor | 7 blinking | 8 spikes | 9 moving | 10+ more of everything
