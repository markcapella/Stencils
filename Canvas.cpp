
#include "Global.h"

/**
 * Canvas constructor.
 */
Canvas::Canvas(Window window) {
    mWindow = window;

    createAllWindowButtons();
}

/**
 * Canvas destructor.
 */
Canvas::~Canvas() {
    uninitCanvas();
}

/**
 * Init method for Vulkan graphics tools.
 */
bool
Canvas::initCanvas() {
    if (mInitialized) {
        return true;
    }

    mCanvasWidth = mSettingsHelper->getCanvasWidth();
    mCanvasHeight = mSettingsHelper->getCanvasHeight();

    // Init.
    const QList<int> ROSE_STEPS { 1, 2, 4, 10, 15, 20 };
    mRoseStep = ROSE_STEPS.at(mSettingsHelper->getIntSetting(
        SettingsHelper::ANIMATION_FLAVOR));

    // Initialize configured trail length and buffer capacity.
    mRoseTrailLength = mSettingsHelper->getIntSetting(
        SettingsHelper::TRAIL_LENGTH);
    mRoseTrailCapacity = mRoseTrailLength * 3;

    try {
        // Vulkan Instance.
        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.apiVersion = VK_API_VERSION_1_3;

        const char* instanceExtensions[] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_XLIB_SURFACE_EXTENSION_NAME
        };

        VkInstanceCreateInfo instanceInfo{};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.pApplicationInfo = &appInfo;
        instanceInfo.enabledExtensionCount = 2;
        instanceInfo.ppEnabledExtensionNames = instanceExtensions;

        if (vkCreateInstance(&instanceInfo, nullptr, &mInstance)
            != VK_SUCCESS) {
            cout << "Failed to create Vulkan instance." << endl;
            uninitCanvas();
            return false;
        }

        // Vulkan Xlib Surface.
        VkXlibSurfaceCreateInfoKHR surfaceInfo{};
        surfaceInfo.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
        surfaceInfo.dpy = mDisplay;
        surfaceInfo.window = mWindow;

        if (vkCreateXlibSurfaceKHR(mInstance, &surfaceInfo, nullptr,
            &mSurface) != VK_SUCCESS) {
            cout << "Failed to create Vulkan surface." << endl;
            uninitCanvas();
            return false;
        }

        // Physical Device.
        unsigned deviceCount = 0;
        vkEnumeratePhysicalDevices(mInstance, &deviceCount, nullptr);

        if (deviceCount == 0) {
            cout << "No Vulkan physical devices found." << endl;
            uninitCanvas();
            return false;
        }

        vector<VkPhysicalDevice> physicalDevices(deviceCount);
        vkEnumeratePhysicalDevices(mInstance, &deviceCount,
            physicalDevices.data());

        mPhysicalDevice = physicalDevices[0];

        // Graphics Queue Family.
        unsigned queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(mPhysicalDevice,
            &queueFamilyCount, nullptr);

        vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(mPhysicalDevice,
            &queueFamilyCount, queueFamilies.data());

        for (unsigned i = 0; i < queueFamilyCount; i++) {
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(mPhysicalDevice, i,
                mSurface, &presentSupport);

            if ((queueFamilies[i].queueFlags &
                VK_QUEUE_GRAPHICS_BIT) && presentSupport) {
                mGraphicsQueueFamilyIndex = i;
                break;
            }
        }

        if (mGraphicsQueueFamilyIndex < 0) {
            cout << "No suitable graphics queue family found." << endl;
            uninitCanvas();
            return false;
        }

        // Logical Device.
        const float QUEUE_PRIORITY = 1.0f;

        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = mGraphicsQueueFamilyIndex;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &QUEUE_PRIORITY;

        VkPhysicalDeviceDynamicRenderingFeatures dynamicRendering{};
        dynamicRendering.sType =
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
        dynamicRendering.dynamicRendering = true;

        const char* deviceExtensions[] = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.pNext = &dynamicRendering;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.enabledExtensionCount = 1;
        deviceInfo.ppEnabledExtensionNames = deviceExtensions;

        if (vkCreateDevice(mPhysicalDevice, &deviceInfo, nullptr,
            &mDevice) != VK_SUCCESS) {
            cout << "Failed to create Vulkan device." << endl;
            uninitCanvas();
            return false;
        }

        vkGetDeviceQueue(mDevice, mGraphicsQueueFamilyIndex, 0,
            &mGraphicsQueue);

        // Swapchain.
        if (!createSwapchain()) {
            uninitCanvas();
            return false;
        }

        initializeRose();
        if (!createRoseBuffer()) {
            uninitCanvas();
            return false;
        }

        // Pipeline Layout.
        VkPushConstantRange pushConstantRange{};
        pushConstantRange.stageFlags =
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushConstantRange.offset = 0;
        pushConstantRange.size = sizeof(PushConstants);

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType =
            VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

        if (vkCreatePipelineLayout(mDevice, &pipelineLayoutInfo, nullptr,
            &mPipelineLayout) != VK_SUCCESS) {
            cout << "Failed to create Vulkan pipeline layout." << endl;
            uninitCanvas();
            return false;
        }

        // Shader Modules.
        mRoseVertShaderModule = getShaderModule(getShaderFile(
            "roseShader.vert.spv"));
        mRoseFragShaderModule = getShaderModule(getShaderFile(
            "roseShader.frag.spv"));

        mGlowVertShaderModule = getShaderModule(getShaderFile(
            "glow.vert.spv"));
        mGlowFragShaderModule = getShaderModule(getShaderFile(
            "glow.frag.spv"));

        if (mRoseVertShaderModule == VK_NULL_HANDLE ||
            mRoseFragShaderModule == VK_NULL_HANDLE ||
            mGlowVertShaderModule == VK_NULL_HANDLE ||
            mGlowFragShaderModule == VK_NULL_HANDLE) {
            cout << "Failed to create Vulkan shader modules." << endl;
            uninitCanvas();
            return false;
        }

        // Graphics Pipeline.
        VkPipelineShaderStageCreateInfo shaderStages[2]{};

        shaderStages[0].sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        shaderStages[0].module = mRoseVertShaderModule;
        shaderStages[0].pName = "main";

        shaderStages[1].sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        shaderStages[1].module = mRoseFragShaderModule;
        shaderStages[1].pName = "main";

        //
        VkVertexInputBindingDescription vertexBinding{};
        vertexBinding.binding = 0;
        vertexBinding.stride = sizeof(RoseDot);
        vertexBinding.inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

        VkVertexInputAttributeDescription vertexAttributes[2]{};

        vertexAttributes[0].location = 0;
        vertexAttributes[0].binding = 0;
        vertexAttributes[0].format = VK_FORMAT_R32G32_SFLOAT;
        vertexAttributes[0].offset = 0;

        vertexAttributes[1].location = 1;
        vertexAttributes[1].binding = 0;
        vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        vertexAttributes[1].offset = sizeof(float) * 2;

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType =
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &vertexBinding;
        vertexInput.vertexAttributeDescriptionCount = 2;
        vertexInput.pVertexAttributeDescriptions = vertexAttributes;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType =
            VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType =
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        VkDynamicState dynamicStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType =
            VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType =
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.cullMode = VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType =
            VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        colorBlendAttachment.blendEnable = true;
        colorBlendAttachment.srcColorBlendFactor =
            VK_BLEND_FACTOR_SRC_ALPHA;
        colorBlendAttachment.dstColorBlendFactor =
            VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.dstAlphaBlendFactor =
            VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
        colorBlendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType =
            VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &colorBlendAttachment;

        VkPipelineRenderingCreateInfo pipelineRendering{};
        pipelineRendering.sType =
            VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        pipelineRendering.colorAttachmentCount = 1;
        VkFormat colorFormat = VK_FORMAT_B8G8R8A8_UNORM;
        pipelineRendering.pColorAttachmentFormats = &colorFormat;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType =
            VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext = &pipelineRendering;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = mPipelineLayout;

        // Create Graphics pipeline.
        if (vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1,
            &pipelineInfo, nullptr, &mGraphicsPipeline) != VK_SUCCESS) {
            cout << "Failed to create Vulkan graphics pipeline." << endl;
            uninitCanvas();
            return false;
        }

        // Background Glow Pipeline.
        if (!createGlowPipeline()) {
            uninitCanvas();
            return false;
        }

        // Buttons Pipeline.
        if (!createOverlayPipeline()) {
            uninitCanvas();
            return false;
        }

        // Command Pool.
        VkCommandPoolCreateInfo commandPoolInfo{};
        commandPoolInfo.sType =
            VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandPoolInfo.flags =
            VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        commandPoolInfo.queueFamilyIndex = mGraphicsQueueFamilyIndex;

        if (vkCreateCommandPool(mDevice, &commandPoolInfo, nullptr,
            &mCommandPool) != VK_SUCCESS) {
            cout << "Failed to create Vulkan command pool." << endl;
            uninitCanvas();
            return false;
        }

        // Command Buffer.
        VkCommandBufferAllocateInfo commandBufferInfo{};
        commandBufferInfo.sType =
            VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandBufferInfo.commandPool = mCommandPool;
        commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandBufferInfo.commandBufferCount = 1;

        if (vkAllocateCommandBuffers(mDevice, &commandBufferInfo,
            &mCommandBuffer) != VK_SUCCESS) {
            cout << "Failed to allocate Vulkan command buffer." << endl;
            uninitCanvas();
            return false;
        }

        // Synchronization Objects.
        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType =
            VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        if (vkCreateSemaphore(mDevice, &semaphoreInfo, nullptr,
            &mImageAvailableSemaphore) != VK_SUCCESS) {
            cout << "Failed to create image available semaphore." << endl;
            uninitCanvas();
            return false;
        }

        // Render Finished Semaphores.
        mRenderFinishedSemaphores.resize(mSwapchainImages.size());
        for (unsigned i = 0; i < mRenderFinishedSemaphores.size(); i++) {
            if (vkCreateSemaphore(mDevice, &semaphoreInfo, nullptr,
                &mRenderFinishedSemaphores[i]) != VK_SUCCESS) {
                cout << "Failed to create render finished semaphore."
                    << endl;
                uninitCanvas();
                return false;
            }
        }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        if (vkCreateFence(mDevice, &fenceInfo, nullptr,
            &mInFlightFence) != VK_SUCCESS) {
            cout << "Failed to create Vulkan fence." << endl;
            uninitCanvas();
            return false;
        }

        mInitialized = true;
        return true;

    } catch (const exception& e) {
        cout << "Vulkan initialization exception: " << e.what() << endl;
        uninitCanvas();
        return false;
    }
}

