// VkJumper - explore a big world to the destination flag; platforms rise forever, camera follows you.
// Controls: A/D or arrows move | Space/W/Up jump | S/Down drop through
//           R respawn (costs a life) | Enter retry after Game Over | Esc quit
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <string>
#include <vector>

#define VK_CHECK(x)                                                                   \
    do {                                                                              \
        VkResult _r = (x);                                                            \
        if (_r != VK_SUCCESS) {                                                       \
            std::fprintf(stderr, "Vulkan error %d at %s:%d\n", (int)_r, __FILE__, __LINE__); \
            std::exit(1);                                                             \
        }                                                                             \
    } while (0)

static constexpr float W = 1444.f, H = 900.f;  // logical resolution (letterboxed)
static constexpr bool FULLSCREEN = true;

// =====================================================================================
//  Renderer: minimal Vulkan 2D coloured-quad batcher
// =====================================================================================
struct Color { float r, g, b, a; };
struct Vertex { float x, y; float r, g, b, a; };

class Renderer {
public:
    GLFWwindow* win = nullptr;

    void init() {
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
            ((Renderer*)glfwGetWindowUserPointer(w))->resized = true;
        });
        createInstance();
        VK_CHECK(glfwCreateWindowSurface(inst, win, nullptr, &surf));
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
    void quad(float x, float y, float w, float h, Color top, Color bot) {
        if (verts.size() + 6 > maxVerts) return;
        auto V = [&](float px, float py, Color c) {
            return Vertex{px / W * 2.f - 1.f, py / H * 2.f - 1.f, c.r, c.g, c.b, c.a};
        };
        Vertex a = V(x, y, top), b = V(x + w, y, top), c = V(x + w, y + h, bot), d = V(x, y + h, bot);
        verts.insert(verts.end(), {a, b, c, a, c, d});
    }
    void rect(float x, float y, float w, float h, Color c) { quad(x, y, w, h, c, c); }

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
        glfwDestroyWindow(win);
        glfwTerminate();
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
    std::vector<Vertex> verts;

    void createInstance() {
        VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        ai.pApplicationName = "VkJumper";
        ai.apiVersion = VK_API_VERSION_1_0;
        uint32_t cnt = 0;
        const char** exts = glfwGetRequiredInstanceExtensions(&cnt);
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
        ci.preTransform = caps.currentTransform;
        ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;  // vsync, always available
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
        auto dir = std::filesystem::read_symlink("/proc/self/exe").parent_path() / "shaders";
        auto code = readFile((dir / name).string());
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
        VkVertexInputAttributeDescription ad[2] = {
            {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, x)},
            {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, r)}};
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi.vertexBindingDescriptionCount = 1;
        vi.pVertexBindingDescriptions = &bd;
        vi.vertexAttributeDescriptionCount = 2;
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
//  Game: a BIG world. Travel from the start island to the destination flag.
//        Platforms rise forever (stand still and the ceiling spikes get you, fall and the
//        lava does). Jumpers hunt you. The camera only follows the player.
// =====================================================================================
static constexpr float G = 1900.f;         // gravity
static constexpr float JUMP_V = 760.f;     // ~152 px jump
static constexpr float SPRING_V = 1150.f;  // spring platform (~348 px)
static constexpr float P_SPEED = 300.f;
static constexpr float WH = 2000.f;        // world height (world y is up)
static constexpr float CEIL_Y = WH - 18.f; // spikes
static constexpr float LAVA_Y = 12.f;      // lava top
static constexpr float SAFE_Y = 200.f;     // height of start/destination islands
static constexpr float ISLAND_W = 420.f;
static constexpr float SEG_W = 633.f;      // width of one platform column
static constexpr int PER = 23;             // platforms per column
static constexpr float PI_F = 3.14159265f;

enum PType { P_NORMAL, P_BROKEN, P_SPRING, P_TELEPORT, P_ICE, P_CONVEYOR, P_BLINK, P_SPIKE, P_MOVING };

struct Platform {
    float x = 0, y = 0, oldY = 0, w = 100;  // y = top surface
    PType t = P_NORMAL;
    float baseX = 0, amp = 0, spd = 1, phase = 0;
    float dx = 0, carry = 0;
    float timer = 0, tcool = 0, flash = 0, alpha = 1.f;
    int state = 0;            // broken: 0 ok, 1 cracking, 2 fallen
    int seg = -1;             // column index (-1 = fixed island)
    bool fixed = false, stood = false, solid = true, coin = false;
};

struct Actor {
    float x = 0, y = 0;  // x = centre, y = feet
    float vx = 0, vy = 0;
    float w = 28, h = 40;
    bool grounded = false;
    int ground = -1;
    float drop = 0;
};

struct Jumper {
    Actor a;
    float delay = 0, stun = 0, seed = 0;
};

class Game {
public:
    GLFWwindow* win = nullptr;
    void init(GLFWwindow* w) { win = w; newGame(); }

