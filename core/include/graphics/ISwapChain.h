#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_IGRAPHICS_SWAP_CHAIN_H
#define EARENDIL_CORE_GRAPHICS_IGRAPHICS_SWAP_CHAIN_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <graphics/DisplayMode.h> // ScreenMode, RefreshRate
#include <graphics/ResourceFormat.h> // ResourceFormatLayout, ResourceFormatValueTypeFlags, ResourceFormat
#include <graphics/IPlatformWindow.h> // WindowHandle
#include <graphics/resources/ResourceCreationDesc.h> // ResourceHandle

#include <memory> // std::shared_ptr, std::weak_ptr
#include <cstddef> // std::size_t
#include <optional> // std::optional
#include <cstdint> // std::uint32_t
#include <utility> // std::pair
#include <type_traits> // std::underlying_type_t

#include <graphics/IPlatformWindow.h> // Earendil::App::WindowHandle


namespace Earendil::Graphics
{
	class IGraphicsOutputDevice;

	/**
	 * For D3D, flip model swap chains only support : DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R10G10B10A2_UNORM*
	 * 
	 * Useful resource for Vulkan : https://www.intel.com/content/dam/develop/external/us/en/documents/api-without-secrets-introduction-to-vulkan-part-2-623623.pdf
	 * See DXGI recommendations : https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/for-best-performance--use-dxgi-flip-model
	 * 
	 * Flip modes are generally more performant and support multiplane/overlay composition, they also allow HDR content without clipping range (which usually happens with BTBLT).
	 * They allow windowed (and bordeless windowed) to be as effective as fullscreen exclusive, with faster ALT+TAB.
	 * 
	 * In modern Windows DWM (Desktop Window Manager), flip models can benefit from several optimization in different use cases :
	 * - Direct FLIP : the swapchain buffers match exactly the screen resolution and the window covers the whole screen.
	 *                 The swapchain presents to screen directly, bypassing DWM composition (minimal latency)
	 * - Direct FLIP with panel fitters : the swapchain buffers resolution are within some scaling factor (hardware-dependent, like from 0.5x to 4x) of the screen and the window covers the whole screen.
	 *                 The swapchain presents to screen directly, using the GPU scanout hardware to scale the image, bypassing DWM composition (minimal latency)
	 *                 The cursor might end up being stretched (check with DXGI_HARDWARE_COMPOSITION_SUPPORT_FLAG_CURSOR_STRETCHED)
	 * - Direct FLIP with MPO : the swapchain buffers resolution are within some scaling factor of the window size. The window doesn't have to cover the whole screen.
	 *                          DWM can decide to selectively bypass compositing and present that rect directly to screen using GPU scanout hardware.
	 *                          Limited number of these hardware overlay available
     * Whatever Direct FLIP scenario is encountered, DWM has bypassed compositing. This can be checked using Intel's PresentMon tool : https://game.intel.com/us/intel-presentmon/.
	 * If nothing else changes on the screen, the application will just continue bypassing DWM, outputting at maximum frequency and minimum latency, independently of DWM.
	 * If another application updates other content on screen on top of our application, DWM will "wake up" and peform composition on top, also known as "reverse composition" or keep using MPO hardware.
	 * - Reverse composition is possible, using DXGI_SWAP_EFFECT_FLIP_DISCARD, as DWM can reuse the buffer to draw the top content directly in place
	 * This is known as Independent Direct FLIP.
	 */
	enum class SwapChainPresentType
	{
		/**
		 * @brief Bit-block transfer, discard backbuffer content after Present (even if multiple backbuffers).
		 * This should be the most efficient bit-block transfer on most platforms.
		 * HDR content will be clipped to [0 ; 1] SDR.
		 * 
		 * @deprecated Bit-block swap present types are slower than flip and don't support HDR.
		 * 
		 * D3D : DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_DISCARD
		 */
		SWAP_BITBLT_DISCARD_BACK,
		/**
		 * @brief Bit-block transfer, keep backbuffer content after Present.
		 * This may not be the most efficient bit-block transfer on most platforms.
		 * This will ensure that all backbuffers will be presented in order, like a slideshow. This introduces more latency.
		 * HDR content will be clipped to [0 ; 1] SDR.
		 * 
		 * @deprecated Bit-block swap present types are slower than flip and don't support HDR.
		 * 
		 * D3D : DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_SEQUENTIAL
		 * Vulkan
		 */
		SWAP_BITBLT_PERSIST_BACK,
		/**
		 * @brief Flip models are not compatible with multisampled backbuffers, and are generally more
		 * efficient to Present than bit-block equivalents.
		 * Flip models will correctly display HDR if possible.
		 * Displays first and discard all backbuffer content after Present (even if multiple backbuffers).
		 *
		 * D3D12 : equivalent to DXGI_SWAP_EFFECT_FLIP_DISCARD
		 * Vulkan : equivalent to VK_PRESENT_MODE_IMMEDIATE_KHR (doesn't wait for vblank, presents immediately, may introduce tearing)
		 */
		SWAP_FLIP_DISCARD_BACK,
		/**
		 * @brief Flip models are not compatible with multisampled backbuffers, and are generally more
		 * efficient to Present than bit-block equivalents.
		 * Flip models will correctly display HDR if possible.
		 * 
		 * Displays backbuffers in order. Will wait if try to present new image and all backbuffers are in use.
		 * 
		 * 
		 * D3D12 : equivalent to DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL
		 * Vulkan : equivalent to VK_PRESENT_MODE_FIFO_KHR (waits for vblank, draws backbuffer in order)
		 * VK_PRESENT_MODE_MAILBOX_KHR (waits for vblank, may drop frames to draw the latest backbuffer entry, no tearing)
		 */
		SWAP_FLIP_PERSIST_BACK
	};