/**
 * Draw the canvas.
 */
bool
Canvas::drawCanvas() {
    // Init on first draw. Careful, it can fail.
    if (!mInitialized) {
        initCanvas();
        if (!mInitialized) {
            // Terminate.
            cout << TIMESTAMP << " : " << APP_NAME << " : Fatal, Vulkan "
                "failed initialization." << XCOLOR_NORMAL << endl;
            return false;
        }
    }

    // Check current surface extent.
    VkSurfaceCapabilitiesKHR surfaceCapabilities{};
    VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        mPhysicalDevice, mSurface, &surfaceCapabilities);

    if (result != VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : Failed to query surface capabilities: " <<
            result << "." << endl;
        return false;
    }

    VkExtent2D surfaceExtent = surfaceCapabilities.currentExtent;

    if (surfaceExtent.width == UINT32_MAX) {
        const int REQUESTED_WIDTH =
            mSettingsHelper->getCanvasWidth();
        const int REQUESTED_HEIGHT =
            mSettingsHelper->getCanvasHeight();

        if (REQUESTED_WIDTH <= 0 || REQUESTED_HEIGHT <= 0) {
            return true;
        }

        surfaceExtent.width = static_cast<uint32_t>(REQUESTED_WIDTH);
        surfaceExtent.height = static_cast<uint32_t>(REQUESTED_HEIGHT);

        if (surfaceExtent.width <
            surfaceCapabilities.minImageExtent.width) {
            surfaceExtent.width =
                surfaceCapabilities.minImageExtent.width;
        }
        if (surfaceExtent.width >
            surfaceCapabilities.maxImageExtent.width) {
            surfaceExtent.width =
                surfaceCapabilities.maxImageExtent.width;
        }
        if (surfaceExtent.height <
            surfaceCapabilities.minImageExtent.height) {
            surfaceExtent.height =
                surfaceCapabilities.minImageExtent.height;
        }
        if (surfaceExtent.height >
            surfaceCapabilities.maxImageExtent.height) {
            surfaceExtent.height =
                surfaceCapabilities.maxImageExtent.height;
        }
    }

    // Defer rendering while minimized.
    if (surfaceExtent.width == 0 || surfaceExtent.height == 0) {
        return true;
    }

    // Recreate only when the actual surface extent changes.
    if (surfaceExtent.width != mCanvasWidth ||
        surfaceExtent.height != mCanvasHeight) {
        if (!recreateSwapchain()) {
            return false;
        }
    }

    // Render frame, after wait for timeout value of 100 ms.
    const unsigned long long FENCE_TIMEOUT_NS = 100000000ULL;
    const VkResult WAIT_FENCE_RESULT = vkWaitForFences(mDevice, 1,
        &mInFlightFence, VK_TRUE, FENCE_TIMEOUT_NS);
    if (WAIT_FENCE_RESULT == VK_TIMEOUT) {
        // Ignore.
        return true;
    }
    if (WAIT_FENCE_RESULT != VK_SUCCESS) {
        // Warn.
        cout << TIMESTAMP << " : " << APP_NAME << " : vkWaitForFences "
            "failed: " << WAIT_FENCE_RESULT << "." << endl;
        return false;
    }

    // Acquire a swapchain image, with a finite timeout.
    uint32_t imageIndex = 0;
    const VkResult ACQUIRE_RESULT = vkAcquireNextImageKHR(mDevice,
        mSwapchain, FENCE_TIMEOUT_NS, mImageAvailableSemaphore,
        VK_NULL_HANDLE, &imageIndex);

    if (ACQUIRE_RESULT == VK_TIMEOUT) {
        // Ignore.
        return true;
    }
    if (ACQUIRE_RESULT == VK_ERROR_SURFACE_LOST_KHR) {
        // Terminate.
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : Fatal, Vulkan surface lost." << endl;
        return false;
    }
    if (ACQUIRE_RESULT == VK_ERROR_OUT_OF_DATE_KHR) {
        if (!recreateSwapchain()) {
            cout << TIMESTAMP << " : " << APP_NAME <<
                " : Swapchain failed recreation." << endl;
            return false;
        }

        return true;
    }

    bool recreateAfterPresent = false;

    if (ACQUIRE_RESULT == VK_SUBOPTIMAL_KHR) {
        recreateAfterPresent = true;
    }
    else if (ACQUIRE_RESULT != VK_SUCCESS) {
        // Warn.
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkAcquireNextImageKHR failed: " << ACQUIRE_RESULT <<
            "." << endl;
        return false;
    }

    // Update Rose animation unless resizing.
    unsigned TRAIL_COUNT = 0;

    if (!mShowResizeRubberband) {
        updateRose();

        // Get the current visible Rose trail length. Copy newest
        // dots in chronological order.
        RoseDot* mappedDots = reinterpret_cast<RoseDot*>(
            mRoseMappedMemory);

        TRAIL_COUNT = min(mRoseDotCount,
            static_cast<unsigned>(mRoseTrailLength));

        for (unsigned i = 0; i < TRAIL_COUNT; i++) {
            const unsigned DOT_INDEX = (mRoseHead + mRoseTrailCapacity -
                TRAIL_COUNT + i) % mRoseTrailCapacity;
            mappedDots[i] = mRoseDots[DOT_INDEX];
        }
    }

    // After render frame.
    if (vkResetCommandBuffer(mCommandBuffer, 0) != VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkResetCommandBuffer failed." << endl;
        return false;
    }

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(mCommandBuffer, &beginInfo) !=
        VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkBeginCommandBuffer failed." << endl;
        return false;
    }

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.image = mSwapchainImages[imageIndex];
    barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

    vkCmdPipelineBarrier(mCommandBuffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        0, 0, nullptr, 0, nullptr, 1, &barrier);

    // Define rendering attachment info & color attachment.
    VkRenderingAttachmentInfo colorAttachment{};
    colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.imageView = mSwapchainImageViews[imageIndex];
    colorAttachment.imageLayout =
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue.color = {0.0f, 0.0f, 0.0f, 0.0f};

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea = {{0, 0}, {mCanvasWidth, mCanvasHeight}};
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &colorAttachment;

    // Set viewport and scissor.
    VkViewport viewport{};
    viewport.width = mCanvasWidth;
    viewport.height = mCanvasHeight;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.extent = {mCanvasWidth, mCanvasHeight};

    vkCmdSetViewport(mCommandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(mCommandBuffer, 0, 1, &scissor);

    vkCmdBeginRendering(mCommandBuffer, &renderingInfo);

    // Background Glow.
    const bool IS_BACKGROUND_ENABLED = mSettingsHelper->getBoolSetting(
        SettingsHelper::ENABLE_BACKGROUND);

    const int VISIBLE_DESKTOP = mXHelper->getVisibleDesktop();
    const int PREFERRED_DESKTOP = mSettingsHelper->
        getIntSetting(SettingsHelper::PREFERRED_DESKTOP);
    const bool IS_DESKTOP_VISIBLE = (VISIBLE_DESKTOP == -1) ||
        (PREFERRED_DESKTOP == -1) ||
        (VISIBLE_DESKTOP == PREFERRED_DESKTOP);

    if (IS_BACKGROUND_ENABLED && IS_DESKTOP_VISIBLE) {
        // Determine background glow radius.
        const float BACKGROUND_SIZE = mSettingsHelper->getIntSetting(
            SettingsHelper::BACKGROUND_SIZE) / 100.0f;
        const float GLOW_RADIUS = 0.45f * BACKGROUND_SIZE;
        const XRenderColor BACKGROUND_COLOR = mSettingsHelper->
            getColorSetting(SettingsHelper::BACKGROUND_COLOR);
        const int BACKGROUND_OPACITY = mSettingsHelper->
            getIntSetting(SettingsHelper::BACKGROUND_OPACITY);
        const GlowPushConstants GLOW_PUSH_CONSTANTS{
            {0.5f, 0.5f}, GLOW_RADIUS,
            static_cast<float>(BACKGROUND_OPACITY) / 255.0f,
            { static_cast<float>(BACKGROUND_COLOR.red) / 65535.0f,
              static_cast<float>(BACKGROUND_COLOR.green) / 65535.0f,
              static_cast<float>(BACKGROUND_COLOR.blue) / 65535.0f,
              1.0f
            }
        };
        vkCmdBindPipeline(mCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
            mGlowPipeline);
        vkCmdPushConstants(mCommandBuffer, mGlowPipelineLayout,
            VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GlowPushConstants),
            &GLOW_PUSH_CONSTANTS);
        vkCmdDraw(mCommandBuffer, 6, 1, 0, 0);
    }

    // Rose pipeline.
    // Draw Rose only on the preferred desktop and when not resizing.
    if (IS_DESKTOP_VISIBLE && !mShowResizeRubberband) {
        vkCmdBindPipeline(mCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
            mGraphicsPipeline);
        VkDeviceSize vertexOffset = 0;
        vkCmdBindVertexBuffers(mCommandBuffer, 0, 1, &mRoseBuffer,
            &vertexOffset);

        // Draw Rose trail, use Rose animation settings.
        const float DOT_SIZE = mSettingsHelper->getIntSetting(
            SettingsHelper::DOT_SIZE);
        const float ANIMATION_OPACITY = mSettingsHelper->getIntSetting(
            SettingsHelper::ANIMATION_OPACITY) / 255.0f;

        const bool ENABLE_TRAIL_COLOR = mSettingsHelper->
            getBoolSetting(SettingsHelper::ENABLE_TRAIL_COLOR);
        const XRenderColor TRAIL_COLOR = mSettingsHelper->
            getColorSetting(SettingsHelper::TRAIL_COLOR);

        const PushConstants PUSH_CONSTANTS {
            static_cast<float>(mCanvasWidth),
            static_cast<float>(mCanvasHeight),
            0.0f, DOT_SIZE, static_cast<float>(TRAIL_COUNT),
            ANIMATION_OPACITY, ENABLE_TRAIL_COLOR ? 1 :
                0, TRAIL_COLOR.red / 65535.0f,
                    TRAIL_COLOR.green / 65535.0f,
                        TRAIL_COLOR.blue / 65535.0f };

        vkCmdPushConstants(mCommandBuffer, mPipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0, sizeof(PushConstants), &PUSH_CONSTANTS);

        vkCmdDraw(mCommandBuffer, 6, TRAIL_COUNT, 0, 0);
    }

    // Control overlays.
    if (IS_DESKTOP_VISIBLE) {
        drawOverlays();
    }

    vkCmdEndRendering(mCommandBuffer);

    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = 0;
    vkCmdPipelineBarrier(mCommandBuffer,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0,
        nullptr, 0, nullptr, 1, &barrier);

    if (vkEndCommandBuffer(mCommandBuffer) != VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkEndCommandBuffer failed." << endl;
        return false;
    }

    VkSemaphore waitSemaphores[] = {mImageAvailableSemaphore};
    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    VkSemaphore signalSemaphores[] = {
        mRenderFinishedSemaphores[imageIndex]
    };

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &mCommandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    // Reset only after acquisition succeeds.
    const VkResult RESET_FENCE_RESULT = vkResetFences(mDevice, 1,
        &mInFlightFence);
    if (RESET_FENCE_RESULT != VK_SUCCESS) {
        // Warn.
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkResetFences failed: " << RESET_FENCE_RESULT <<
            "." << endl;
        return false;
    }

    const VkResult SUBMIT_RESULT = vkQueueSubmit(mGraphicsQueue,
        1, &submitInfo, mInFlightFence);
    if (SUBMIT_RESULT != VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkQueueSubmit failed: " << SUBMIT_RESULT <<
            "." << endl;
        return false;
    }

    VkSwapchainKHR swapchains[] = {mSwapchain};

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapchains;
    presentInfo.pImageIndices = &imageIndex;

    const VkResult PRESENT_RESULT = vkQueuePresentKHR(
        mGraphicsQueue, &presentInfo);

    if (recreateAfterPresent ||
        PRESENT_RESULT == VK_ERROR_OUT_OF_DATE_KHR ||
        PRESENT_RESULT == VK_SUBOPTIMAL_KHR) {
        if (!recreateSwapchain()) {
            cout << TIMESTAMP << " : " << APP_NAME <<
                " : Swapchain failed recreation." << endl;
            return false;
        }

        return true;
    }

    if (PRESENT_RESULT != VK_SUCCESS) {
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : vkQueuePresentKHR failed: " << PRESENT_RESULT <<
            "." << endl;
        return false;
    }

    return true; // Success.
}

