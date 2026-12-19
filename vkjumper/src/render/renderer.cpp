#ifndef __ANDROID__
#define GLFW_INCLUDE_VULKAN
#endif
#include "renderer.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#ifdef __ANDROID__
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
#include <android/native_window.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#define VK_CHECK(x)                                                                   \
    do {                                                                              \
        VkResult _r = (x);                                                            \
        if (_r != VK_SUCCESS) {                                                       \
            std::fprintf(stderr, "Vulkan error %d at %s:%d\n", (int)_r, __FILE__, __LINE__); \
            std::exit(1);                                                             \
        }                                                                             \
    } while (0)

static constexpr float W = LOGICAL_WIDTH, H = LOGICAL_HEIGHT;
static constexpr bool FULLSCREEN = false;
struct Vertex { float x, y; float r, g, b, a, effect, u, v; };

class Renderer::Impl {
public:
    GLFWwindow* win = nullptr;
#ifdef __ANDROID__
    GLFWwindow windowStorage{};
#endif

    void init() {
#ifndef __ANDROID__
        if (!glfwInit()) { std::fprintf(stderr, "glfwInit failed\n"); std::exit(1); }
        if (!glfwVulkanSupported()) { std::fprintf(stderr, "Vulkan not supported by GLFW/driver\n"); std::exit(1); }
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        GLFWmonitor* monitor = nullptr;
        int windowWidth = (int)W, windowHeight = (int)H;
        if (FULLSCREEN) {
            monitor = glfwGetPrimaryMonitor();
            if (!monitor) { std::fprintf(stderr, "No primary monitor found\n"); std::exit(1); }
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);
            if (!mode) { std::fprintf(stderr, "Could not get primary monitor video mode\n"); std::exit(1); }
            windowWidth = mode->width;
            windowHeight = mode->height;
        }
        win = glfwCreateWindow(windowWidth, windowHeight, "VkJumper", monitor, nullptr);
        if (!win) { std::fprintf(stderr, "Could not create game window\n"); std::exit(1); }
        glfwSetWindowUserPointer(win, this);
        glfwSetFramebufferSizeCallback(win, [](GLFWwindow* w, int, int) {
            ((Impl*)glfwGetWindowUserPointer(w))->resized = true;
        });
#endif
        initVulkan();
    }

#ifdef __ANDROID__
    void init(android_app* app) {
        windowStorage.app = app;
        win = &windowStorage;
        androidPlatformSetWindow(win);
        initVulkan();
    }