	namespace SwapChainPresentTypeHelper
	{
		/**
		 *  
		 * @param Type Candidate swap chain present type. 
		 * @return true if SWAP_FLIP_DISCARD_BACK or SWAP_FLIP_PERSIST_BACK, false otherwise.
		 */
		[[nodiscard]] constexpr bool IsPresentTypeFlip(SwapChainPresentType Type)
		{
			return Type == SwapChainPresentType::SWAP_FLIP_DISCARD_BACK || Type == SwapChainPresentType::SWAP_FLIP_PERSIST_BACK;
		}

		/*
		 * @param Type The BITBLT type to convert to the corresponding FLIP type.
		 * @return The matching FLIP type if BITBLT or the argument as-is if already a FLIP type.
		 */
		[[nodiscard]] constexpr SwapChainPresentType GetMatchingFlipPresentType(SwapChainPresentType Type)
		{
			switch (Type)
			{
			case Earendil::Graphics::SwapChainPresentType::SWAP_BITBLT_DISCARD_BACK:
				return SwapChainPresentType::SWAP_FLIP_DISCARD_BACK;
			case Earendil::Graphics::SwapChainPresentType::SWAP_BITBLT_PERSIST_BACK:
				return SwapChainPresentType::SWAP_FLIP_PERSIST_BACK;
			default:
				// Already a FLIP type
				return Type;
			}
		}
	};

	/**
	 * @brief Equivalent of DXGI_SCALING in D3D and VkPresentScalingFlagBitsEXT in Vulkan.
	 * 
	 * Used when the swap chain buffer size differs from the output window/surface size.
	 * 
	 * For older DXGI : DXGI_MODE_SCALING (for fullscreen monitor when the screen size differs from the backbuffer size).
	 */
	enum class SwapChainScalingMode
	{
		/**
		 * @brief Try to display the backbuffer's content without any scaling (one to one mapping of pixels).
		 * By default, the backbuffer should be displayed, aligned with the top left corner of the output.
		 * The rest of the non-covered presentation area will be filled the swapchain's background color.
		 * D3D DXGI_SCALING : DXGI_SCALING_NONE
		 * D3D DXGI_MODE_SCALING : DXGI_MODE_SCALING_CENTERED (fullscreen monitor)
		 * Vulkan : VK_PRESENT_SCALING_ONE_TO_ONE_BIT_EXT
		 */
		NO_STRETCH,
		/**
		 * @brief Stretch the backbuffer's content to fit the output size.
		 * If the aspect ratios don't match, the image might appear stretched non-uniformly.
		 * D3D DXGI_SCALING : DXGI_SCALING_STRETCH
		 * D3D DXGI_MODE_SCALING : DXGI_MODE_SCALING_STRETCHED (fullscreen monitor)
		 * Vulkan : VK_PRESENT_SCALING_STRETCH_BIT_EXT
		 */
		STRETCH_TO_FIT,
		/**
		 * @brief Try to scale the backbuffer's content to fit the output size, while maintaining
		 * aspect ratio, placing the image at the center of the screen.
		 * Can insert black bars to fill the rest of the output.
		 * D3D DXGI_SCALING : DXGI_SCALING_ASPECT_RATIO_STRETCH
		 * D3D DXGI_MODE_SCALING : DXGI_MODE_SCALING_STRETCHED, doesn't respect aspect ratio (fullscreen monitor)
		 * Vulkan : VK_PRESENT_SCALING_ASPECT_RATIO_STRETCH_BIT_EXT
		 */
		STRETCH_MAINTAIN_ASPECT_RATIO,
	};