/**
 * Uninit method for Vulkan graphics tools.
 */
void
Canvas::uninitCanvas() {
    if (mDevice != VK_NULL_HANDLE) {
        // Wait for GPU work to complete.
        const VkResult WAIT_IDLE_RESULT = vkDeviceWaitIdle(mDevice);
        if (WAIT_IDLE_RESULT != VK_SUCCESS) {
            cout << TIMESTAMP << " : " << APP_NAME <<
                " : vkDeviceWaitIdle failed: " << WAIT_IDLE_RESULT <<
                "." << endl;
        }

        // Rose Vertex Buffer.
        if (mRoseMappedMemory != nullptr) {
            vkUnmapMemory(mDevice, mRoseBufferMemory);
            mRoseMappedMemory = nullptr;
        }

        if (mRoseBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(mDevice, mRoseBuffer, nullptr);
            mRoseBuffer = VK_NULL_HANDLE;
        }

        if (mRoseBufferMemory != VK_NULL_HANDLE) {
            vkFreeMemory(mDevice, mRoseBufferMemory, nullptr);
            mRoseBufferMemory = VK_NULL_HANDLE;
        }

        // Synchronization primitives.
        for (auto semaphore : mRenderFinishedSemaphores) {
            if (semaphore != VK_NULL_HANDLE) {
                vkDestroySemaphore(mDevice, semaphore, nullptr);
            }
        }
        mRenderFinishedSemaphores.clear();

        if (mImageAvailableSemaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(mDevice, mImageAvailableSemaphore,
                nullptr);
            mImageAvailableSemaphore = VK_NULL_HANDLE;
        }
        if (mInFlightFence != VK_NULL_HANDLE) {
            vkDestroyFence(mDevice, mInFlightFence, nullptr);
            mInFlightFence = VK_NULL_HANDLE;
        }

        // Command Pool (automatically frees mCommandBuffer).
        if (mCommandPool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(mDevice, mCommandPool, nullptr);
            mCommandPool = VK_NULL_HANDLE;
            mCommandBuffer = VK_NULL_HANDLE;
        }

        // Pipeline & Layout & Shaders.
        if (mGraphicsPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(mDevice, mGraphicsPipeline, nullptr);
            mGraphicsPipeline = VK_NULL_HANDLE;
        }
        if (mPipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(mDevice, mPipelineLayout, nullptr);
            mPipelineLayout = VK_NULL_HANDLE;
        }
        if (mRoseVertShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mRoseVertShaderModule, nullptr);
            mRoseVertShaderModule = VK_NULL_HANDLE;
        }
        if (mRoseFragShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mRoseFragShaderModule, nullptr);
            mRoseFragShaderModule = VK_NULL_HANDLE;
        }

        // Swapchain.
        destroySwapchain();

        // Background Glow Pipeline.
        if (mGlowPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(mDevice, mGlowPipeline, nullptr);
            mGlowPipeline = VK_NULL_HANDLE;
        }
        if (mGlowPipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(mDevice, mGlowPipelineLayout,
                nullptr);
            mGlowPipelineLayout = VK_NULL_HANDLE;
        }
        if (mGlowVertShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mGlowVertShaderModule, nullptr);
            mGlowVertShaderModule = VK_NULL_HANDLE;
        }
        if (mGlowFragShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mGlowFragShaderModule, nullptr);
            mGlowFragShaderModule = VK_NULL_HANDLE;
        }

        // Overlay Pipeline.
        if (mOverlayPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(mDevice, mOverlayPipeline, nullptr);
            mOverlayPipeline = VK_NULL_HANDLE;
        }
        if (mOverlayPipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(mDevice, mOverlayPipelineLayout,
                nullptr);
            mOverlayPipelineLayout = VK_NULL_HANDLE;
        }
        if (mOverlayVertShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mOverlayVertShaderModule,
                nullptr);
            mOverlayVertShaderModule = VK_NULL_HANDLE;
        }
        if (mOverlayFragShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(mDevice, mOverlayFragShaderModule,
                nullptr);
            mOverlayFragShaderModule = VK_NULL_HANDLE;
        }

        // Logical Device.
        vkDestroyDevice(mDevice, nullptr);
        mDevice = VK_NULL_HANDLE;
        mGraphicsQueue = VK_NULL_HANDLE;
        mGraphicsQueueFamilyIndex = -1;
    }

    // Surface & Instance.
    if (mInstance != VK_NULL_HANDLE) {
        if (mSurface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(mInstance, mSurface, nullptr);
            mSurface = VK_NULL_HANDLE;
        }
        vkDestroyInstance(mInstance, nullptr);
        mInstance = VK_NULL_HANDLE;
    }

    mInitialized = false;
}

