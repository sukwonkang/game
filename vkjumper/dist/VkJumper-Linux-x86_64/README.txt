VkJumper - Linux x86_64 Release

REQUIREMENTS
- 64-bit Linux with glibc 2.35 or newer
- Vulkan-capable graphics driver
- Runtime libraries: Vulkan loader, GLFW 3, and OpenAL

On Ubuntu/Debian, install runtime libraries with:
  sudo apt install libvulkan1 libglfw3 libopenal1

RUN
Extract the archive, open a terminal in this folder, and run:
  ./vkjumper

The shader files are included in the shaders/ folder. User settings are saved
to vkjumper.cfg in the current working directory.