	enum class SwapChainAlphaMode
	{
		/**
		 * @brief The color components are expected to be pre-multiplied by the alpha component.
		 * 
		 * D3D (see DXGI_SWAP_CHAIN_DESC1) : DXGI_ALPHA_MODE::DXGI_ALPHA_MODE_PREMULTIPLIED
		 * Vulkan : VkCompositeAlphaFlagBitsKHR::VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR
		 */
		PREMULTIPLED,
		/**
		 * @brief Regular alpha blending. The color components will be multiplied by the alpha component
		 * by the system compositor.
		 *
		 * D3D (see DXGI_SWAP_CHAIN_DESC1) : DXGI_ALPHA_MODE::DXGI_ALPHA_MODE_STRAIGHT
		 * Vulkan : VkCompositeAlphaFlagBitsKHR::VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR
		 */
		ALPHA_BLENDING,
		/**
		 * @brief Ignores the alpha value and treats the backbuffer as opaque (alpha = 1.0) during Present.
		 *
		 * D3D (see DXGI_SWAP_CHAIN_DESC1) : DXGI_ALPHA_MODE::DXGI_ALPHA_MODE_IGNORE
		 * Vulkan : VSwapChainBufferSettingskCompositeAlphaFlagBitsKHR::VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
		 */
		IGNORE_ALPHA
	};

	/**
	 * @brief A struct that holds all the settings required to set up the buffers of a swap chain.
	 * Can be used during swap chain creation or buffer resizing.
	 * All buffers of a swap chain will be created with the same resolution and resource format.
	 * 
	 * A IsValid method is provided to check that the values are correct.
	 */
	struct SwapChainBufferSettings
	{
	public:
		/**
		 * @brief The width of all the buffers in the swap chain, in pixels.
		 * Some platforms may allow this value to be 0, to indicate that the buffer width
		 * should match that of the window.
		 */
		std::size_t Width;
		/**
		 * @brief The height of all the buffers in the swap chain, in pixels.
		 * Some platforms may allow this value to be 0, to indicate that the buffer height
		 * should match that of the window.
		 */
		std::size_t Height;
		/**
		 * @brief Numbers of buffer in the swap chain, including front buffer. Must be at least 1, for the mandatory front-buffer.
		 */
		std::size_t BufferCount;

		/**
		 * The resource format of all the buffers in the swap chain. Please check that it has the ResourceFormatUsageFlags::DISPLAYABLE.
		 */
		ResourceFormat Format;

	public:
		constexpr bool IsValid() const
		{
			return Width > 0 && Height > 0 && BufferCount > 0 && Format.IsValid();
		}
	};