/**
 *
 */
int
Canvas::getButtonCount() const {
    return mButtons.size();
}

/**
 *
 */
Button*
Canvas::getButton(const int index) const {
    return mButtons[index];
}

/**
 * This method defines the Control buttons.
 */
void
Canvas::createAllWindowButtons() {

    mPinButton = new PinButton(mSettingsHelper->getWindowWidth() - 2 *
        Button::BUTTON_WIDTH, 0);

    mQuitButton = new QuitButton(mSettingsHelper->getWindowWidth() -
        Button::BUTTON_WIDTH, 0);

    mConfigButton = new ConfigButton(0, mSettingsHelper->
        getWindowHeight() - Button::BUTTON_HEIGHT);

    mMoveButton = new MoveButton(0, 0);

    mSizeButton = new SizeButton(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH, mSettingsHelper->
        getWindowHeight() - Button::BUTTON_HEIGHT);

    // Pin Button First.
    mButtons.push_back(mPinButton);

    // All others.
    mButtons.push_back(mQuitButton);
    mButtons.push_back(mConfigButton);
    mButtons.push_back(mMoveButton);
    mButtons.push_back(mSizeButton);
}

/**
 * This method updates the defined Control buttons.
 */
void
Canvas::updateAllWindowButtons() {
    mPinButton->setX(mSettingsHelper->
        getWindowWidth() - 2 * Button::BUTTON_WIDTH);
    mPinButton->setY(0);

    mQuitButton->setX(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH);
    mQuitButton->setY(0);

    mConfigButton->setX(0);
    mConfigButton->setY(mSettingsHelper->getWindowHeight() -
        Button::BUTTON_HEIGHT);

    mMoveButton->setX(0);
    mMoveButton->setY(0);

    mSizeButton->setX(mSettingsHelper-> getWindowWidth() -
        Button::BUTTON_WIDTH);
    mSizeButton->setY(mSettingsHelper->getWindowHeight() -
        Button::BUTTON_HEIGHT);
}