    void input() {
        auto K = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };
        left = K(GLFW_KEY_A) || K(GLFW_KEY_LEFT);
        right = K(GLFW_KEY_D) || K(GLFW_KEY_RIGHT);
        bool j = K(GLFW_KEY_SPACE) || K(GLFW_KEY_W) || K(GLFW_KEY_UP);
        bool d = K(GLFW_KEY_S) || K(GLFW_KEY_DOWN);
        bool r = K(GLFW_KEY_R), e = K(GLFW_KEY_ENTER);
        if (j && !jumpHeld) jumpEdge = true;
        if (d && !downHeld) downEdge = true;
        if (r && !rHeld) rEdge = true;
        if (e && !enterHeld) enterEdge = true;
        jumpHeld = j; downHeld = d; rHeld = r; enterHeld = e;
        if (K(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(win, GLFW_TRUE);
    }

    void step(float dt) {
        time += dt;
        titleTimer -= dt;
        levelFlash = std::max(0.f, levelFlash - dt);
        if (over) {
            if (enterEdge) newGame();
            clearEdges();
            return;
        }
        if (rEdge && !arrived) loseLife();
        updatePlatforms(dt);
        updatePlayer(dt);
        if (!over && !arrived) {
            for (auto& j : jumpers) updateJumper(j, dt);
            collidePlayerJumpers();
            updateCoins();
            if (pl.grounded && pl.ground == 1) {  // reached the destination island
                arrived = true; arrivedTimer = 2.6f; bonus += 100 * level; invuln = 99.f;
            }
        } else if (arrived) {
            arrivedTimer -= dt;
            if (arrivedTimer <= 0) loadLevel(level + 1);
        }
        score = bonus;
        if (invuln > 0 && !arrived) invuln -= dt;
        // camera follows the player only
        float tx = std::clamp(pl.x - W * 0.42f + faceDir * 60.f, 0.f, worldW - W);
        float ty = std::clamp(pl.y - 330.f, 0.f, WH - H);
        float k = 1.f - std::exp(-5.f * dt);
        camX += (tx - camX) * k;
        camY += (ty - camY) * k;
        clearEdges();
    }

    Color clearColor() const { return {0.05f, 0.05f, 0.1f, 1}; }

    void updateTitle() {
        char buf[300];
        float prog = std::clamp(pl.x / plats[1].x, 0.f, 1.f) * 100.f;
        if (over)
            std::snprintf(buf, sizeof buf, "VkJumper | GAME OVER - Score %d (reached level %d) | press ENTER to retry", score, level);
        else if (arrived)
            std::snprintf(buf, sizeof buf, "VkJumper | DESTINATION REACHED! Level %d complete | Score %d", level, score);
        else
            std::snprintf(buf, sizeof buf, "VkJumper | Level %d | Lives %d | Score %d | Journey %d%% | %s",
                          level, lives, score, (int)prog, titleTimer > 0 ? featureText(level) : "Head right to the flag!");
        glfwSetWindowTitle(win, buf);
    }

    // ------------------------------------------------------------------ drawing
    void draw(Renderer& R) {
        float hue = level * 0.8f;
        Color top{0.10f + 0.08f * std::sin(hue), 0.10f + 0.08f * std::sin(hue + 2.f), 0.26f + 0.10f * std::sin(hue + 4.f), 1};
        Color bot{top.r + 0.22f, top.g + 0.16f, top.b + 0.14f, 1};
        R.quad(0, 0, W, H, top, bot);
        // parallax hills
        float span = 32 * 80.f;
        for (int i = 0; i < 32; i++) {
            float bx = std::fmod(i * 80.f - camX * 0.25f, span);
            if (bx < 0) bx += span;
            bx -= 80.f;
            float bh = 90.f + (float)((i * 37) % 160);
            float by = H + camY * 0.2f - bh + 40.f;
            R.rect(bx, by, 70, bh + 300, {top.r * 0.55f, top.g * 0.55f, top.b * 0.65f, 1});
        }
        // rising lines show the world is moving up
        //float off = std::fmod(scroll, 90.f);
        //for (int i = -2; i < 14; i++) R.rect(0, SY(i * 90.f + off), W, 2, {1, 1, 1, 0.05f});

        // world edges
        if (camX < 0) R.rect(0, 0, -camX, H, {0, 0, 0, 1});
        float rightEdge = worldW - camX;
        if (rightEdge < W) R.rect(rightEdge, 0, W - rightEdge, H, {0.02f, 0.02f, 0.05f, 1});

        // destination beacon
        const Platform& d = plats[1];
        float bx = d.x + d.w * 0.5f - camX;
        if (bx > -100 && bx < W + 100) R.quad(bx - 30, 0, 60, H, {1.f, 0.9f, 0.3f, 0.0f}, {1.f, 0.9f, 0.3f, 0.22f});

        for (auto& p : plats) drawPlatform(R, p);
        for (auto& p : plats) {
            if (!p.coin || !p.solid) continue;
            float cx = p.x + p.w * 0.5f - camX, cy = SY(p.y + 55.f);
            if (cx < -20 || cx > W + 20 || cy < -20 || cy > H + 20) continue;
            float s = 7.f + 2.f * std::sin(time * 6.f + p.x);
            R.rect(cx - s, cy - 9, s * 2, 18, {1.f, 0.85f, 0.15f, 1});
            R.rect(cx - s * 0.5f, cy - 5, s, 10, {1.f, 0.96f, 0.6f, 1});
        }
        // flag
        float gx = bx, gy = SY(d.y);
        R.rect(gx - 2, gy - 100, 4, 100, {0.95f, 0.95f, 0.95f, 1});
        R.rect(gx + 2, gy - 100, 40 + std::sin(time * 5.f) * 3.f, 26, {1.f, 0.82f, 0.1f, 1});

        for (auto& j : jumpers) drawJumper(R, j);
        drawPlayer(R);

        // ceiling spikes + danger glow
        float cy0 = SY(WH);
        if (cy0 > -30) {
            float x0 = std::floor(camX / 40.f) * 40.f;
            for (float x = x0; x < camX + W + 40; x += 40.f) {
                float sx = x - camX;
                Color c{0.85f, 0.88f, 0.95f, 1};
                R.rect(sx + 2, cy0 - 40, 36, 40, {0.2f, 0.2f, 0.28f, 1});
                R.rect(sx + 2, cy0, 36, 5, c); R.rect(sx + 8, cy0 + 5, 24, 5, c);
                R.rect(sx + 14, cy0 + 10, 12, 5, c); R.rect(sx + 18, cy0 + 15, 4, 4, c);
            }
            R.rect(0, 0, W, std::max(0.f, cy0), {0.2f, 0.2f, 0.28f, 1});
        }
        float danger = std::clamp((pl.y + pl.h - (WH - 170.f)) / 170.f, 0.f, 1.f);
        if (danger > 0) R.quad(0, std::max(0.f, cy0), W, 170, {1.f, 0.1f, 0.1f, 0.5f * danger}, {1.f, 0.1f, 0.1f, 0.f});
        // lava
        float ly = SY(LAVA_Y) + std::sin(time * 4.f) * 3.f;
        if (ly < H) R.quad(0, ly - 14, W, H - ly + 14, {1.f, 0.45f, 0.1f, 0.95f}, {0.8f, 0.1f, 0.05f, 1});

        drawHUD(R);
        if (over) {
            R.rect(0, 0, W, H, {0.6f, 0.05f, 0.05f, 0.45f});
            for (int i = 0; i < 5; i++) R.rect(W / 2 - 150 + i * 64, H / 2 - 20, 40, 40, {1, 1, 1, 0.9f});
        }
        if (arrived) R.rect(0, 0, W, H, {0.2f, 1.f, 0.4f, 0.15f});
        if (levelFlash > 0) R.rect(0, 0, W, H, {1, 1, 1, 0.25f * levelFlash});
    }

private:
    bool left = false, right = false, jumpHeld = false, downHeld = false, rHeld = false, enterHeld = false;
    bool jumpEdge = false, downEdge = false, rEdge = false, enterEdge = false;
    void clearEdges() { jumpEdge = downEdge = rEdge = enterEdge = false; }

    std::mt19937 rng{std::random_device{}()};
    float rf(float a, float b) { return a + (b - a) * (rng() / 4294967296.0f); }

    std::vector<Platform> plats;  // [0]=start island, [1]=destination, then PER per column
    std::vector<Jumper> jumpers;
    Actor pl;
    float worldW = 6000.f, camX = 0, camY = 0;
    float coyote = 0, jbuf = 0, invuln = 0, arrivedTimer = 0;
    int airJumps = 0, maxAirJumps = 0, faceDir = 1, nSeg = 0;
    bool jumping = false, over = false, arrived = false;
    float time = 0, titleTimer = 0, scroll = 0, levelFlash = 0;
    int level = 1, lives = 3, score = 0, bonus = 0, totalCoins = 0;

    float SY(float wy) const { return H - (wy - camY); }
    float riseSpeed() const { return std::min(105.f, 28.f + 6.f * level); }

    static const char* featureText(int lv) {
        switch (lv) {
            case 1: return "Explore to the flag! Platforms rise - avoid ceiling & lava. Stomp Jumpers.";
            case 2: return "NEW: broken platforms (cracked tan) - they fall after you step";
            case 3: return "NEW: spring platforms (pink) - jump much higher";
            case 4: return "NEW: teleport platforms (cyan) - land to warp to another one";
            case 5: return "NEW: icy platforms + DOUBLE JUMP unlocked";
            case 6: return "NEW: conveyor platforms (orange) push you sideways";
            case 7: return "NEW: blinking platforms (purple)";
            case 8: return "NEW: spiked platforms (red) - do NOT land!";
            case 9: return "NEW: moving platforms (blue)";
            default: return "Bigger world, faster platforms, more Jumpers!";
        }
    }

    void newGame() {
        level = 1; lives = 3; bonus = 0; score = 0; totalCoins = 0; over = false;
        loadLevel(9);
    }

    int jumperTarget() const { return std::min(5, 1 + (level - 1) / 2); }

    // ------------------------------------------------------------------ level setup
    void loadLevel(int lv) {
        level = lv;
        arrived = false; invuln = 0; scroll = 0; titleTimer = 9.f; levelFlash = 1.f;
        maxAirJumps = (lv >= 5) ? 1 : 0;
        nSeg = (int)((std::min(16000.f, 5000.f + 1400.f * lv) - 2 * ISLAND_W) / SEG_W);
        worldW = 2 * ISLAND_W + nSeg * SEG_W;
        plats.assign(2 + nSeg * PER, Platform());
        Platform& s = plats[0];
        s.x = s.baseX = 0; s.y = s.oldY = SAFE_Y; s.w = ISLAND_W; s.fixed = true;
        Platform& d = plats[1];
        d.x = d.baseX = worldW - ISLAND_W; d.y = d.oldY = SAFE_Y; d.w = ISLAND_W; d.fixed = true;
        for (int sg = 0; sg < nSeg; sg++) {
            float y = WH - 50.f;
            for (int k = 0; k < PER; k++) {
                spawnPlatform(plats[2 + sg * PER + k], y, sg);
                y -= rf(60.f, 105.f);
            }
        }
        pl = Actor();
        pl.x = 250.f; pl.y = SAFE_Y; pl.grounded = true; pl.ground = 0;
        faceDir = 1;
        jumpers.clear();
        for (int k = 0; k < jumperTarget(); k++) {
            Jumper j; j.seed = (float)k;
            j.a.x = 30.f + k * 24.f; j.a.y = SAFE_Y; j.a.grounded = true; j.a.ground = 0;
            j.delay = std::max(1.5f, 3.6f - 0.15f * lv) + k * 1.1f;
            jumpers.push_back(j);
        }
        jumpers.clear();
        camX = std::clamp(pl.x - W * 0.42f, 0.f, worldW - W);
        camY = std::clamp(pl.y - 330.f, 0.f, WH - H);
    }

    void spawnPlatform(Platform& p, float y, int sg) {
        p = Platform();
        p.seg = sg;
        p.y = p.oldY = y;
        float x0 = ISLAND_W + sg * SEG_W;
        p.w = rf(110.f, std::max(90.f, 220.f - level * 7.f));
        p.x = p.baseX = x0 + rf(0.f, SEG_W - p.w);

        std::vector<PType> avail;
        if (level >= 2) avail.push_back(P_BROKEN);
        if (level >= 3) avail.push_back(P_SPRING);
        if (level >= 4) avail.push_back(P_TELEPORT);
        if (level >= 5) avail.push_back(P_ICE);
        if (level >= 6) avail.push_back(P_CONVEYOR);
        if (level >= 7) avail.push_back(P_BLINK);
        if (level >= 8) avail.push_back(P_SPIKE);
        if (level >= 9) avail.push_back(P_MOVING);

        PType t = P_NORMAL;
        if (!avail.empty() && rf(0, 1) < std::min(0.6f, 0.15f + 0.05f * level)) t = avail[rng() % avail.size()];
        if (level >= 4 && t != P_TELEPORT) {  // teleports like company
            int tele = 0;
            for (int s2 = std::max(0, sg - 3); s2 <= std::min(nSeg - 1, sg + 3); s2++)
                for (int k = 0; k < PER; k++) {
                    size_t id = 2 + (size_t)s2 * PER + k;
                    if (id < plats.size() && plats[id].t == P_TELEPORT && &plats[id] != &p) tele++;
                }
            if (tele < 2 && rf(0, 1) < 0.08f) t = P_TELEPORT;
        }
        p.t = t;
        switch (t) {
            case P_CONVEYOR: p.carry = (rf(0, 1) < 0.5f ? -1.f : 1.f) * rf(110.f, 170.f); break;
            case P_BLINK: p.phase = rf(0.f, 3.f); break;
            case P_MOVING: {
                p.amp = std::min(70.f, (SEG_W - p.w) * 0.5f);
                p.baseX = x0 + SEG_W * 0.5f - p.w * 0.5f;
                p.x = p.baseX;
                p.spd = rf(0.9f, 1.6f); p.phase = rf(0.f, 2 * PI_F);
            } break;
            default: break;
        }
        p.coin = (t != P_SPIKE && rf(0, 1) < 0.30f);
    }

    void updatePlatforms(float dt) {
        float rise = riseSpeed();
        scroll += rise * dt;
        for (auto& p : plats) {
            p.oldY = p.y;
            p.dx = 0;
            p.tcool -= dt; p.flash -= dt;
            if (p.fixed) continue;
            p.y += rise * dt;
            switch (p.t) {
                case P_MOVING: {
                    float nx = p.baseX + std::sin(time * p.spd + p.phase) * p.amp;
                    p.dx = nx - p.x; p.x = nx;
                } break;
                case P_BROKEN:
                    if (p.state == 0) { if (p.stood) { p.state = 1; p.timer = 0.35f; } }
                    else if (p.state == 1) { p.timer -= dt; if (p.timer <= 0) { p.state = 2; p.timer = 0; p.solid = false; } }
                    else p.timer += dt;
                    break;
                case P_BLINK: {
                    float c = std::fmod(time + p.phase, 3.2f);
                    p.solid = c < 2.2f;
                    p.alpha = p.solid ? ((c > 1.7f && std::fmod(c, 0.16f) < 0.08f) ? 0.45f : 1.f) : 0.15f;
                } break;
                default: break;
            }
            p.stood = false;
        }
        // platforms that reach the top start again from the bottom of their column
        for (size_t i = 2; i < plats.size(); i++) {
            Platform& p = plats[i];
            if (p.y > WH + 30.f) {
                size_t base = 2 + (size_t)p.seg * PER;
                float lowest = 1e9f;
                for (size_t k = base; k < base + PER; k++) if (k != i) lowest = std::min(lowest, plats[k].y);
                spawnPlatform(p, lowest - rf(60.f, 105.f), p.seg);
            }
        }
    }

    // ------------------------------------------------------------------ physics
    void physics(Actor& a, float dt, bool& bounced) {
        if (a.grounded && a.ground >= 0) {
            const Platform& p = plats[a.ground];
            a.x += p.dx + p.carry * dt;
            a.y = p.y;
        }
        float prevBottom = a.y;
        a.vy -= G * dt;
        if (a.vy < -1400.f) a.vy = -1400.f;
        a.x += a.vx * dt;
        a.y += a.vy * dt;
        a.x = std::clamp(a.x, a.w * 0.5f, worldW - a.w * 0.5f);
        if (a.drop > 0) a.drop -= dt;
        a.grounded = false; a.ground = -1;
        if (a.vy <= 0 && a.drop <= 0) {
            int bi = -1; float bt = -1e9f;
            for (int i = 0; i < (int)plats.size(); i++) {
                const Platform& p = plats[i];
                if (!p.solid) continue;
                if (a.x + a.w * 0.4f > p.x && a.x - a.w * 0.4f < p.x + p.w)
                    if (prevBottom >= p.oldY - 1.f && a.y <= p.y && p.y > bt) { bt = p.y; bi = i; }
            }
            if (bi >= 0) {
                a.y = bt; a.vy = 0; a.grounded = true; a.ground = bi;
                plats[bi].stood = true;
                if (plats[bi].t == P_SPRING) {
                    a.vy = SPRING_V; a.grounded = false; a.ground = -1; bounced = true;
                    plats[bi].flash = 0.25f;
                }
            }
        }
    }

    static float approach(float v, float target, float d) {
        return v < target ? std::min(v + d, target) : std::max(v - d, target);
    }

    void tryTeleport(Actor& a, int idx) {
        Platform& src = plats[idx];
        if (src.tcool > 0) return;
        std::vector<int> c;
        for (int i = 2; i < (int)plats.size(); i++) {
            const Platform& q = plats[i];
            if (i != idx && q.t == P_TELEPORT && q.solid && q.tcool <= 0 && q.y > 80.f && q.y < WH - 260.f &&
                std::fabs(q.x - src.x) < 2000.f && std::fabs(q.x - src.x) > 250.f) c.push_back(i);
        }
        if (c.empty()) return;
        int d = c[rng() % c.size()];
        Platform& dst = plats[d];
        a.x = dst.x + dst.w * 0.5f; a.y = dst.y; a.vy = 0; a.vx = 0;
        a.grounded = true; a.ground = d;
        src.tcool = dst.tcool = 1.0f;
        src.flash = dst.flash = 0.4f;
    }

    void updatePlayer(float dt) {
        float in = (right ? 1.f : 0.f) - (left ? 1.f : 0.f);
        if (in != 0) faceDir = in > 0 ? 1 : -1;
        bool ice = pl.grounded && pl.ground >= 0 && plats[pl.ground].t == P_ICE;
        float acc = pl.grounded ? (ice ? 320.f : 3400.f) : 2400.f;
        pl.vx = approach(pl.vx, in * P_SPEED, acc * dt);

        if (pl.grounded) { coyote = 0.10f; airJumps = maxAirJumps; jumping = false; }
        else coyote -= dt;
        if (jumpEdge) jbuf = 0.10f; else jbuf -= dt;

        if (downEdge && pl.grounded) { pl.drop = 0.25f; pl.grounded = false; pl.ground = -1; coyote = 0; }
        if (jbuf > 0 && coyote > 0) {
            pl.vy = JUMP_V; coyote = 0; jbuf = 0; jumping = true;
            pl.grounded = false; pl.ground = -1;
        } else if (jumpEdge && coyote <= 0 && airJumps > 0) {
            pl.vy = JUMP_V * 0.92f; airJumps--; jumping = true;
        }
        if (!jumpHeld && jumping && pl.vy > 330.f) pl.vy = 330.f;

        bool wasG = pl.grounded, bounced = false;
        physics(pl, dt, bounced);
        if (bounced) jumping = false;

        if (pl.grounded && pl.ground >= 0) {
            Platform& p = plats[pl.ground];
            if (p.t == P_TELEPORT && !wasG) tryTeleport(pl, pl.ground);
            if (p.t == P_SPIKE && invuln <= 0) { loseLife(); return; }
        }
        if (pl.y + pl.h > CEIL_Y) { loseLife(); return; }
        if (pl.y < LAVA_Y) { loseLife(); return; }
    }

    // ------------------------------------------------------------------ jumper AI
    bool groundAhead(float x, float y) const {
        for (auto& p : plats)
            if (p.solid && x >= p.x && x <= p.x + p.w && p.y <= y + 6.f && p.y >= y - 80.f) return true;
        return false;
    }
    bool platformReachableUp(const Actor& a, int dir) const {
        float x0 = a.x, x1 = a.x + dir * 210.f;
        float lo = std::min(x0, x1) - 20.f, hi = std::max(x0, x1) + 20.f;
        for (auto& p : plats)
            if (p.solid && p.y > a.y + 18.f && p.y < a.y + 135.f && p.x < hi && p.x + p.w > lo) return true;
        return false;
    }

    // put a jumper on a platform a few hundred px behind the player
    void respawnJumper(Jumper& j, float delay) {
        std::vector<int> c;
        for (int i = 0; i < (int)plats.size(); i++) {
            const Platform& p = plats[i];
            float cx = p.x + p.w * 0.5f;
            if (p.solid && p.state == 0 && cx < pl.x - 450.f && cx > pl.x - 1000.f && p.y > 40.f && p.y < WH - 320.f) c.push_back(i);
        }
        int idx = 0;
        if (!c.empty()) idx = c[rng() % c.size()];
        j.a = Actor();
        j.a.x = plats[idx].x + rf(0.2f, 0.8f) * plats[idx].w;
        j.a.y = plats[idx].y;
        j.a.grounded = true; j.a.ground = idx;
        j.delay = delay; j.stun = 0;
    }

    void updateJumper(Jumper& j, float dt) {
        Actor& a = j.a;
        bool b = false;
        if (j.delay > 0) {
            j.delay -= dt; a.vx = 0;
            physics(a, dt, b);
            if (a.y + a.h > CEIL_Y || a.y < LAVA_Y) respawnJumper(j, 1.5f);
            return;
        }
        float speed = std::min(320.f, 205.f + level * 13.f);
        if (j.stun > 0) {
            j.stun -= dt; a.vx = 0;
            physics(a, dt, b);
        } else {
            float dx = pl.x - a.x;
            int dir = std::fabs(dx) < 10.f ? 0 : (dx > 0 ? 1 : -1);
            bool ice = a.grounded && a.ground >= 0 && plats[a.ground].t == P_ICE;
            float target = dir * speed * (0.92f + 0.08f * std::sin(time + j.seed));
            a.vx = approach(a.vx, target, (ice ? 300.f : 3000.f) * dt);

            if (a.grounded) {
                bool nearCeil = a.y > WH - 240.f;
                bool wantDown = nearCeil || pl.y < a.y - 50.f;
                bool doJump = false;
                if (wantDown && (nearCeil || std::fabs(dx) < 60.f)) {
                    a.drop = 0.28f; a.grounded = false; a.ground = -1;
                } else {
                    if (dir != 0 && !wantDown && !groundAhead(a.x + dir * (a.w * 0.5f + 8.f), a.y)) doJump = true;
                    if (!doJump && pl.y > a.y + 30.f && platformReachableUp(a, dir == 0 ? 1 : dir)) doJump = true;
                    if (doJump) { a.vy = JUMP_V * 0.97f; a.grounded = false; a.ground = -1; }
                }
            }
            physics(a, dt, b);
        }
        // died on spikes/lava, or fell too far behind: come back behind the player
        if (a.y + a.h > CEIL_Y || a.y < LAVA_Y) respawnJumper(j, 1.5f);
        else if (std::fabs(pl.x - a.x) > 1700.f) respawnJumper(j, 0.8f);
    }

    // ------------------------------------------------------------------ interactions
    void collidePlayerJumpers() {
        for (auto& j : jumpers) {
            if (j.delay > 0 || j.stun > 0) continue;
            if (std::fabs(pl.x - j.a.x) > (pl.w + j.a.w) * 0.42f) continue;
            if (pl.y > j.a.y + j.a.h + 4.f || pl.y + pl.h < j.a.y) continue;
            if (pl.vy < 0 && pl.y > j.a.y + j.a.h * 0.45f) {  // stomp!
                j.stun = std::max(1.6f, 3.2f - 0.15f * level);
                pl.vy = 640.f; pl.grounded = false; pl.ground = -1; jumping = false;
                airJumps = maxAirJumps;
                bonus += 100;
            } else if (invuln <= 0) {
                loseLife();
                return;
            }
        }
    }

    void loseLife() {
        lives--;
        if (lives <= 0) { over = true; return; }
        // respawn on the closest safe, flat platform (keeps your progress in the world)
        int best = -1; float bc = 1e9f;
        for (int i = 0; i < (int)plats.size(); i++) {
            const Platform& p = plats[i];
            if (!p.solid || p.t != P_NORMAL || !(p.fixed || (p.y > 180.f && p.y < 560.f))) continue;
            float cost = std::fabs(p.x + p.w * 0.5f - pl.x) + 0.4f * std::fabs(p.y - 330.f) - 0.2f * p.w;
            if (cost < bc) { bc = cost; best = i; }
        }
        if (best < 0) best = 0;
        const Platform& p = plats[best];
        pl.x = p.x + p.w * 0.5f; pl.y = p.y; pl.vx = pl.vy = 0;
        pl.grounded = true; pl.ground = best; pl.drop = 0;
        invuln = 2.5f;
    }

    void updateCoins() {
        for (auto& p : plats) {
            if (!p.coin || !p.solid) continue;
            float cx = p.x + p.w * 0.5f, cy = p.y + 55.f;
            if (std::fabs(pl.x - cx) < 26.f && std::fabs(pl.y + pl.h * 0.5f - cy) < 34.f) {
                p.coin = false; bonus += 20; totalCoins++;
                if (totalCoins % 20 == 0 && lives < 6) lives++;
            }
        }
    }

    // ------------------------------------------------------------------ drawing bits
    void drawPlatform(Renderer& R, const Platform& p) {
        float sx = p.x - camX;
        if (sx > W + 10 || sx + p.w < -10) return;
        float sy = SY(p.y);
        if (sy < -20 || sy > H + 20) return;
        Color top, body;
        switch (p.t) {
            case P_NORMAL: top = {0.35f, 0.80f, 0.40f, 1}; body = {0.36f, 0.26f, 0.18f, 1}; break;
            case P_BROKEN: top = {0.90f, 0.72f, 0.40f, 1}; body = {0.58f, 0.42f, 0.26f, 1}; break;
            case P_SPRING: top = {1.00f, 0.42f, 0.82f, 1}; body = {0.62f, 0.15f, 0.52f, 1}; break;
            case P_TELEPORT: top = {0.30f, 1.00f, 0.95f, 1}; body = {0.10f, 0.45f, 0.55f, 1}; break;
            case P_ICE: top = {0.88f, 0.98f, 1.00f, 1}; body = {0.50f, 0.76f, 0.92f, 1}; break;
            case P_CONVEYOR: top = {1.00f, 0.65f, 0.20f, 1}; body = {0.45f, 0.30f, 0.15f, 1}; break;
            case P_BLINK: top = {0.82f, 0.52f, 1.00f, 1}; body = {0.42f, 0.26f, 0.64f, 1}; break;
            case P_SPIKE: top = {0.90f, 0.20f, 0.20f, 1}; body = {0.35f, 0.10f, 0.12f, 1}; break;
            default: top = {0.40f, 0.72f, 1.00f, 1}; body = {0.20f, 0.30f, 0.62f, 1}; break;
        }
        if (p.fixed) { top = {1.f, 0.85f, 0.25f, 1}; body = {0.45f, 0.35f, 0.15f, 1}; }
        float a = 1.f, jx = 0.f, jy = 0.f;
        if (p.t == P_BLINK) a = p.alpha;
        if (p.t == P_BROKEN) {
            if (p.state == 1) jx = std::sin(time * 90.f) * 2.5f;
            if (p.state == 2) { a = std::max(0.f, 1.f - p.timer * 1.6f); jy = 400.f * p.timer * p.timer; }
            if (a <= 0.f) return;
        }
        if (p.flash > 0 && p.t == P_TELEPORT) top = {1, 1, 1, 1};
        top.a = a; body.a = a;
        sx += jx; sy += jy;
        R.rect(sx, sy, p.w, 6, top);
        R.rect(sx, sy + 6, p.w, p.fixed ? 40.f : 12.f, body);
        switch (p.t) {
            case P_BROKEN:
                for (float x = 12; x < p.w - 6; x += 30) { R.rect(sx + x, sy + 7, 3, 10, {0.2f, 0.12f, 0.05f, a}); R.rect(sx + x + 3, sy + 12, 5, 3, {0.2f, 0.12f, 0.05f, a}); }
                break;
            case P_SPRING:
                for (float x = 8; x < p.w - 8; x += 18) R.rect(sx + x, sy + 8, 6, 8, {1, 0.85f, 0.95f, a});
                if (p.flash > 0) R.rect(sx, sy - 6 * (p.flash / 0.25f), p.w, 4, {1, 0.6f, 0.9f, a});
                break;
            case P_TELEPORT:
                for (float x = 10; x < p.w - 10; x += 22) {
                    float k = 0.5f + 0.5f * std::sin(time * 6.f + x * 0.3f);
                    R.rect(sx + x, sy - 3 - 6 * k, 5, 3 + 6 * k, {0.5f, 1.f, 1.f, 0.8f * a});
                }
                break;
            case P_CONVEYOR: {
                float d = std::fmod(time * p.carry * 0.35f, 24.f);
                for (float x = -24; x < p.w; x += 24) {
                    float xx = x + d; if (xx < 0 || xx + 10 > p.w) continue;
                    R.rect(sx + xx, sy + 9, 10, 6, {1.f, 0.9f, 0.6f, a});
                }
            } break;
            case P_MOVING:
                R.rect(sx + 4, sy + 9, 8, 6, {0.9f, 0.95f, 1, a});
                R.rect(sx + p.w - 12, sy + 9, 8, 6, {0.9f, 0.95f, 1, a});
                break;
            case P_SPIKE:
                for (float x = 4; x < p.w - 12; x += 14) {
                    Color c{0.95f, 0.95f, 1.f, 1};
                    R.rect(sx + x, sy - 4, 10, 4, c); R.rect(sx + x + 2, sy - 8, 6, 4, c); R.rect(sx + x + 4, sy - 11, 2, 3, c);
                }
                break;
            default: break;
        }
    }

    void drawJumper(Renderer& R, const Jumper& j) {
        const Actor& a = j.a;
        float sx = a.x - camX - a.w * 0.5f, sy = SY(a.y + a.h);
        if (sx > W + 40 || sx < -80 || sy > H + 60 || sy < -80) return;
        float alpha = (j.delay > 0) ? (0.35f + 0.25f * std::sin(time * 10.f)) : 1.f;
        if (j.stun > 0) {
            R.rect(sx - 4, sy + a.h * 0.55f, a.w + 8, a.h * 0.45f, {0.55f, 0.55f, 0.6f, 1});
            R.rect(sx + 5, sy + a.h * 0.65f, 5, 5, {1, 1, 1, 1});
            R.rect(sx + a.w - 10, sy + a.h * 0.65f, 5, 5, {1, 1, 1, 1});
            return;
        }
        R.quad(sx, sy, a.w, a.h, {0.95f, 0.25f, 0.30f, alpha}, {0.60f, 0.10f, 0.35f, alpha});
        R.rect(sx + 2, sy - 6, 6, 8, {0.95f, 0.25f, 0.30f, alpha});
        R.rect(sx + a.w - 8, sy - 6, 6, 8, {0.95f, 0.25f, 0.30f, alpha});
        R.rect(sx + 5, sy + 10, 7, 7, {1, 1, 1, alpha});
        R.rect(sx + a.w - 12, sy + 10, 7, 7, {1, 1, 1, alpha});
        float e = (pl.x > a.x) ? 3.f : 0.f;
        R.rect(sx + 5 + e, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
        R.rect(sx + a.w - 12 + e, sy + 12, 4, 4, {0.1f, 0, 0, alpha});
    }

    void drawPlayer(Renderer& R) {
        if (invuln > 0 && !arrived && std::fmod(time, 0.2f) < 0.1f) return;
        float sx = pl.x - camX - pl.w * 0.5f, sy = SY(pl.y + pl.h);
        float squash = pl.grounded ? 0.f : std::clamp(std::fabs(pl.vy) / 2000.f, 0.f, 0.12f) * pl.h;
        R.quad(sx + squash * 0.3f, sy + squash, pl.w - squash * 0.6f, pl.h - squash, {0.30f, 0.65f, 1.0f, 1}, {0.10f, 0.30f, 0.80f, 1});
        R.rect(sx + 3, sy + squash - 4, pl.w - 6, 6, {1.0f, 0.78f, 0.2f, 1});
        float ex = (faceDir > 0) ? pl.w - 12.f : 4.f;
        R.rect(sx + ex, sy + squash + 8, 8, 8, {1, 1, 1, 1});
        R.rect(sx + ex + (faceDir > 0 ? 3.f : 1.f), sy + squash + 10, 4, 4, {0.05f, 0.05f, 0.15f, 1});
        if (maxAirJumps > 0 && airJumps > 0 && !pl.grounded)
            R.rect(sx + 8, sy + pl.h - 6, pl.w - 16, 4, {0.7f, 1.f, 0.8f, 0.9f});
    }

    void drawHUD(Renderer& R) {
        for (int i = 0; i < lives; i++) R.rect(16 + i * 26, 16, 20, 20, {0.95f, 0.2f, 0.3f, 1});
        for (int i = 0; i < level && i < 20; i++) R.rect(W - 22 - i * 14, 16, 10, 20, {1.f, 0.85f, 0.2f, 0.95f});
        // journey bar: you (blue), Jumpers (red), destination (gold)
        float barX = W * 0.5f - 250, barW = 500, goal = plats[1].x + plats[1].w * 0.5f;
        R.rect(barX, 24, barW, 8, {0, 0, 0, 0.5f});
        R.rect(barX, 24, barW * std::clamp(pl.x / goal, 0.f, 1.f), 8, {0.4f, 1.f, 0.5f, 0.9f});
        for (auto& j : jumpers) {
            if (j.delay > 0) continue;
            R.rect(barX + barW * std::clamp(j.a.x / goal, 0.f, 1.f) - 3, 20, 6, 16, {1.f, 0.25f, 0.3f, 1});
        }
        R.rect(barX + barW * std::clamp(pl.x / goal, 0.f, 1.f) - 4, 18, 8, 20, {0.3f, 0.7f, 1.f, 1});
        R.rect(barX + barW - 4, 16, 8, 24, {1.f, 0.85f, 0.2f, 1});
        // arrow to destination when it is off-screen to the right
        if (plats[1].x - camX > W && std::fmod(time, 0.8f) < 0.55f) {
            float ax = W - 50, ay = H * 0.5f;
            R.rect(ax, ay - 4, 28, 8, {1.f, 0.9f, 0.3f, 0.85f});
            R.rect(ax + 20, ay - 12, 6, 24, {1.f, 0.9f, 0.3f, 0.85f});
            R.rect(ax + 26, ay - 6, 6, 12, {1.f, 0.9f, 0.3f, 0.85f});
        }
        // off-screen Jumper warnings (edges)
        for (auto& j : jumpers) {
            if (j.delay > 0) continue;
            float sx = j.a.x - camX, sy = SY(j.a.y + 20);
            if (sx < 0) R.rect(0, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
            else if (sx > W) R.rect(W - 8, std::clamp(sy, 40.f, H - 40.f) - 5, 8, 10, {1.f, 0.25f, 0.3f, 0.9f});
        }
    }
};

// =====================================================================================
int main() {
    Renderer R;
    R.init();
    Game game;
    game.init(R.win);

    const float STEP = 1.f / 120.f;
    double last = glfwGetTime(), acc = 0, titleT = 0;
    while (!glfwWindowShouldClose(R.win)) {
        glfwPollEvents();
        double now = glfwGetTime();
        acc += std::min(now - last, 0.1);
        last = now;
        game.input();
        while (acc >= STEP) { game.step(STEP); acc -= STEP; }
        if (now - titleT > 0.2) { game.updateTitle(); titleT = now; }
        if (R.beginFrame()) {
            game.draw(R);
            R.endFrame(game.clearColor());
        }
    }
    R.cleanup();
    return 0;
}