#endif

    void initVulkan() {
        createInstance();
#ifdef __ANDROID__
        VkAndroidSurfaceCreateInfoKHR surfaceInfo{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
        surfaceInfo.window = win->app->window;
        VK_CHECK(vkCreateAndroidSurfaceKHR(inst, &surfaceInfo, nullptr, &surf));
#else
        VK_CHECK(glfwCreateWindowSurface(inst, win, nullptr, &surf));
#endif
        pickPhysicalDevice();
        createDevice();
        createSwapchain();
        createRenderPass();
        createFramebuffers();
        createCommands();
        initFont();
        createPipeline();
        createSync();
        createVertexBuffers();
    }

    // ---- frame API -----------------------------------------------------------------
    bool beginFrame() {
        VK_CHECK(vkWaitForFences(dev, 1, &inFlight[frame], VK_TRUE, UINT64_MAX));
        VkResult r = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, imgAvail[frame], VK_NULL_HANDLE, &imgIdx);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return false; }
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) { std::fprintf(stderr, "acquire failed %d\n", (int)r); std::exit(1); }
        VK_CHECK(vkResetFences(dev, 1, &inFlight[frame]));
        verts.clear();
        return true;
    }

    void endFrame(Color clear) {
        size_t n = std::min(verts.size(), maxVerts);
        if (n) std::memcpy(vbMap[frame], verts.data(), n * sizeof(Vertex));

        VkCommandBuffer cb = cmd[frame];
        VK_CHECK(vkResetCommandBuffer(cb, 0));
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        VK_CHECK(vkBeginCommandBuffer(cb, &bi));

        if (fontReady && fontAtlasDirty) {
            vkDeviceWaitIdle(dev);
            std::memcpy(fontStaging, fontAtlas.data(), fontAtlas.size());
            fontBarrier(cb, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                        VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            copy.imageExtent = {static_cast<uint32_t>(FONT_ATLAS_W),
                                static_cast<uint32_t>(FONT_ATLAS_H), 1};
            vkCmdCopyBufferToImage(cb, fontStagingBuf, fontImage,
                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
            fontBarrier(cb, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT);
            fontAtlasDirty = false;
        }

        VkClearValue cv{};
        cv.color = {{clear.r, clear.g, clear.b, 1.f}};
        VkRenderPassBeginInfo rpb{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        rpb.renderPass = rp;
        rpb.framebuffer = fbs[imgIdx];
        rpb.renderArea = {{0, 0}, ext};
        rpb.clearValueCount = 1;
        rpb.pClearValues = &cv;
        vkCmdBeginRenderPass(cb, &rpb, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        if (fontReady)
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1,
                                    &fontDescSet, 0, nullptr);

        // letterbox to keep 16:9
        float scale = std::min(ext.width / W, ext.height / H);
        float vw = W * scale, vh = H * scale;
        float vx = (ext.width - vw) * 0.5f, vy = (ext.height - vh) * 0.5f;
        VkViewport vp{vx, vy, vw, vh, 0.f, 1.f};
        VkRect2D sci{{(int32_t)vx, (int32_t)vy}, {(uint32_t)vw, (uint32_t)vh}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sci);

        VkDeviceSize off = 0;
        vkCmdBindVertexBuffers(cb, 0, 1, &vb[frame], &off);
        const std::array<float, 6> frameState{
            frameTime, shadersEnabled ? 1.f : 0.f, daylight,
            playerLightX, playerLightY, playerLightStrength
        };
        vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(frameState), frameState.data());
        if (n) vkCmdDraw(cb, (uint32_t)n, 1, 0, 0);
        vkCmdEndRenderPass(cb);
        VK_CHECK(vkEndCommandBuffer(cb));

        VkPipelineStageFlags wait = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &imgAvail[frame];
        si.pWaitDstStageMask = &wait;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cb;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores = &renderDone[imgIdx];
        VK_CHECK(vkQueueSubmit(gfxQ, 1, &si, inFlight[frame]));

        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &renderDone[imgIdx];
        pi.swapchainCount = 1;
        pi.pSwapchains = &sc;
        pi.pImageIndices = &imgIdx;
        VkResult r = vkQueuePresentKHR(presQ, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR || resized) {
            resized = false;
            recreateSwapchain();
        } else if (r != VK_SUCCESS) {
            std::fprintf(stderr, "present failed %d\n", (int)r);
            std::exit(1);
        }
        frame = (frame + 1) % FRAMES;
    }

    // ---- drawing helpers (screen coords: 1280x720, origin top-left, y down) ---------
    void quad(float x, float y, float w, float h, Color top, Color bot, float effect = 0.f) {
        if (verts.size() + 6 > maxVerts) return;
        top = applyAmbient(top);
        bot = applyAmbient(bot);
        auto V = [&](float px, float py, Color c, float u, float v) {
            transformPoint(px, py);
            return Vertex{px / W * 2.f - 1.f, py / H * 2.f - 1.f,
                          c.r, c.g, c.b, c.a, effect, u, v};
        };
        Vertex a = V(x, y, top, 0.f, 0.f);
        Vertex b = V(x + w, y, top, 1.f, 0.f);
        Vertex c = V(x + w, y + h, bot, 1.f, 1.f);
        Vertex d = V(x, y + h, bot, 0.f, 1.f);
        verts.insert(verts.end(), {a, b, c, a, c, d});
    }
    void materialQuad(float x, float y, float w, float h, Color top, Color bot,
                      SurfaceMaterial material) {
        const float effect = 2.f + static_cast<float>(material);
        if (verts.size() + 6 > maxVerts) return;
        top = applyAmbient(top);
        bot = applyAmbient(bot);
        auto V = [&](float px, float py, Color c, float u, float v) {
            transformPoint(px, py);
            return Vertex{px / W * 2.f - 1.f, py / H * 2.f - 1.f,
                          c.r, c.g, c.b, c.a, effect, u, v};
        };
        Vertex a = V(x, y, top, 0.f, 0.f);
        Vertex b = V(x + w, y, top, 1.f, 0.f);
        Vertex c = V(x + w, y + h, bot, 1.f, 1.f);
        Vertex d = V(x, y + h, bot, 0.f, 1.f);
        verts.insert(verts.end(), {a, b, c, a, c, d});
    }
    void background(Color top, Color bot, float time) {
        frameTime = time;
        quad(0, 0, W, H, top, bot, 1.f);
    }
    void setShadersEnabled(bool enabled) {
        shadersEnabled = enabled;
    }
    void setDayNight(float value) {
        daylight = std::clamp(value, 0.f, 1.f);
    }
    void setAmbientLighting(float value) {
        ambientLight = std::clamp(value, 0.f, 1.f);
    }
    void setPlayerLight(float x, float y, float strength) {
        transformPoint(x, y);
        playerLightX = x / W;
        playerLightY = y / H;
        playerLightStrength = std::clamp(strength, 0.f, 1.f);
    }
    void setScreenTransform(float offsetX, float offsetY, float zoom, float rotation) {
        screenOffsetX = offsetX;
        screenOffsetY = offsetY;
        screenZoom = std::clamp(zoom, 1.f, 1.15f);
        screenRotation = std::clamp(rotation, -0.10f, 0.10f);
    }
    void setLocalRotation(float centerX, float centerY, float rotation) {
        localCenterX = centerX;
        localCenterY = centerY;
        localRotation = rotation;
    }
    void setLocalScale(float centerX, float centerY, float scaleX, float scaleY) {
        localCenterX = centerX;
        localCenterY = centerY;
        localScaleX = scaleX;
        localScaleY = scaleY;
    }
    void setLocalShade(float shade) { localShade = shade; }
    void clearLocalRotation() {
        localRotation = 0.f;
        localScaleX = 1.f;
        localScaleY = 1.f;
        localShade = 1.f;
    }
    void rect(float x, float y, float w, float h, Color c) { quad(x, y, w, h, c, c); }
    void materialRect(float x, float y, float w, float h, Color color,
                      SurfaceMaterial material) {
        materialQuad(x, y, w, h, color, color, material);
    }

    void glyphQuad(float x, float y, float w, float h,
                   float u0, float v0, float u1, float v1, Color color) {
        if (verts.size() + 6 > maxVerts) return;
        color = applyAmbient(color);
        auto V = [&](float px, float py, float u, float v) {
            transformPoint(px, py);
            return Vertex{px / W * 2.f - 1.f, py / H * 2.f - 1.f,
                          color.r, color.g, color.b, color.a, -1.f, u, v};
        };
        Vertex a = V(x, y, u0, v0);
        Vertex b = V(x + w, y, u1, v0);
        Vertex c = V(x + w, y + h, u1, v1);
        Vertex d = V(x, y + h, u0, v1);
        verts.insert(verts.end(), {a, b, c, a, c, d});
    }

    static uint32_t decodeUtf8(std::string_view text, size_t& index) {
        const auto byteAt = [&](size_t i) {
            return static_cast<unsigned char>(text[i]);
        };
        const unsigned char lead = byteAt(index);
        if (lead < 0x80) { ++index; return lead; }
        const auto isCont = [&](size_t i) {
            return i < text.size() && (byteAt(i) & 0xC0) == 0x80;
        };
        if ((lead & 0xE0) == 0xC0 && isCont(index + 1)) {
            const uint32_t cp = ((lead & 0x1Fu) << 6) | (byteAt(index + 1) & 0x3Fu);
            index += 2;
            return cp >= 0x80 ? cp : '?';
        }
        if ((lead & 0xF0) == 0xE0 && isCont(index + 1) && isCont(index + 2)) {
            const uint32_t cp = ((lead & 0x0Fu) << 12) |
                                ((byteAt(index + 1) & 0x3Fu) << 6) |
                                (byteAt(index + 2) & 0x3Fu);
            index += 3;
            return cp >= 0x800 ? cp : '?';
        }
        if ((lead & 0xF8) == 0xF0 && isCont(index + 1) && isCont(index + 2) &&
            isCont(index + 3)) {
            const uint32_t cp = ((lead & 0x07u) << 18) |
                                ((byteAt(index + 1) & 0x3Fu) << 12) |
                                ((byteAt(index + 2) & 0x3Fu) << 6) |
                                (byteAt(index + 3) & 0x3Fu);
            index += 4;
            return cp >= 0x10000 && cp <= 0x10FFFF ? cp : '?';
        }
        ++index;
        return '?';
    }

    int glyphIndex(uint32_t codepoint) const {
        int index = stbtt_FindGlyphIndex(&fontInfo, static_cast<int>(codepoint));
        if (index == 0) index = stbtt_FindGlyphIndex(&fontInfo, '?');
        return index;
    }

    float glyphAdvance(uint32_t codepoint, float pixelSize) const {
        if (!fontReady) return 0.f;
        int advance = 0, leftBearing = 0;
        stbtt_GetGlyphHMetrics(&fontInfo, glyphIndex(codepoint), &advance, &leftBearing);
        float result = static_cast<float>(advance) * fontEmScale * pixelSize;
        if (codepoint == ' ')
            result = std::max(result, pixelSize * (3.2f / 9.6f));
        return result;
    }

    struct CachedGlyph {
        int width = 0, height = 0;
        int xoff = 0, yoff = 0;
        float u0 = 0.f, v0 = 0.f, u1 = 0.f, v1 = 0.f;
        bool blank = true;
    };

    const CachedGlyph& cachedGlyph(uint32_t codepoint, int bucket) {
        const uint64_t key = (static_cast<uint64_t>(codepoint) << 8) |
                             static_cast<uint64_t>(bucket & 0xFF);
        auto found = glyphCache.find(key);
        if (found != glyphCache.end()) return found->second;

        CachedGlyph glyph;
        const int index = glyphIndex(codepoint);
        const float scale = stbtt_ScaleForMappingEmToPixels(&fontInfo, static_cast<float>(bucket));
        int ix0 = 0, iy0 = 0, ix1 = 0, iy1 = 0;
        stbtt_GetGlyphBitmapBox(&fontInfo, index, scale, scale, &ix0, &iy0, &ix1, &iy1);
        const int width = ix1 - ix0;
        const int height = iy1 - iy0;
        if (width > 0 && height > 0) {
            const int paddedW = width + 2;
            const int paddedH = height + 2;
            if (fontPenX + paddedW > FONT_ATLAS_W) {
                fontPenX = 1;
                fontPenY += fontShelfH + 1;
                fontShelfH = 0;
            }
            if (fontPenY + paddedH <= FONT_ATLAS_H) {
                const int ax = fontPenX;
                const int ay = fontPenY;
                fontPenX += paddedW + 1;
                fontShelfH = std::max(fontShelfH, paddedH);
                stbtt_MakeGlyphBitmap(&fontInfo,
                                      fontAtlas.data() + (ay + 1) * FONT_ATLAS_W + (ax + 1),
                                      width, height, FONT_ATLAS_W, scale, scale, index);
                glyph.width = width;
                glyph.height = height;
                glyph.xoff = ix0;
                glyph.yoff = iy0;
                glyph.u0 = static_cast<float>(ax + 1) / FONT_ATLAS_W;
                glyph.v0 = static_cast<float>(ay + 1) / FONT_ATLAS_H;
                glyph.u1 = static_cast<float>(ax + 1 + width) / FONT_ATLAS_W;
                glyph.v1 = static_cast<float>(ay + 1 + height) / FONT_ATLAS_H;
                glyph.blank = false;
                fontAtlasDirty = true;
            } else if (!fontAtlasWarningShown) {
                fontAtlasWarningShown = true;
                std::fprintf(stderr, "Warning: font atlas is full, some glyphs will be missing\n");
            }
        }
        return glyphCache.emplace(key, glyph).first->second;
    }

    void drawText(std::string_view text, float x, float y, float pixelSize,
                  float maxWidth, float lineHeight, Color color) {
        if (!fontReady || text.empty()) return;
        pixelSize = std::max(pixelSize, 1.f);
        const int bucket = std::clamp(static_cast<int>(std::lround(pixelSize)), 6, 96);
        const float rasterFactor = pixelSize / static_cast<float>(bucket);
        const float capTop = capHeightUnits * fontEmScale * pixelSize;
        const float wrapWidth = maxWidth > 0.f ? maxWidth : 1e9f;
        float cx = x;
        float lineTop = y;

        const auto drawCodepoint = [&](uint32_t codepoint, float penX) {
            if (codepoint == ' ' || codepoint == '\t') return;
            const CachedGlyph& glyph = cachedGlyph(codepoint, bucket);
            if (glyph.blank || glyph.width <= 0 || glyph.height <= 0) return;
            glyphQuad(penX + glyph.xoff * rasterFactor,
                      lineTop + capTop + glyph.yoff * rasterFactor,
                      glyph.width * rasterFactor, glyph.height * rasterFactor,
                      glyph.u0, glyph.v0, glyph.u1, glyph.v1, color);
        };

        size_t pos = 0;
        while (pos < text.size()) {
            if (text[pos] == '\n') {
                cx = x;
                lineTop += lineHeight;
                ++pos;
                continue;
            }
            if (text[pos] == ' ') {
                cx += glyphAdvance(' ', pixelSize);
                ++pos;
                continue;
            }
            size_t end = pos;
            while (end < text.size() && text[end] != ' ' && text[end] != '\n') ++end;

            float wordWidth = 0.f;
            size_t measurePos = pos;
            while (measurePos < end) {
                const uint32_t cp = decodeUtf8(text, measurePos);
                wordWidth += glyphAdvance(cp, pixelSize);
            }
            if (cx > x && cx + wordWidth > x + wrapWidth) {
                cx = x;
                lineTop += lineHeight;
            }
            size_t drawPos = pos;
            while (drawPos < end) {
                const uint32_t cp = decodeUtf8(text, drawPos);
                const float advance = glyphAdvance(cp, pixelSize);
                if (cx > x && cx + advance > x + wrapWidth) {
                    cx = x;
                    lineTop += lineHeight;
                }
                drawCodepoint(cp, cx);
                cx += advance;
            }
            pos = end;
        }
    }

    float measureText(std::string_view text, float pixelSize) const {
        if (!fontReady || text.empty()) return 0.f;
        pixelSize = std::max(pixelSize, 1.f);
        float lineWidth = 0.f, maxLineWidth = 0.f;
        size_t pos = 0;
        while (pos < text.size()) {
            if (text[pos] == '\n') {
                maxLineWidth = std::max(maxLineWidth, lineWidth);
                lineWidth = 0.f;
                ++pos;
                continue;
            }
            const uint32_t cp = decodeUtf8(text, pos);
            if (cp == '\t') {
                lineWidth += glyphAdvance(' ', pixelSize) * 4.f;
            } else if (cp == '\r') {
                continue;
            } else {
                lineWidth += glyphAdvance(cp, pixelSize);
            }
        }
        return std::max(maxLineWidth, lineWidth);
    }

    static std::filesystem::path executablePath() {
#ifdef _WIN32
        std::vector<wchar_t> path(MAX_PATH);
        for (;;) {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
            if (length == 0)
                throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "GetModuleFileNameW");
            if (length < path.size())
                return std::filesystem::path(std::wstring(path.data(), length));
            if (path.size() >= 32768)
                throw std::runtime_error("Executable path exceeds the Windows path limit");
            path.resize(std::min(path.size() * 2, static_cast<size_t>(32768)));
        }
#else
        std::error_code ec;
        auto path = std::filesystem::read_symlink("/proc/self/exe", ec);
        return ec ? std::filesystem::path() : path;
#endif
    }

    static bool readBinaryFile(const std::filesystem::path& path, std::vector<uint8_t>& out) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) return false;
        const std::streamoff size = file.tellg();
        if (size <= 0) return false;
        out.resize(static_cast<size_t>(size));
        file.seekg(0);
        file.read(reinterpret_cast<char*>(out.data()), size);
        return static_cast<bool>(file);
    }

    bool loadFontBytes(std::vector<uint8_t>& out) {
#ifdef __ANDROID__
        AAssetManager* assets = win->app->activity->assetManager;
        const char* paths[] = {"assets/fonts/UbuntuSans.ttf", "fonts/UbuntuSans.ttf"};
        for (const char* path : paths) {
            AAsset* asset = AAssetManager_open(assets, path, AASSET_MODE_BUFFER);
            if (!asset) continue;
            const off_t length = AAsset_getLength(asset);
            if (length <= 0) { AAsset_close(asset); continue; }
            out.resize(static_cast<size_t>(length));
            const int bytesRead = AAsset_read(asset, out.data(), out.size());
            AAsset_close(asset);
            if (bytesRead == static_cast<int>(out.size())) return true;
        }
        return false;
#else
        std::vector<std::filesystem::path> candidates;
        const std::filesystem::path exe = executablePath();
        if (!exe.empty()) {
            const auto dir = exe.parent_path();
            candidates.push_back(dir / "assets/fonts/UbuntuSans.ttf");
            candidates.push_back(dir.parent_path() / "assets/fonts/UbuntuSans.ttf");
        }
        std::error_code ec;
        const auto cwd = std::filesystem::current_path(ec);
        if (!ec) {
            candidates.push_back(cwd / "assets/fonts/UbuntuSans.ttf");
            candidates.push_back(cwd / "vkjumper/assets/fonts/UbuntuSans.ttf");
        }
#ifdef VKJUMPER_ASSET_DIR
        candidates.push_back(std::filesystem::path(VKJUMPER_ASSET_DIR) / "fonts/UbuntuSans.ttf");
#endif
        for (const auto& candidate : candidates)
            if (readBinaryFile(candidate, out)) return true;
        return false;
#endif
    }

    void fontBarrier(VkCommandBuffer cb, VkImageLayout oldLayout, VkImageLayout newLayout,
                     VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
                     VkAccessFlags srcAccess, VkAccessFlags dstAccess) {
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = fontImage;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        barrier.srcAccessMask = srcAccess;
        barrier.dstAccessMask = dstAccess;
        vkCmdPipelineBarrier(cb, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    }

    void initFont() {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = 0;
        binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        binding.descriptorCount = 1;
        binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &binding;
        VK_CHECK(vkCreateDescriptorSetLayout(dev, &layoutInfo, nullptr, &fontDescLayout));

        if (!loadFontBytes(fontData)) {
            std::fprintf(stderr, "Warning: could not find assets/fonts/UbuntuSans.ttf; text disabled\n");
            return;
        }
        const int offset = stbtt_GetFontOffsetForIndex(fontData.data(), 0);
        if (offset < 0 || !stbtt_InitFont(&fontInfo, fontData.data(), offset)) {
            std::fprintf(stderr, "Warning: could not parse UbuntuSans.ttf; text disabled\n");
            fontData.clear();
            return;
        }
        fontEmScale = stbtt_ScaleForMappingEmToPixels(&fontInfo, 1.f);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        if (stbtt_GetCodepointBox(&fontInfo, 'H', &x0, &y0, &x1, &y1))
            capHeightUnits = static_cast<float>(y1);
        else
            capHeightUnits = 0.72f / fontEmScale;
        fontAtlas.assign(static_cast<size_t>(FONT_ATLAS_W) * FONT_ATLAS_H, 0);

        const VkDeviceSize atlasBytes = static_cast<VkDeviceSize>(FONT_ATLAS_W) * FONT_ATLAS_H;
        VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bufferInfo.size = atlasBytes;
        bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        VK_CHECK(vkCreateBuffer(dev, &bufferInfo, nullptr, &fontStagingBuf));
        VkMemoryRequirements bufferReqs;
        vkGetBufferMemoryRequirements(dev, fontStagingBuf, &bufferReqs);
        VkMemoryAllocateInfo bufferAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        bufferAlloc.allocationSize = bufferReqs.size;
        bufferAlloc.memoryTypeIndex = findMem(bufferReqs.memoryTypeBits,
                                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VK_CHECK(vkAllocateMemory(dev, &bufferAlloc, nullptr, &fontStagingMem));
        VK_CHECK(vkBindBufferMemory(dev, fontStagingBuf, fontStagingMem, 0));
        void* mapped = nullptr;
        VK_CHECK(vkMapMemory(dev, fontStagingMem, 0, atlasBytes, 0, &mapped));
        fontStaging = static_cast<uint8_t*>(mapped);
        std::memset(fontStaging, 0, static_cast<size_t>(atlasBytes));

        VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.format = VK_FORMAT_R8_UNORM;
        imageInfo.extent = {static_cast<uint32_t>(FONT_ATLAS_W),
                            static_cast<uint32_t>(FONT_ATLAS_H), 1};
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        VK_CHECK(vkCreateImage(dev, &imageInfo, nullptr, &fontImage));
        VkMemoryRequirements imageReqs;
        vkGetImageMemoryRequirements(dev, fontImage, &imageReqs);
        VkMemoryAllocateInfo imageAlloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        imageAlloc.allocationSize = imageReqs.size;
        imageAlloc.memoryTypeIndex = findMem(imageReqs.memoryTypeBits,
                                             VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VK_CHECK(vkAllocateMemory(dev, &imageAlloc, nullptr, &fontImageMem));
        VK_CHECK(vkBindImageMemory(dev, fontImage, fontImageMem, 0));

        VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        viewInfo.image = fontImage;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8_UNORM;
        viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VK_CHECK(vkCreateImageView(dev, &viewInfo, nullptr, &fontImageView));

        VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.maxLod = 0.f;
        VK_CHECK(vkCreateSampler(dev, &samplerInfo, nullptr, &fontSampler));

        VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.maxSets = 1;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        VK_CHECK(vkCreateDescriptorPool(dev, &poolInfo, nullptr, &fontDescPool));
        VkDescriptorSetAllocateInfo setAlloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        setAlloc.descriptorPool = fontDescPool;
        setAlloc.descriptorSetCount = 1;
        setAlloc.pSetLayouts = &fontDescLayout;
        VK_CHECK(vkAllocateDescriptorSets(dev, &setAlloc, &fontDescSet));
        VkDescriptorImageInfo descriptorImage{};
        descriptorImage.sampler = fontSampler;
        descriptorImage.imageView = fontImageView;
        descriptorImage.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = fontDescSet;
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &descriptorImage;
        vkUpdateDescriptorSets(dev, 1, &write, 0, nullptr);

        VkCommandBufferAllocateInfo cmdAlloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cmdAlloc.commandPool = pool;
        cmdAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdAlloc.commandBufferCount = 1;
        VkCommandBuffer uploadCmd = VK_NULL_HANDLE;
        VK_CHECK(vkAllocateCommandBuffers(dev, &cmdAlloc, &uploadCmd));
        VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        VK_CHECK(vkBeginCommandBuffer(uploadCmd, &beginInfo));
        fontBarrier(uploadCmd, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                    0, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {static_cast<uint32_t>(FONT_ATLAS_W),
                              static_cast<uint32_t>(FONT_ATLAS_H), 1};
        vkCmdCopyBufferToImage(uploadCmd, fontStagingBuf, fontImage,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        fontBarrier(uploadCmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_TRANSFER_BIT,
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT);
        VK_CHECK(vkEndCommandBuffer(uploadCmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &uploadCmd;
        VK_CHECK(vkQueueSubmit(gfxQ, 1, &submit, VK_NULL_HANDLE));
        VK_CHECK(vkQueueWaitIdle(gfxQ));
        vkFreeCommandBuffers(dev, pool, 1, &uploadCmd);

        fontReady = true;
    }

    void cleanup() {
        vkDeviceWaitIdle(dev);
        if (fontStaging) vkUnmapMemory(dev, fontStagingMem);
        if (fontStagingBuf) vkDestroyBuffer(dev, fontStagingBuf, nullptr);
        if (fontStagingMem) vkFreeMemory(dev, fontStagingMem, nullptr);
        if (fontSampler) vkDestroySampler(dev, fontSampler, nullptr);
        if (fontImageView) vkDestroyImageView(dev, fontImageView, nullptr);
        if (fontImage) vkDestroyImage(dev, fontImage, nullptr);
        if (fontImageMem) vkFreeMemory(dev, fontImageMem, nullptr);
        if (fontDescPool) vkDestroyDescriptorPool(dev, fontDescPool, nullptr);
        if (fontDescLayout) vkDestroyDescriptorSetLayout(dev, fontDescLayout, nullptr);
        for (int i = 0; i < FRAMES; i++) {
            vkUnmapMemory(dev, vbm[i]);
            vkDestroyBuffer(dev, vb[i], nullptr);
            vkFreeMemory(dev, vbm[i], nullptr);
            vkDestroySemaphore(dev, imgAvail[i], nullptr);
            vkDestroyFence(dev, inFlight[i], nullptr);
        }
        destroySwapchainStuff();
        vkDestroyCommandPool(dev, pool, nullptr);
        vkDestroyPipeline(dev, pipe, nullptr);
        vkDestroyPipelineLayout(dev, pl, nullptr);
        vkDestroyRenderPass(dev, rp, nullptr);
        vkDestroyDevice(dev, nullptr);
        vkDestroySurfaceKHR(inst, surf, nullptr);
        vkDestroyInstance(inst, nullptr);
#ifndef __ANDROID__
        glfwDestroyWindow(win);
        glfwTerminate();
#else
        androidPlatformSetWindow(nullptr);
        win = nullptr;
#endif
    }

private:
    static constexpr int FRAMES = 2;
    VkInstance inst{};
    VkSurfaceKHR surf{};
    VkPhysicalDevice phys{};
    VkDevice dev{};
    uint32_t gfxFam = 0, presFam = 0;
    VkQueue gfxQ{}, presQ{};
    VkSwapchainKHR sc{};
    VkFormat scFmt{};
    VkExtent2D ext{};
    std::vector<VkImage> scImgs;
    std::vector<VkImageView> scViews;
    std::vector<VkFramebuffer> fbs;
    std::vector<VkSemaphore> renderDone;
    VkRenderPass rp{};
    VkPipelineLayout pl{};
    VkPipeline pipe{};
    VkCommandPool pool{};
    VkCommandBuffer cmd[FRAMES]{};
    VkSemaphore imgAvail[FRAMES]{};
    VkFence inFlight[FRAMES]{};
    VkBuffer vb[FRAMES]{};
    VkDeviceMemory vbm[FRAMES]{};
    void* vbMap[FRAMES]{};
    size_t maxVerts = 6 * 30000;
    static constexpr int FONT_ATLAS_W = 2048;
    static constexpr int FONT_ATLAS_H = 2048;
    std::vector<uint8_t> fontData;
    stbtt_fontinfo fontInfo{};
    bool fontReady = false;
    float fontEmScale = 1.f;
    float capHeightUnits = 0.f;
    std::unordered_map<uint64_t, CachedGlyph> glyphCache;
    std::vector<uint8_t> fontAtlas;
    uint8_t* fontStaging = nullptr;
    VkBuffer fontStagingBuf{};
    VkDeviceMemory fontStagingMem{};
    int fontPenX = 1, fontPenY = 1, fontShelfH = 0;
    bool fontAtlasDirty = false;
    bool fontAtlasWarningShown = false;
    VkImage fontImage{};
    VkDeviceMemory fontImageMem{};
    VkImageView fontImageView{};
    VkSampler fontSampler{};
    VkDescriptorSetLayout fontDescLayout{};
    VkDescriptorPool fontDescPool{};
    VkDescriptorSet fontDescSet{};
    uint32_t frame = 0, imgIdx = 0;
    bool resized = false;
    bool shadersEnabled = true;
    float frameTime = 0.f, daylight = 1.f, ambientLight = 1.f;
    float playerLightX = 0.f, playerLightY = 0.f;
    float playerLightStrength = 0.f;
    float screenOffsetX = 0.f, screenOffsetY = 0.f, screenZoom = 1.f, screenRotation = 0.f;
    float localCenterX = 0.f, localCenterY = 0.f, localRotation = 0.f;
    float localScaleX = 1.f, localScaleY = 1.f;
    float localShade = 1.f;
    std::vector<Vertex> verts;

    void transformPoint(float& x, float& y) const {
        if (std::fabs(localRotation) > 0.0001f ||
            std::fabs(localScaleX - 1.f) > 0.0001f ||
            std::fabs(localScaleY - 1.f) > 0.0001f) {
            const float dx = (x - localCenterX) * localScaleX;
            const float dy = (y - localCenterY) * localScaleY;
            const float localCosine = std::cos(localRotation);
            const float localSine = std::sin(localRotation);
            x = localCenterX + dx * localCosine - dy * localSine;
            y = localCenterY + dx * localSine + dy * localCosine;
        }
        const float dx = x - W * 0.5f;
        const float dy = y - H * 0.5f;
        const float cosine = std::cos(screenRotation);
        const float sine = std::sin(screenRotation);
        x = W * 0.5f + screenZoom * (dx * cosine - dy * sine) + screenOffsetX;
        y = H * 0.5f + screenZoom * (dx * sine + dy * cosine) + screenOffsetY;
    }

    Color applyAmbient(Color color) const {
        color.r *= ambientLight * (0.82f + 0.18f * ambientLight) * localShade;
        color.g *= ambientLight * (0.88f + 0.12f * ambientLight) * localShade;
        color.b *= ambientLight * (1.f - 0.12f * (1.f - ambientLight)) * localShade;
        return color;
    }

    void createInstance() {
        VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        ai.pApplicationName = "VkJumper";
        ai.apiVersion = VK_API_VERSION_1_0;
#ifdef __ANDROID__
        const char* exts[] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
        };
        constexpr uint32_t cnt = static_cast<uint32_t>(std::size(exts));
#else
        uint32_t cnt = 0;
        const char** exts = glfwGetRequiredInstanceExtensions(&cnt);
#endif
        VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ci.pApplicationInfo = &ai;
        ci.enabledExtensionCount = cnt;
        ci.ppEnabledExtensionNames = exts;
        VK_CHECK(vkCreateInstance(&ci, nullptr, &inst));
    }

    void pickPhysicalDevice() {
        uint32_t n = 0;
        vkEnumeratePhysicalDevices(inst, &n, nullptr);
        if (!n) { std::fprintf(stderr, "No Vulkan devices found. Try: sudo apt install mesa-vulkan-drivers\n"); std::exit(1); }
        std::vector<VkPhysicalDevice> devs(n);
        vkEnumeratePhysicalDevices(inst, &n, devs.data());
        int bestScore = -1;
        for (auto d : devs) {
            uint32_t en = 0;
            vkEnumerateDeviceExtensionProperties(d, nullptr, &en, nullptr);
            std::vector<VkExtensionProperties> ex(en);
            vkEnumerateDeviceExtensionProperties(d, nullptr, &en, ex.data());
            bool hasSwap = false;
            for (auto& e : ex) if (!std::strcmp(e.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) hasSwap = true;
            if (!hasSwap) continue;
            uint32_t qn = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(d, &qn, nullptr);
            std::vector<VkQueueFamilyProperties> qf(qn);
            vkGetPhysicalDeviceQueueFamilyProperties(d, &qn, qf.data());
            int g = -1, p = -1;
            for (uint32_t i = 0; i < qn; i++) {
                if (qf[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) g = (g < 0) ? (int)i : g;
                VkBool32 sup = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(d, i, surf, &sup);
                if (sup) p = (p < 0) ? (int)i : p;
                if ((qf[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && sup) { g = p = (int)i; break; }
            }
            if (g < 0 || p < 0) continue;
            VkPhysicalDeviceProperties pr;
            vkGetPhysicalDeviceProperties(d, &pr);
            int score = (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 1000 : 0;
            if (score > bestScore) { bestScore = score; phys = d; gfxFam = g; presFam = p; }
        }
        if (bestScore < 0) { std::fprintf(stderr, "No suitable GPU\n"); std::exit(1); }
        VkPhysicalDeviceProperties pr;
        vkGetPhysicalDeviceProperties(phys, &pr);
        std::printf("GPU: %s\n", pr.deviceName);
    }

    void createDevice() {
        std::set<uint32_t> fams{gfxFam, presFam};
        float prio = 1.f;
        std::vector<VkDeviceQueueCreateInfo> qis;
        for (auto f : fams) {
            VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            q.queueFamilyIndex = f;
            q.queueCount = 1;
            q.pQueuePriorities = &prio;
            qis.push_back(q);
        }
        const char* de[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        ci.queueCreateInfoCount = (uint32_t)qis.size();
        ci.pQueueCreateInfos = qis.data();
        ci.enabledExtensionCount = 1;
        ci.ppEnabledExtensionNames = de;
        VK_CHECK(vkCreateDevice(phys, &ci, nullptr, &dev));
        vkGetDeviceQueue(dev, gfxFam, 0, &gfxQ);
        vkGetDeviceQueue(dev, presFam, 0, &presQ);
    }

    void createSwapchain() {
        VkSurfaceCapabilitiesKHR caps;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surf, &caps);
        uint32_t fn = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &fn, nullptr);
        std::vector<VkSurfaceFormatKHR> fmts(fn);
        vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &fn, fmts.data());
        VkSurfaceFormatKHR chosen = fmts[0];
        for (auto& f : fmts)
            if (f.format == VK_FORMAT_B8G8R8A8_UNORM && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) chosen = f;
        scFmt = chosen.format;

        int fw, fh;
        glfwGetFramebufferSize(win, &fw, &fh);
        if (caps.currentExtent.width != UINT32_MAX) ext = caps.currentExtent;
        else {
            ext.width = std::clamp<uint32_t>(fw, caps.minImageExtent.width, caps.maxImageExtent.width);
            ext.height = std::clamp<uint32_t>(fh, caps.minImageExtent.height, caps.maxImageExtent.height);
        }
        uint32_t cnt = caps.minImageCount + 1;
        if (caps.maxImageCount > 0 && cnt > caps.maxImageCount) cnt = caps.maxImageCount;

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(phys, surf, &presentModeCount, nullptr);
        std::vector<VkPresentModeKHR> presentModes(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(phys, surf, &presentModeCount, presentModes.data());
        VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
        if (std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_IMMEDIATE_KHR) != presentModes.end())
            presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
        else if (std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_MAILBOX_KHR) != presentModes.end())
            presentMode = VK_PRESENT_MODE_MAILBOX_KHR;

        VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        ci.surface = surf;
        ci.minImageCount = cnt;
        ci.imageFormat = chosen.format;
        ci.imageColorSpace = chosen.colorSpace;
        ci.imageExtent = ext;
        ci.imageArrayLayers = 1;
        ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        uint32_t qf[] = {gfxFam, presFam};
        if (gfxFam != presFam) {
            ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            ci.queueFamilyIndexCount = 2;
            ci.pQueueFamilyIndices = qf;
        } else ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ci.preTransform = (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
            ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
            : caps.currentTransform;
        ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        ci.presentMode = presentMode;
        ci.clipped = VK_TRUE;
        VK_CHECK(vkCreateSwapchainKHR(dev, &ci, nullptr, &sc));

        uint32_t in = 0;
        vkGetSwapchainImagesKHR(dev, sc, &in, nullptr);
        scImgs.resize(in);
        vkGetSwapchainImagesKHR(dev, sc, &in, scImgs.data());
        scViews.resize(in);
        for (uint32_t i = 0; i < in; i++) {
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image = scImgs[i];
            vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
            vi.format = scFmt;
            vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            VK_CHECK(vkCreateImageView(dev, &vi, nullptr, &scViews[i]));
        }
        renderDone.resize(in);
        VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        for (auto& s : renderDone) VK_CHECK(vkCreateSemaphore(dev, &sci, nullptr, &s));
    }

    void createRenderPass() {
        VkAttachmentDescription a{};
        a.format = scFmt;
        a.samples = VK_SAMPLE_COUNT_1_BIT;
        a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        a.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sp{};
        sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sp.colorAttachmentCount = 1;
        sp.pColorAttachments = &ref;
        VkSubpassDependency dep{};
        dep.srcSubpass = VK_SUBPASS_EXTERNAL;
        dep.dstSubpass = 0;
        dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        VkRenderPassCreateInfo ci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        ci.attachmentCount = 1;
        ci.pAttachments = &a;
        ci.subpassCount = 1;
        ci.pSubpasses = &sp;
        ci.dependencyCount = 1;
        ci.pDependencies = &dep;
        VK_CHECK(vkCreateRenderPass(dev, &ci, nullptr, &rp));
    }

    void createFramebuffers() {
        fbs.resize(scViews.size());
        for (size_t i = 0; i < scViews.size(); i++) {
            VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
            fi.renderPass = rp;
            fi.attachmentCount = 1;
            fi.pAttachments = &scViews[i];
            fi.width = ext.width;
            fi.height = ext.height;
            fi.layers = 1;
            VK_CHECK(vkCreateFramebuffer(dev, &fi, nullptr, &fbs[i]));
        }
    }

    static std::vector<char> readFile(const std::string& path) {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f) { std::fprintf(stderr, "Cannot open %s\n", path.c_str()); std::exit(1); }
        size_t sz = (size_t)f.tellg();
        std::vector<char> buf(sz);
        f.seekg(0);
        f.read(buf.data(), sz);
        return buf;
    }

    VkShaderModule loadShader(const std::string& name) {
#ifdef __ANDROID__
        AAssetManager* assets = win->app->activity->assetManager;
        const std::string assetPath = "shaders/" + name;
        AAsset* asset = AAssetManager_open(assets, assetPath.c_str(), AASSET_MODE_BUFFER);
        if (!asset) {
            std::fprintf(stderr, "Could not open Android shader asset %s\n", assetPath.c_str());
            std::exit(1);
        }
        std::vector<char> code(static_cast<std::size_t>(AAsset_getLength(asset)));
        const int bytesRead = AAsset_read(asset, code.data(), code.size());
        AAsset_close(asset);
        if (bytesRead != static_cast<int>(code.size())) {
            std::fprintf(stderr, "Could not read Android shader asset %s\n", assetPath.c_str());
            std::exit(1);
        }
#else
        std::filesystem::path executablePath;
#ifdef _WIN32
        std::vector<wchar_t> path(MAX_PATH);
        for (;;) {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
            if (length == 0)
                throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "GetModuleFileNameW");
            if (length < path.size()) {
                executablePath = std::filesystem::path(std::wstring(path.data(), length));
                break;
            }
            if (path.size() >= 32768)
                throw std::runtime_error("Executable path exceeds the Windows path limit");
            path.resize(std::min(path.size() * 2, static_cast<size_t>(32768)));
        }
#else
        executablePath = std::filesystem::read_symlink("/proc/self/exe");
#endif
        auto dir = executablePath.parent_path() / "shaders";
        auto code = readFile((dir / name).string());
#endif
        VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        ci.codeSize = code.size();
        ci.pCode = reinterpret_cast<const uint32_t*>(code.data());
        VkShaderModule m;
        VK_CHECK(vkCreateShaderModule(dev, &ci, nullptr, &m));
        return m;
    }

    void createPipeline() {
        VkShaderModule vs = loadShader("quad.vert.spv"), fs = loadShader("quad.frag.spv");
        VkPipelineShaderStageCreateInfo st[2]{};
        st[0] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr};
        st[1] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr};

        VkVertexInputBindingDescription bd{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription ad[4] = {
            {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, x)},
            {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, r)},
            {2, 0, VK_FORMAT_R32_SFLOAT, offsetof(Vertex, effect)},
            {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, u)}};
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi.vertexBindingDescriptionCount = 1;
        vi.pVertexBindingDescriptions = &bd;
        vi.vertexAttributeDescriptionCount = 4;
        vi.pVertexAttributeDescriptions = ad;

        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = 1;
        vp.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE;
        rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rs.lineWidth = 1.f;

        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState ba{};
        ba.blendEnable = VK_TRUE;
        ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        ba.colorBlendOp = VK_BLEND_OP_ADD;
        ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        ba.alphaBlendOp = VK_BLEND_OP_ADD;
        ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1;
        cb.pAttachments = &ba;

        VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        ds.dynamicStateCount = 2;
        ds.pDynamicStates = dyn;

        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1;
        pli.pSetLayouts = &fontDescLayout;
        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        pushRange.size = sizeof(float) * 7;
        pli.pushConstantRangeCount = 1;
        pli.pPushConstantRanges = &pushRange;
        VK_CHECK(vkCreatePipelineLayout(dev, &pli, nullptr, &pl));

        VkGraphicsPipelineCreateInfo gi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gi.stageCount = 2;
        gi.pStages = st;
        gi.pVertexInputState = &vi;
        gi.pInputAssemblyState = &ia;
        gi.pViewportState = &vp;
        gi.pRasterizationState = &rs;
        gi.pMultisampleState = &ms;
        gi.pColorBlendState = &cb;
        gi.pDynamicState = &ds;
        gi.layout = pl;
        gi.renderPass = rp;
        gi.subpass = 0;
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gi, nullptr, &pipe));
        vkDestroyShaderModule(dev, vs, nullptr);
        vkDestroyShaderModule(dev, fs, nullptr);
    }

    void createCommands() {
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pi.queueFamilyIndex = gfxFam;
        VK_CHECK(vkCreateCommandPool(dev, &pi, nullptr, &pool));
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = FRAMES;
        VK_CHECK(vkAllocateCommandBuffers(dev, &ai, cmd));
    }

    void createSync() {
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        for (int i = 0; i < FRAMES; i++) {
            VK_CHECK(vkCreateSemaphore(dev, &si, nullptr, &imgAvail[i]));
            VK_CHECK(vkCreateFence(dev, &fi, nullptr, &inFlight[i]));
        }
    }

    uint32_t findMem(uint32_t bits, VkMemoryPropertyFlags props) {
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(phys, &mp);
        for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
            if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & props) == props) return i;
        std::fprintf(stderr, "no suitable memory type\n");
        std::exit(1);
    }

    void createVertexBuffers() {
        VkDeviceSize size = maxVerts * sizeof(Vertex);
        for (int i = 0; i < FRAMES; i++) {
            VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bi.size = size;
            bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
            bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            VK_CHECK(vkCreateBuffer(dev, &bi, nullptr, &vb[i]));
            VkMemoryRequirements mr;
            vkGetBufferMemoryRequirements(dev, vb[i], &mr);
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = mr.size;
            ai.memoryTypeIndex = findMem(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            VK_CHECK(vkAllocateMemory(dev, &ai, nullptr, &vbm[i]));
            VK_CHECK(vkBindBufferMemory(dev, vb[i], vbm[i], 0));
            VK_CHECK(vkMapMemory(dev, vbm[i], 0, size, 0, &vbMap[i]));
        }
    }

    void destroySwapchainStuff() {
        for (auto f : fbs) vkDestroyFramebuffer(dev, f, nullptr);
        for (auto v : scViews) vkDestroyImageView(dev, v, nullptr);
        for (auto s : renderDone) vkDestroySemaphore(dev, s, nullptr);
        fbs.clear(); scViews.clear(); renderDone.clear();
        if (sc) vkDestroySwapchainKHR(dev, sc, nullptr);
        sc = VK_NULL_HANDLE;
    }

    void recreateSwapchain() {
        int fw = 0, fh = 0;
        glfwGetFramebufferSize(win, &fw, &fh);
        while (fw == 0 || fh == 0) {  // minimized
            glfwWaitEvents();
            glfwGetFramebufferSize(win, &fw, &fh);
        }
        vkDeviceWaitIdle(dev);
        destroySwapchainStuff();
        createSwapchain();
        createFramebuffers();
    }
};