/**
 * Setter for resizing Rubberband size.
 */
void
Canvas::setResizeRubberband(QRect rect) {
    mResizeRubberband = rect;
    mShowResizeRubberband = !rect.isNull();
}

/**
 * Initialize Rose animation.
 */
void
Canvas::initializeRose() {

    mRoseCenterX = mCanvasWidth / 2.0f;
    mRoseCenterY = mCanvasHeight / 2.0f;
    mRoseRadius = floor(min(mRoseCenterX, mRoseCenterY) *
        4.0f / 9.0f);

    mRoseDots.assign(mRoseTrailCapacity, RoseDot{});
    mRoseDotCount = 0;
    mRoseHead = 0;

    mRoseFrame = 0;
    mRoseAngle = 0;
    mRoseTransition = 0.0f;
    mRoseOwed = 0.0;

    // Initial parameters and random targets.
    const int A_VALUES[] = {0, 1, 4, 9, 16};
    uniform_int_distribution<int> A_DISTRIBUTION(0, 4);

    mRoseA0 = A_VALUES[A_DISTRIBUTION(mRoseRandom)];
    mRoseB0 = randomRoseB();
    mRoseC0 = 0.0f;

    mRoseA1 = A_VALUES[A_DISTRIBUTION(mRoseRandom)];
    mRoseB1 = randomRoseB();
    mRoseC1 = randomRoseC();

    mRoseLastUpdate = chrono::steady_clock::now();
}

/**
 * Generate a random Rose B parameter.
 */
float
Canvas::randomRoseB() {

    uniform_int_distribution<int> DISTRIBUTION(0, 63);
    const int INDEX = DISTRIBUTION(mRoseRandom);
    const int LOCAL_INDEX = INDEX % 32;

    if (INDEX < 32) {
        return (-128 + 16 * (LOCAL_INDEX / 2) +
            4 * (LOCAL_INDEX % 2)) / 100.0f;
    }

    return (-120 + 16 * (LOCAL_INDEX / 2) +
        4 * (LOCAL_INDEX % 2)) / 100.0f;
}

/**
 * Generate a random Rose C parameter.
 */
float
Canvas::randomRoseC() {

    uniform_int_distribution<int> DISTRIBUTION(0, 31);
    return mRoseRadius * sqrt(DISTRIBUTION(mRoseRandom)) *
        10.0f / 57.0f;
}

/**
 * Update Rose animation at 30 frames per second.
 */
void
Canvas::updateRose() {

    const auto NOW = chrono::steady_clock::now();
    const double DELTA_TIME = chrono::duration<double>(
        NOW - mRoseLastUpdate).count();
    mRoseLastUpdate = NOW;
    mRoseOwed = min(mRoseOwed + DELTA_TIME * 48.0, 4.0);

    while (mRoseOwed >= 1.0) {
        mRoseOwed -= 1.0;
        updateRoseFrame();
    }
}

/**
 * Generate one Rose animation frame.
 */
void
Canvas::updateRoseFrame() {

    const float DEG = 0.02617993878f;
    const float TWO_PI = 6.28318530718f;

    const float A = mRoseA0 + (mRoseA1 - mRoseA0) * mRoseTransition;
    const float B = mRoseB0 + (mRoseB1 - mRoseB0) * mRoseTransition;
    const float C = mRoseC0 + (mRoseC1 - mRoseC0) * mRoseTransition;

    // Generate the next figure.
    for (unsigned k = 1; k * mRoseStep <= 240; k++) {
        const float U = k * mRoseStep * DEG;
        const unsigned TI = (mRoseAngle + k * mRoseStep) % 240;

        // Quantized A angle from the original 128-step table.
        const int DI = static_cast<int>
            (floor(U * A * 128.0f /TWO_PI)) & 127;
        const float ANG = DI * TWO_PI / 128.0f;
        const float T = TI * DEG;

        // Calculate dot position.
        RoseDot DOT{};
        DOT.x = mRoseCenterX + floor(C * (B * sin(ANG) + sin(T)));
        DOT.y = mRoseCenterY + floor(C * (B * cos(ANG) + cos(T)));

        // Calculate dot color.
        const unsigned COLOR_INDEX = (
            static_cast<unsigned>(floor(U * 50.0f / TWO_PI)) +
            mRoseFrame) % 50;

        if (COLOR_INDEX < 8) {
            DOT.red = 1.0f;
        }
        else if (COLOR_INDEX < 16) {
            DOT.red = 1.0f;
            DOT.blue = 1.0f;
        }
        else if (COLOR_INDEX < 24) {
            DOT.blue = 1.0f;
        }
        else if (COLOR_INDEX < 32) {
            DOT.green = 1.0f;
            DOT.blue = 1.0f;
        }
        else if (COLOR_INDEX < 41) {
            DOT.green = 1.0f;
        }
        else {
            DOT.red = 1.0f;
            DOT.green = 1.0f;
        }

        // Store dot in the historical ring buffer.
        mRoseDots[mRoseHead] = DOT;
        mRoseHead = (mRoseHead + 1) % mRoseTrailCapacity;
        if (mRoseDotCount < mRoseTrailCapacity) {
            mRoseDotCount++;
        }
    }

    // Advance parameter interpolation.
    mRoseTransition += 0.004f * mSettingsHelper->getIntSetting(
       SettingsHelper::ANIMATION_SPEED) / 100.0f;
    if (mRoseTransition >= 0.999f) {
        mRoseA0 = mRoseA1;
        mRoseB0 = mRoseB1;
        mRoseC0 = mRoseC1;
        const int A_VALUES[] = {0, 1, 4, 9, 16};
        uniform_int_distribution<int> A_DISTRIBUTION(0, 4);
        mRoseA1 = A_VALUES[A_DISTRIBUTION(mRoseRandom)];
        mRoseB1 = randomRoseB();
        mRoseC1 = randomRoseC();
        mRoseTransition = 0.0f;
    }

    // Advance animation frame and rotation.
    mRoseFrame = (mRoseFrame + 1) % 50;

    // mRoseAngle advances by 3 modulo 240, it visits only 80 distinct
    // angular positions before repeating, rather than 240. That's not
    // bad, but if you want every angular position represented, use an
    // increment relatively prime to 240, such as 1, 7, or 11.
    mRoseAngle = (mRoseAngle + 1) % 240;
}

