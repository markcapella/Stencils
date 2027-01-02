
#pragma once

// C++ Headers.
#include <chrono>
#include <random>
#include <string>
#include <vector>
using namespace std;

// X11 Headers.
#include <X11/Xlib.h>

// Vulkan Headers.
#define VK_USE_PLATFORM_XLIB_KHR
#include <vulkan/vulkan.h>

class Button;
class PinButton;
class QuitButton;
class ConfigButton;
class MoveButton;
class SizeButton;

/**
 * Canvas class.
 */
class Canvas {

    public:

        /**
         * Rose animation dot.
         */
        struct RoseDot {
            float x{0.0f};
            float y{0.0f};
            float red{0.0f};
            float green{0.0f};
            float blue{0.0f};
        };

        /**
         * Animation PushConstants.
         */
        struct alignas(16) PushConstants {
            float canvasWidth;
            float canvasHeight;
            float time;
            float dotSize;
            float trailLength;
            float animationOpacity;
            int useCustomTrailColor;
            float customTrailRed;
            float customTrailGreen;
            float customTrailBlue;
        };

        /**
         * Glow PushConstants.
         */
        struct GlowPushConstants {
            float center[2];
            float radius;
            float intensity;
            float color[4];
        };

        /**
         * Button PushConstants.
         */
        struct OverlayPushConstants {
            float canvasWidth;
            float canvasHeight;
            float buttonX;
            float buttonY;
            float buttonWidth;
            float buttonHeight;
            int buttonType;
            int buttonPressed;
            int configMode;
        };

        /**
         * Canvas constructor.
         */
        Canvas(Window window);

        /**
         * Canvas destructor.
         */
        ~Canvas();

        /**
         * Init method for Vulkan graphics tools.
         */
        bool initCanvas();

        /**
         * Draw the canvas.
         */
        bool drawCanvas();

        /**
         * Uninit method for Vulkan graphics tools.
         */
        void uninitCanvas();

        /**
         * Return number of control buttons.
         */
        int getButtonCount() const;

        /**
         * Return a control button.
         */
        Button* getButton(const int index) const;

    private:

        /**
         * This method defines the Control buttons.
         */
        void createAllWindowButtons();

    public:

        /**
         * This method updates the defined Control buttons.
         */
        void updateAllWindowButtons();

        /**
         * Setter for resizing Rubberband size.
         */
        void setResizeRubberband(QRect rect);

    private:

        /**
         * Initialize Rose animation.
         */
        void initializeRose();

        /**
         * Generate a random Rose B parameter.
         */
        float randomRoseB();

        /**
         * Generate a random Rose C parameter.
         */
        float randomRoseC();

        /**
         * Update Rose animation at 30 frames per second.
         */
        void updateRose();

        /**
         * Generate one Rose animation frame.
         */
        void updateRoseFrame();

        /**
         * Create the Rose vertex buffer.
         */
        bool createRoseBuffer();

        /**
         * Create method for Vulkan background glow pipeline.
         */
        bool createGlowPipeline();

        /**
         * Create method for Vulkan button pipeline.
         */
        bool createOverlayPipeline();

        /**
         * Draw the Canvas buttons.
         */
        void drawOverlays();

        /**
         * Draw rubberband outline while resizing the window.
         */
        void drawRubberband();

        /**
         * Create the swapchain.
         */
        bool createSwapchain();

        /**
         * Destroy method for Vulkan swapchain.
         */
        void destroySwapchain();

        /**
         * Recreates the swapchain after a window resize.
         */
        bool recreateSwapchain();

        /**
         * Resize Rose coordinates while preserving animation state.
         */
        void resizeRose(int oldWidth, int oldHeight);

        /**
         * Provides a binary shader from app resources folder.
         */
        vector<char> getShaderFile(const string filename);

        /**
         * Instantiates a ShaderModule from a binary shader.
         */
        VkShaderModule getShaderModule(const vector<char> code);

        /**
         * Members.
         */
        Window mWindow{};