// =====================================================================================

Renderer::Renderer() : impl(std::make_unique<Impl>()) {}
Renderer::~Renderer() = default;

void Renderer::init() {
    impl->init();
    win = impl->win;
}
#ifdef __ANDROID__
void Renderer::init(android_app* app) {
    impl->init(app);
    win = impl->win;
}
#endif

bool Renderer::beginFrame() { return impl->beginFrame(); }
void Renderer::endFrame(Color clear) { impl->endFrame(clear); }
void Renderer::quad(float x, float y, float w, float h, Color top, Color bot) {
    impl->quad(x, y, w, h, top, bot);
}
void Renderer::materialQuad(float x, float y, float w, float h, Color top, Color bot,
                            SurfaceMaterial material) {
    impl->materialQuad(x, y, w, h, top, bot, material);
}
void Renderer::background(Color top, Color bot, float time) {
    impl->background(top, bot, time);
}
void Renderer::setShadersEnabled(bool enabled) {
    impl->setShadersEnabled(enabled);
}
void Renderer::setDayNight(float daylight) {
    impl->setDayNight(daylight);
}
void Renderer::setAmbientLighting(float daylight) {
    impl->setAmbientLighting(daylight);
}
void Renderer::setPlayerLight(float x, float y, float strength) {
    impl->setPlayerLight(x, y, strength);
}
void Renderer::setScreenTransform(float offsetX, float offsetY, float zoom, float rotation) {
    impl->setScreenTransform(offsetX, offsetY, zoom, rotation);
}
void Renderer::setLocalRotation(float centerX, float centerY, float rotation) {
    impl->setLocalRotation(centerX, centerY, rotation);
}
void Renderer::setLocalScale(float centerX, float centerY, float scaleX, float scaleY) {
    impl->setLocalScale(centerX, centerY, scaleX, scaleY);
}
void Renderer::setLocalShade(float shade) { impl->setLocalShade(shade); }
void Renderer::clearLocalRotation() { impl->clearLocalRotation(); }
void Renderer::rect(float x, float y, float w, float h, Color color) {
    impl->rect(x, y, w, h, color);
}
void Renderer::materialRect(float x, float y, float w, float h, Color color,
                            SurfaceMaterial material) {
    impl->materialRect(x, y, w, h, color, material);
}
void Renderer::glyphQuad(float x, float y, float w, float h,
                         float u0, float v0, float u1, float v1, Color color) {
    impl->glyphQuad(x, y, w, h, u0, v0, u1, v1, color);
}
void Renderer::drawText(std::string_view text, float x, float y, float pixelSize,
                        float maxWidth, float lineHeight, Color color) {
    impl->drawText(text, x, y, pixelSize, maxWidth, lineHeight, color);
}
float Renderer::measureText(std::string_view text, float pixelSize) const {
    return impl->measureText(text, pixelSize);
}
void Renderer::cleanup() { impl->cleanup(); }