/**
 * Create the Rose vertex buffer.
 */
bool
Canvas::createRoseBuffer() {

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = sizeof(RoseDot) * mRoseTrailCapacity;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(mDevice, &bufferInfo, nullptr,
        &mRoseBuffer) != VK_SUCCESS) {
        cout << "Failed to create Rose vertex buffer." << endl;
        return false;
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetBufferMemoryRequirements(mDevice, mRoseBuffer,
        &memoryRequirements);

    VkPhysicalDeviceMemoryProperties memoryProperties{};
    vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice,
        &memoryProperties);

    unsigned memoryTypeIndex = memoryProperties.memoryTypeCount;

    for (unsigned i = 0; i < memoryProperties.memoryTypeCount; i++) {
        const VkMemoryPropertyFlags FLAGS =
            memoryProperties.memoryTypes[i].propertyFlags;

        if ((memoryRequirements.memoryTypeBits & (1U << i)) &&
            (FLAGS & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (FLAGS & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            memoryTypeIndex = i;
            break;
        }
    }

    if (memoryTypeIndex == memoryProperties.memoryTypeCount) {
        cout << "No host visible coherent memory found for Rose."
            << endl;
        return false;
    }

    VkMemoryAllocateInfo allocationInfo{};
    allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocationInfo.allocationSize = memoryRequirements.size;
    allocationInfo.memoryTypeIndex = memoryTypeIndex;

    if (vkAllocateMemory(mDevice, &allocationInfo, nullptr,
        &mRoseBufferMemory) != VK_SUCCESS) {
        cout << "Failed to allocate Rose vertex buffer memory." << endl;
        return false;
    }

    // Rose Buffers.
    if (vkBindBufferMemory(mDevice, mRoseBuffer,
        mRoseBufferMemory, 0) != VK_SUCCESS) {
        cout << "Failed to bind Rose vertex buffer memory." << endl;
        return false;
    }
    if (vkMapMemory(mDevice, mRoseBufferMemory, 0, VK_WHOLE_SIZE,
        0, &mRoseMappedMemory) != VK_SUCCESS) {
        cout << "Failed to map Rose vertex buffer memory." << endl;
        return false;
    }

    return true;
}

/**
 * Create method for Vulkan background glow pipeline.
 */
bool
Canvas::createGlowPipeline() {

    // Pipeline Layout.
    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags =
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(GlowPushConstants);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(mDevice, &pipelineLayoutInfo, nullptr,
        &mGlowPipelineLayout) != VK_SUCCESS) {
        cout << "Failed to create glow pipeline layout." << endl;
        return false;
    }

    // Shader Modules.
    mGlowVertShaderModule = getShaderModule(
        getShaderFile("glow.vert.spv"));

    mGlowFragShaderModule = getShaderModule(
        getShaderFile("glow.frag.spv"));

    if (mGlowVertShaderModule == VK_NULL_HANDLE ||
        mGlowFragShaderModule == VK_NULL_HANDLE) {
        cout << "Failed to create glow shader modules." << endl;
        return false;
    }

    // Shader Stages.
    VkPipelineShaderStageCreateInfo shaderStages[2]{};

    shaderStages[0].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    shaderStages[0].module = mGlowVertShaderModule;
    shaderStages[0].pName = "main";

    shaderStages[1].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    shaderStages[1].module = mGlowFragShaderModule;
    shaderStages[1].pName = "main";

    // Vertex Input.
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    // Input Assembly.
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Viewport.
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    // Dynamic State.
    VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    // Rasterization.
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    // Multisampling.
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Color Blending.
    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = true;
    colorBlendAttachment.srcColorBlendFactor =
        VK_BLEND_FACTOR_SRC_ALPHA;
    colorBlendAttachment.dstColorBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlendAttachment.dstAlphaBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    // Dynamic Rendering.
    VkPipelineRenderingCreateInfo pipelineRendering{};
    pipelineRendering.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    pipelineRendering.colorAttachmentCount = 1;
    VkFormat colorFormat = VK_FORMAT_B8G8R8A8_UNORM;
    pipelineRendering.pColorAttachmentFormats = &colorFormat;

    // Graphics Pipeline.
    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType =
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext = &pipelineRendering;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = mGlowPipelineLayout;

    if (vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1,
        &pipelineInfo, nullptr, &mGlowPipeline) != VK_SUCCESS) {
        cout << "Failed to create glow graphics pipeline." << endl;
        return false;
    }

    return true;
}

/**
 * Create method for Vulkan button pipeline.
 */
bool
Canvas::createOverlayPipeline() {

    // Pipeline Layout.
    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags =
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(OverlayPushConstants);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(mDevice, &pipelineLayoutInfo, nullptr,
        &mOverlayPipelineLayout) != VK_SUCCESS) {
        cout << "Failed to create button pipeline layout." << endl;
        return false;
    }

    // Shader Modules.
    mOverlayVertShaderModule = getShaderModule(getShaderFile(
        "overlays.vert.spv"));
    mOverlayFragShaderModule = getShaderModule(getShaderFile(
        "overlays.frag.spv"));
    if (mOverlayVertShaderModule == VK_NULL_HANDLE ||
        mOverlayFragShaderModule == VK_NULL_HANDLE) {
        cout << "Failed to create button shader modules." << endl;
        return false;
    }

    // Shader Stages.
    VkPipelineShaderStageCreateInfo shaderStages[2]{};

    shaderStages[0].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    shaderStages[0].module = mOverlayVertShaderModule;
    shaderStages[0].pName = "main";

    shaderStages[1].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    shaderStages[1].module = mOverlayFragShaderModule;
    shaderStages[1].pName = "main";

    // Vertex Input.
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    // Input Assembly.
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Viewport.
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    // Dynamic State.
    VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    // Rasterization.
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    // Multisampling.
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Color Blending.
    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = true;
    colorBlendAttachment.srcColorBlendFactor =
        VK_BLEND_FACTOR_SRC_ALPHA;
    colorBlendAttachment.dstColorBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlendAttachment.dstAlphaBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    // Dynamic Rendering.
    VkPipelineRenderingCreateInfo pipelineRendering{};
    pipelineRendering.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    pipelineRendering.colorAttachmentCount = 1;
    VkFormat colorFormat = VK_FORMAT_B8G8R8A8_UNORM;
    pipelineRendering.pColorAttachmentFormats = &colorFormat;

    // Graphics Pipeline.
    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType =
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext = &pipelineRendering;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = mOverlayPipelineLayout;

    if (vkCreateGraphicsPipelines(mDevice, VK_NULL_HANDLE, 1,
        &pipelineInfo, nullptr, &mOverlayPipeline) != VK_SUCCESS) {
        cout << "Failed to create button graphics pipeline." << endl;
        return false;
    }

    return true;
}

/**
 * Draw Canvas overlays.
 */