	enum class SwapChainCreationFlags : std::uint8_t
	{
		NONE = 0,
		/**
		 * @brief Prevents the system from applying a rotation to the fullscreen backbuffer when presenting to
		 * a rotated output. This only applies to fullscreen and implies that rotation is handled on the application
		 * side (pre-rotation, the backbuffer can be displayed "as is").
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_NONPREROTATED
		 */
		NO_FULLSCREEN_ROTATION = 1,
		/**
		 * @brief Allow the swap chain to change the fullscreen state after creation.
		 * 
		 * See : https://developer.nvidia.com/blog/advanced-api-performance-swap-chains/ for performance recommendations
		 * 
		 * Use the DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH flag consciously.
		 * - The flag is not necessary to achieve unlimited frame rates (see earlier note) if your window size matches the current screen resolution
		 * - If this flag is set, trying to change the resolution using ResizeTarget before calling SetFullScreenState(TRUE) works fine and the framerate will be unlimited
		 * - If this flag is not set, trying to change resolution using ResizeTarget before calling SetFullScreenState(TRUE) results in no change of display resolution. Your target is stretched to the current resolution and the frame rate is limited.
		 * 
		 * See : https://learn.microsoft.com/en-us/windows/win32/direct3darticles/dxgi-best-practices#full-screen-issues
		 * If DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH, you can't use ResizeTarget to change target mode and DXGI defaults to screen resolution when creating fullscreen swapchain regardless of specified resolution.
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH
		 */
		ALLOW_CHANGE_FULLSCREEN_STATE = 1 << 1,
		/**
		 * @brief
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT, DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED
		 * Forces SWAP_FLIP_PERSIST_BACK.
		 * Vulkan : VkSwapchainCreateFlagBitsKHR::VK_SWAPCHAIN_CREATE_PROTECTED_BIT_KHR 
		 */
		USE_HARDWARE_PROTECTION = 1 << 2,
		/**
		 * @brief Makes the presented content unavailable to duplicated displays, recording softwares and remote connections.
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY (and SetWindowDisplayAffinity with WDA_MONITOR if windowed)
		 */
		DISALLOW_DUPLICATION = 1 << 3,
		/**
		 * @brief Allows the swap chain to wait for Present to finish before queueing a new frame in the backbuffer.
		 * Sets up an event object that can be used to notify to start rendering once it's ready (after Present has finished).
		 * 
		 * Avoids the typical latency between rendering a frame and actually displaying it.
		 * The maximum number of frames that the CPU can be ahead of the GPU can be specified.
		 * Higher values allow more buffering, which can improve performance but increase latency.
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT, with IDXGISwapChain2::SetMaximumFrameLatency and IDXGISwapChain2::GetFrameLatencyWaitableObject
		 */
		WAIT_FOR_PRESENT = 1 << 4,
		/**
		 * @brief Create an overlay swap chain (in case of multi-plane rendering).
		 * See IGraphicsOutputDevice::SupportsHardwareMultiplaneOverlayComposition
		 * 
		 * D3D : don't use DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER as it is only for with CoreWindow, 
		         Check support with the coarse IDXGIOutput2::SupportsOverlays 
				 Or the more precise IDXGIOutput3::CheckOverlaySupport for a specific format and IDXGIOutput4::CheckOverlayColorSpaceSupport for a specific format in a display color space
				 IDXGIOutput6::CheckHardwareCompositionSupport
		 */
		OVERLAY = 1 << 5,
		/**
		 * @brief Allow tearing and support for VRR.
		 * 
		 * D3D : DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING
		 */
		ALLOW_TEARING_IF_SUPPORTED = 1 << 6,
	};

	/**
	 * @brief 
	 * 
	 * D3D : DXGI_USAGE
	 * Vulkan : VkImageUsageFlagBits
	 */
	enum class ResourceUsageFlags
	{
		/**
		 * D3D : DXGI_USAGE_BACK_BUFFER (not mandatory when creating a swap chain, set automatically)
		 */
		BACK_BUFFER,
		RENDER_TARGET_ATTACHMENT,
		UAV,
		SHADER_INPUT
		// D3D : DXGI_USAGE_SHARED
		// SHARED,
	};

	/**
	 * @brief Equivalent of DXGI_SWAP_CHAIN_DESC/DXGI_SWAP_CHAIN_DESC1 in D3D.
	 * 
	 * Stereo is not supported.
	 * 
	 * See : https://learn.microsoft.com/en-us/windows/uwp/gaming/reduce-latency-with-dxgi-1-3-swap-chains
	 */
	struct SwapChainCreationSettings
	{
	public:
		SwapChainBufferSettings BufferSettings;
		// No multisample settings for backbuffer. You should create a separate MSAA RT, resolve manually to the backbuffer
		// std::optional<MultisampleRasterizationDesc> MultisampleSettings{ std::nullopt };
		// TODO : backbuffer(s) usage flags
		RefreshRate RefreshRateRational{ 60u, 1u };
		ScreenMode ScreenState;
		SwapChainScalingMode Scaling;
		SwapChainPresentType PresentType;
		/**
		 * If a swapchain is created with an alpha blended mode, it must be set to overlay.
		 * Only SwapChainAlphaMode::IGNORE_ALPHA is always supported
		 */
		std::optional<SwapChainAlphaMode> Alpha;
		std::underlying_type_t<SwapChainCreationFlags> CreationFlags;
		std::weak_ptr<IGraphicsOutputDevice> RestrictedOutput;
		// Must not be nullptr
		WindowHandle Window{ nullptr };
	};