        bool mInitialized{false};

        unsigned mCanvasWidth{0};
        unsigned mCanvasHeight{0};

        // Control Buttons.
        vector<Button*> mButtons;

        PinButton* mPinButton = nullptr;
        QuitButton* mQuitButton = nullptr;
        ConfigButton* mConfigButton = nullptr;
        MoveButton* mMoveButton = nullptr;
        SizeButton* mSizeButton = nullptr;

        // Rubberband overlay.
        QRect mResizeRubberband;
        bool mShowResizeRubberband = false;

        // Overlay rendering.
        VkPipelineLayout mOverlayPipelineLayout{VK_NULL_HANDLE};
        VkPipeline mOverlayPipeline{VK_NULL_HANDLE};

        VkShaderModule mOverlayVertShaderModule{VK_NULL_HANDLE};
        VkShaderModule mOverlayFragShaderModule{VK_NULL_HANDLE};

        // Vulkan Canvas Core Objects.
        VkInstance       mInstance{VK_NULL_HANDLE};
        VkSurfaceKHR     mSurface{VK_NULL_HANDLE};
        VkPhysicalDevice mPhysicalDevice{VK_NULL_HANDLE};
        VkDevice         mDevice{VK_NULL_HANDLE};
        VkQueue          mGraphicsQueue{VK_NULL_HANDLE};
        int              mGraphicsQueueFamilyIndex{-1};

        // Vulkan Canvas Swapchain & Pipeline.
        VkSwapchainKHR      mSwapchain{VK_NULL_HANDLE};
        std::vector<VkImage> mSwapchainImages;
        std::vector<VkImageView> mSwapchainImageViews;
        VkPipelineLayout    mPipelineLayout{VK_NULL_HANDLE};
        VkPipeline          mGraphicsPipeline{VK_NULL_HANDLE};

        VkShaderModule      mRoseVertShaderModule{VK_NULL_HANDLE};
        VkShaderModule      mRoseFragShaderModule{VK_NULL_HANDLE};

        // Vulkan Canvas Command Buffers & Sync.
        VkCommandPool   mCommandPool{VK_NULL_HANDLE};
        VkCommandBuffer mCommandBuffer{VK_NULL_HANDLE};
        VkSemaphore     mImageAvailableSemaphore{VK_NULL_HANDLE};
        VkFence         mInFlightFence{VK_NULL_HANDLE};

        vector<VkSemaphore> mRenderFinishedSemaphores;

        // Rose Animation.
        vector<RoseDot> mRoseDots;
        unsigned mRoseDotCount{0};
        unsigned mRoseHead{0};

        int mRoseStep{-1};
        int mRoseTrailLength{-1};
        unsigned mRoseTrailCapacity{0};

        unsigned mRoseFrame{0};
        unsigned mRoseAngle{0};

        float mRoseTransition{0.0f};

        float mRoseA0{0.0f};
        float mRoseB0{0.0f};
        float mRoseC0{0.0f};

        float mRoseA1{0.0f};
        float mRoseB1{0.0f};
        float mRoseC1{0.0f};

        float mRoseCenterX{0.0f};
        float mRoseCenterY{0.0f};
        float mRoseRadius{0.0f};

        chrono::steady_clock::time_point mRoseLastUpdate{
            chrono::steady_clock::now()
        };
        double mRoseOwed{0.0};

        mt19937 mRoseRandom{random_device{}()};

        // Trails.
        VkBuffer mRoseBuffer{VK_NULL_HANDLE};
        VkDeviceMemory mRoseBufferMemory{VK_NULL_HANDLE};
        void* mRoseMappedMemory{nullptr};

        // Background glow.
        VkPipelineLayout mGlowPipelineLayout{};
        VkPipeline mGlowPipeline{};

        VkShaderModule mGlowVertShaderModule{VK_NULL_HANDLE};
        VkShaderModule mGlowFragShaderModule{VK_NULL_HANDLE};

};