void
Canvas::drawOverlays() {
    vkCmdBindPipeline(mCommandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS, mOverlayPipeline);

    // Draw rubberband instead of buttons while resizing.
    if (mShowResizeRubberband) {
        drawRubberband();
        return;
    }

    const int BUTTONS_COUNT = mButtons.size();
    const int CONFIG_MODE = mSettingsHelper->getConfigMode() ? 1 : 0;

    for (int i = 0; i < BUTTONS_COUNT; i++) {
        Button* button = mButtons[i];

        if (!button->isVisible()) {
            continue;
        }

        const OverlayPushConstants PUSH_CONSTANTS {
            static_cast<float>(mCanvasWidth),
            static_cast<float>(mCanvasHeight),
            static_cast<float>(button->getX()),
            static_cast<float>(button->getY()),
            static_cast<float>(button->getWidth()),
            static_cast<float>(button->getHeight()),
            i,
            button->isPressed() ? 1 : 0,
            CONFIG_MODE
        };

        vkCmdPushConstants(mCommandBuffer, mOverlayPipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0, sizeof(OverlayPushConstants), &PUSH_CONSTANTS);

        vkCmdDraw(mCommandBuffer, 6, 1, 0, 0);
    }
}

/**
 * Draw rubberband outline while resizing the window.
 */
void
Canvas::drawRubberband() {
    const int CONFIG_MODE = mSettingsHelper->getConfigMode() ? 1 : 0;

    const OverlayPushConstants PUSH_CONSTANTS {
        static_cast<float>(mCanvasWidth),
        static_cast<float>(mCanvasHeight),
        static_cast<float>(mResizeRubberband.x()),
        static_cast<float>(mResizeRubberband.y()),
        static_cast<float>(mResizeRubberband.width()),
        static_cast<float>(mResizeRubberband.height()),
        5,
        0,
        CONFIG_MODE
    };

    vkCmdPushConstants(mCommandBuffer, mOverlayPipelineLayout,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        0, sizeof(OverlayPushConstants), &PUSH_CONSTANTS);

    vkCmdDraw(mCommandBuffer, 6, 1, 0, 0);
}

/**
 * Create method for Vulkan swapchain.
 */