	/**
	 * See tips from NVidia : https://developer.nvidia.com/blog/advanced-api-performance-swap-chains/
	 */
	class EARENDIL_API ISwapChain
	{
	public:
		virtual ~ISwapChain() = default;
		/**
		 * @brief Sets a specific screen mode (such as fullscreen or windowed) on TargetDevice or the current output device (if TargetDevice is nullptr).
		 * The swap chain must have been created with SwapChainCreationFlags::ALLOW_CHANGE_FULLSCREEN_STATE.
		 * @param FullScreenMode The new screen mode.
		 * @param TargetDevice The target output device. If nullptr (default), it should use the current output device.
		 */
		virtual void SetFullScreenState(ScreenMode FullScreenMode, std::shared_ptr<IGraphicsOutputDevice> TargetDevice = nullptr) = 0;
		[[nodiscard]] virtual ScreenMode GetFullScreenState() const = 0;
		/**
		 * @brief Gets the output device that contains the majority of the window (if the window covers several outputs).
		 * @return The output device, or nullptr if the currently rendering to an off-screen composition surface.
		 */
		[[nodiscard]] virtual IGraphicsOutputDevice* GetCurrentMajorOutputDevice() const = 0;
		[[nodiscard]] virtual IGraphicsOutputDevice* GetCurrentRestrictedOutput() const = 0;

		/**
		 * Can block.
		 */
		virtual void Present() = 0;

		/**
		 * @return The number of times Present has been called.
		 */
		[[nodiscard]] virtual std::size_t GetPresentCount() const = 0;

		[[nodiscard]] virtual bool IsRotationSupported() const = 0;

		virtual void SetRotation(MonitorRotation NewRotation) = 0;

		[[nodiscard]] virtual MonitorRotation GetRotation() = 0;

		[[nodiscard]] virtual std::size_t GetBackbufferIndex() const = 0;

		/**
		 * @return The window being rendered to or nullptr if rendering to an off-screen composition surface.
		 */
		[[nodiscard]] virtual WindowHandle GetAssociatedWindow() const = 0;

		/**
		 * @return true if rendering to a valid output (screen), false if rendering to an offscreen composition surface.
		 */
		[[nodiscard]] virtual bool IsRenderingDirectlyToOutput() const
		{
			return GetCurrentMajorOutputDevice() == nullptr || GetAssociatedWindow() == nullptr;
		}

		/**
		 * Can change the number of buffers.
		 * @param NewSettings
		 */
		virtual void ResizeSwapChain(const SwapChainBufferSettings& NewSettings) = 0;
		virtual void SetBufferCount(std::size_t NewBufferCount) = 0;
		[[nodiscard]] virtual std::size_t GetBufferCount() const = 0;
		[[nodiscard]] virtual Earendil::Graphics::Resources::ResourceHandle GetBuffer(std::size_t BufferIndex) const = 0;
		virtual void SetBufferFormat(ResourceFormat NewBufferFormat) = 0;
		[[nodiscard]] virtual ResourceFormat GetBufferFormat() const = 0;


		/**
		 * Frame latency is the number of frames that are allowed to be stored in a driver presentation queue before submission for display (enqueued by a call to Present).
		 * Latency is often used to control how the CPU chooses between responding to user input and frames that are in the render queue.
		 * It is often beneficial for applications that have no user input (for example, video playback) to queue more than 3 frames of data.
		 * 
		 * 
		 * If MaxFrames is reached, further Present calls may block.
		 * Use this to control latency.
		 * Also called maximum pre-rendered frames.
		 * 
		 * 
		 * By default, this is 3 on Win 10+, 1 for Win 8 and below.
		 * 
		 * Set to 1 for lowest latency, if you enable tearing to support VRR : use SetLowestLatencyMaxQueuedFramesLimit (which will likely call SetMaxQueuedFramesLimit).
		 * @param MaxFrames 
		 */
		virtual void SetMaxQueuedFramesLimit(std::size_t MaxFrames) = 0;
		virtual void ResetMaxQueuedFramesLimitToDefault() = 0;
		virtual std::size_t GetMaxQueuedFramesLimit() const = 0;
		virtual void SetLowestLatencyMaxQueuedFramesLimit() = 0;
		virtual void WaitBlockingOnLastPresentFinished() = 0;

		// TODO : add a setter and getter for background color
		// TODO : add a getter SupportsTearing() or at least pass it from logical device
	};
}

ENUM_BITFLAG_OPERATORS(Earendil::Graphics::SwapChainCreationFlags)

#endif // EARENDIL_CORE_GRAPHICS_IGRAPHICS_SWAP_CHAIN_H