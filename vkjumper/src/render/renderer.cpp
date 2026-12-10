#ifndef __ANDROID__
#define GLFW_INCLUDE_VULKAN
#endif
#include "renderer.h"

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
#include <system_error>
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
        createPipeline();
        createCommands();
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
    void rect(float x, float y, float w, float h, Color c) { quad(x, y, w, h, c, c); }
    void materialRect(float x, float y, float w, float h, Color color,
                      SurfaceMaterial material) {
        materialQuad(x, y, w, h, color, color, material);
    }

    void cleanup() {
        vkDeviceWaitIdle(dev);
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
    size_t maxVerts = 6 * 14000;
    uint32_t frame = 0, imgIdx = 0;
    bool resized = false;
    bool shadersEnabled = true;
    float frameTime = 0.f, daylight = 1.f, ambientLight = 1.f;
    float playerLightX = 0.f, playerLightY = 0.f;
    float playerLightStrength = 0.f;
    float screenOffsetX = 0.f, screenOffsetY = 0.f, screenZoom = 1.f, screenRotation = 0.f;
    std::vector<Vertex> verts;

    void transformPoint(float& x, float& y) const {
        const float dx = x - W * 0.5f;
        const float dy = y - H * 0.5f;
        const float cosine = std::cos(screenRotation);
        const float sine = std::sin(screenRotation);
        x = W * 0.5f + screenZoom * (dx * cosine - dy * sine) + screenOffsetX;
        y = H * 0.5f + screenZoom * (dx * sine + dy * cosine) + screenOffsetY;
    }

    Color applyAmbient(Color color) const {
        color.r *= ambientLight * (0.82f + 0.18f * ambientLight);
        color.g *= ambientLight * (0.88f + 0.12f * ambientLight);
        color.b *= ambientLight * (1.f - 0.12f * (1.f - ambientLight));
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
void Renderer::rect(float x, float y, float w, float h, Color color) {
    impl->rect(x, y, w, h, color);
}
void Renderer::materialRect(float x, float y, float w, float h, Color color,
                            SurfaceMaterial material) {
    impl->materialRect(x, y, w, h, color, material);
}
void Renderer::cleanup() { impl->cleanup(); }