bool
Canvas::createSwapchain() {
    // Surface Capabilities.
    VkSurfaceCapabilitiesKHR capabilities{};
    VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        mPhysicalDevice, mSurface, &capabilities);

    if (result != VK_SUCCESS) {
        cout << "Failed to query surface capabilities: " <<
            result << "." << endl;
        return false;
    }

    if (!(capabilities.supportedUsageFlags &
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {
        cout << "Surface does not support color attachment usage."
            << endl;
        return false;
    }

    // Surface Formats.
    uint32_t formatCount = 0;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(mPhysicalDevice,
        mSurface, &formatCount, nullptr);

    if (result != VK_SUCCESS || formatCount == 0) {
        cout << "Failed to query surface formats." << endl;
        return false;
    }

    vector<VkSurfaceFormatKHR> surfaceFormats(formatCount);

    result = vkGetPhysicalDeviceSurfaceFormatsKHR(mPhysicalDevice,
        mSurface, &formatCount, surfaceFormats.data());

    if (result != VK_SUCCESS) {
        cout << "Failed to retrieve surface formats." << endl;
        return false;
    }

    // Select the application format.
    VkSurfaceFormatKHR surfaceFormat{};
    bool formatFound = false;

    for (VkSurfaceFormatKHR format : surfaceFormats) {
        if (format.format == VK_FORMAT_B8G8R8A8_UNORM &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surfaceFormat = format;
            formatFound = true;
            break;
        }
    }

    if (!formatFound) {
        for (VkSurfaceFormatKHR format : surfaceFormats) {
            if (format.format == VK_FORMAT_B8G8R8A8_UNORM) {
                surfaceFormat = format;
                formatFound = true;
                break;
            }
        }
    }

    if (!formatFound && surfaceFormats.size() == 1 &&
        surfaceFormats[0].format == VK_FORMAT_UNDEFINED) {
        surfaceFormat = {
            VK_FORMAT_B8G8R8A8_UNORM,
            surfaceFormats[0].colorSpace
        };
        formatFound = true;
    }

    if (!formatFound) {
        cout << "Required swapchain format is unavailable." << endl;
        return false;
    }

    // Swapchain Extent.
    VkExtent2D extent{};

    if (capabilities.currentExtent.width != UINT32_MAX) {
        extent = capabilities.currentExtent;
    }
    else {
        const int REQUESTED_WIDTH =
            mSettingsHelper->getCanvasWidth();
        const int REQUESTED_HEIGHT =
            mSettingsHelper->getCanvasHeight();

        if (REQUESTED_WIDTH <= 0 || REQUESTED_HEIGHT <= 0) {
            return false;
        }

        extent.width = static_cast<uint32_t>(REQUESTED_WIDTH);
        extent.height = static_cast<uint32_t>(REQUESTED_HEIGHT);

        if (extent.width < capabilities.minImageExtent.width) {
            extent.width = capabilities.minImageExtent.width;
        }
        if (extent.width > capabilities.maxImageExtent.width) {
            extent.width = capabilities.maxImageExtent.width;
        }
        if (extent.height < capabilities.minImageExtent.height) {
            extent.height = capabilities.minImageExtent.height;
        }
        if (extent.height > capabilities.maxImageExtent.height) {
            extent.height = capabilities.maxImageExtent.height;
        }
    }

    if (extent.width == 0 || extent.height == 0) {
        return false;
    }

    // Image Count.
    uint32_t imageCount = capabilities.minImageCount;

    if (imageCount < 2) {
        imageCount = 2;
    }
    if (capabilities.maxImageCount > 0 &&
        imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    // Composite Alpha.
    const VkCompositeAlphaFlagBitsKHR ALPHA_MODES[] = {
        VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
    };

    VkCompositeAlphaFlagBitsKHR compositeAlpha =
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    bool alphaFound = false;

    for (VkCompositeAlphaFlagBitsKHR mode : ALPHA_MODES) {
        if (capabilities.supportedCompositeAlpha & mode) {
            compositeAlpha = mode;
            alphaFound = true;
            break;
        }
    }

    if (!alphaFound) {
        cout << "No supported composite alpha mode." << endl;
        return false;
    }

    // Create Swapchain.
    const VkSwapchainKHR OLD_SWAPCHAIN = mSwapchain;

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = mSurface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = compositeAlpha;
    createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = OLD_SWAPCHAIN;

    VkSwapchainKHR newSwapchain = VK_NULL_HANDLE;

    result = vkCreateSwapchainKHR(mDevice, &createInfo, nullptr,
        &newSwapchain);

    if (result != VK_SUCCESS) {
        cout << "Failed to create swapchain: " << result << "."
            << endl;
        return false;
    }

    // Retrieve Swapchain Images.
    uint32_t newImageCount = 0;

    result = vkGetSwapchainImagesKHR(mDevice, newSwapchain,
        &newImageCount, nullptr);

    if (result != VK_SUCCESS || newImageCount == 0) {
        vkDestroySwapchainKHR(mDevice, newSwapchain, nullptr);
        cout << "Failed to retrieve swapchain image count." << endl;
        return false;
    }

    vector<VkImage> newImages(newImageCount);

    result = vkGetSwapchainImagesKHR(mDevice, newSwapchain,
        &newImageCount, newImages.data());

    if (result != VK_SUCCESS) {
        vkDestroySwapchainKHR(mDevice, newSwapchain, nullptr);
        cout << "Failed to retrieve swapchain images." << endl;
        return false;
    }

    // Create Swapchain Image Views.
    vector<VkImageView> newImageViews(
        newImageCount, VK_NULL_HANDLE);

    for (size_t i = 0; i < newImages.size(); i++) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = newImages[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = surfaceFormat.format;
        viewInfo.components = {
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY
        };
        viewInfo.subresourceRange = {
            VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1
        };

        result = vkCreateImageView(mDevice, &viewInfo, nullptr,
            &newImageViews[i]);

        if (result != VK_SUCCESS) {
            for (VkImageView imageView : newImageViews) {
                if (imageView != VK_NULL_HANDLE) {
                    vkDestroyImageView(mDevice, imageView, nullptr);
                }
            }

            vkDestroySwapchainKHR(mDevice, newSwapchain, nullptr);

            cout << "Failed to create swapchain image view "
                << i << "." << endl;
            return false;
        }
    }

    // Replace Previous Swapchain.
    if (OLD_SWAPCHAIN != VK_NULL_HANDLE) {
        destroySwapchain();
    }

    mSwapchain = newSwapchain;
    mSwapchainImages = newImages;
    mSwapchainImageViews = newImageViews;
    mCanvasWidth = extent.width;
    mCanvasHeight = extent.height;

    return true;
}

/**
 * Destroy method for Vulkan swapchain.
 */
void
Canvas::destroySwapchain() {
    if (mDevice == VK_NULL_HANDLE) {
        return;
    }

    // Swapchain Image Views.
    for (VkImageView imageView : mSwapchainImageViews) {
        if (imageView != VK_NULL_HANDLE) {
            vkDestroyImageView(mDevice, imageView, nullptr);
        }
    }

    mSwapchainImageViews.clear();
    mSwapchainImages.clear();

    // Swapchain.
    if (mSwapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(mDevice, mSwapchain, nullptr);
        mSwapchain = VK_NULL_HANDLE;
    }
}

/**
 * Recreate method for Vulkan swapchain.
 */
bool
Canvas::recreateSwapchain() {
    // Save previous Canvas dimensions.
    const int OLD_WIDTH = mCanvasWidth;
    const int OLD_HEIGHT = mCanvasHeight;

    // Wait for pending rendering and presentation.
    const VkResult WAIT_RESULT = vkQueueWaitIdle(mGraphicsQueue);
    if (WAIT_RESULT != VK_SUCCESS) {
        cout << "Failed to wait for graphics queue: " << WAIT_RESULT <<
            "." << endl;
        return false;
    }

    // Create replacement swapchain.
    if (!createSwapchain()) {
        return false;
    }

    // Resize Rose coordinates.
    resizeRose(OLD_WIDTH, OLD_HEIGHT);

    // Destroy Previous Render Finished Semaphores.
    for (VkSemaphore semaphore : mRenderFinishedSemaphores) {
        if (semaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(mDevice, semaphore, nullptr);
        }
    }
    mRenderFinishedSemaphores.clear();

    // Create Render Finished Semaphores for new images.
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    mRenderFinishedSemaphores.resize(mSwapchainImages.size(),
        VK_NULL_HANDLE);

    for (unsigned i = 0; i < mRenderFinishedSemaphores.size(); i++) {
        if (vkCreateSemaphore(mDevice, &semaphoreInfo, nullptr,
            &mRenderFinishedSemaphores[i]) != VK_SUCCESS) {
            cout << "Failed to create render finished semaphore "
                << i << "." << endl;
            for (VkSemaphore semaphore : mRenderFinishedSemaphores) {
                if (semaphore != VK_NULL_HANDLE) {
                    vkDestroySemaphore(mDevice, semaphore, nullptr);
                }
            }
            mRenderFinishedSemaphores.clear();
            return false;
        }
    }

    return true;
}

/**
 * Resize Rose coordinates while preserving animation state.
 */
void
Canvas::resizeRose(int oldWidth, int oldHeight) {
    const float OLD_CENTER_X = mRoseCenterX;
    const float OLD_CENTER_Y = mRoseCenterY;
    const float OLD_RADIUS = mRoseRadius;

    const float NEW_CENTER_X = mCanvasWidth / 2.0f;
    const float NEW_CENTER_Y = mCanvasHeight / 2.0f;
    const float NEW_RADIUS = floor(min(NEW_CENTER_X, NEW_CENTER_Y) *
        4.0f / 9.0f);

    const float SCALE = OLD_RADIUS > 0.0f ?
        NEW_RADIUS / OLD_RADIUS : 1.0f;

    // Transform existing trail dots.
    const unsigned TRAIL_COUNT = min(mRoseDotCount, static_cast<unsigned>
        (mRoseTrailCapacity));

    for (unsigned i = 0; i < TRAIL_COUNT; i++) {
        const unsigned DOT_INDEX = (mRoseHead + mRoseTrailCapacity -
            TRAIL_COUNT + i) % mRoseTrailCapacity;
        RoseDot& DOT = mRoseDots[DOT_INDEX];
        DOT.x = NEW_CENTER_X + (DOT.x - OLD_CENTER_X) * SCALE;
        DOT.y = NEW_CENTER_Y + (DOT.y - OLD_CENTER_Y) * SCALE;
    }

    // Update animation geometry without resetting its phase.
    mRoseCenterX = NEW_CENTER_X;
    mRoseCenterY = NEW_CENTER_Y;
    mRoseRadius = NEW_RADIUS;

    mRoseC0 *= SCALE;
    mRoseC1 *= SCALE;
}

/**
 * Provides a binary shader from app resources folder.
 */
vector<char>
Canvas::getShaderFile(const string filename) {
    const string FILEPATH = string(SHADER_DIR) + filename;
    ifstream file(FILEPATH, ios::ate | ios::binary);
    if (!file.is_open()) {
        throw runtime_error(string(APP_NAME) + ": Failed to open shader "
            "file, FATAL: " + FILEPATH + ".");
    }

    const size_t FILE_SIZE = static_cast<size_t>(file.tellg());
    vector<char> buffer(FILE_SIZE);

    file.seekg(0);
    file.read(buffer.data(), static_cast<streamsize>(FILE_SIZE));

    return buffer;
}

/**
 * Instantiates a ShaderModule from a binary shader.
 */
VkShaderModule
Canvas::getShaderModule(const vector<char> code) {
    if (code.empty()) {
        throw runtime_error(string(APP_NAME) + ": Shader code is empty, "
            "FATAL.");
    }

    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(
        code.data());

    VkShaderModule shaderModule;
    if (vkCreateShaderModule(mDevice, &createInfo, nullptr,
        &shaderModule) != VK_SUCCESS) {
        throw runtime_error(string(APP_NAME) + ": Failed to create "
            "shader module, FATAL.");
    }

    return shaderModule;
}
