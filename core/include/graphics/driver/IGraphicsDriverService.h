#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H
#define EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Result.h> // Result
#include <common/Version.h> // Version
#include <service/Service.h>

#include <string> // std::string

namespace Earendil::Graphics
{
	class IGraphicsDevice;
	class IGraphicsOutputDevice;

	/**
	 * @brief Platform and vendor agnostic type representing a graphics driver version.
	 * The number of version numbers is arbitrary. 4 is usually enough for :
	 * - Major
	 * - Minor
	 * - Patch
	 * - Build
	 */
	using GraphicsDriverVersion = Earendil::Version<4>;

	enum class GraphicsDriverCompatibility
	{
		INCOMPATIBLE,
		COMPATIBLE_OUTDATED,
		COMPATIBLE_UP_TO_DATE
	};

	struct IGraphicsDriverServiceContext
	{
	public:
		/**
		 * @brief Mandatory, current active graphics device, such as NVIDIA/AMD/Intel GPU
		 */
		const IGraphicsDevice& GraphicsDevice;
	};

	/**
	 * @brief Service for exposing graphics device driver features and details.
	 */
	class IGraphicsDriverService
	{
	public:
		using ContextCompatibilityType = Earendil::Graphics::IGraphicsDriverServiceContext;

		virtual ~IGraphicsDriverService() = default;

		/**
		 * @brief See IsContextCompatible_Internal for virtual implementation overridden by each derived class.
		 * @param Context
		 * @return
		 */
		[[nodiscard]] EARENDIL_API bool IsContextCompatible(ContextCompatibilityType Context) const;

		/**
		 * @brief Getter for the graphics driver current version, as a universal Version struct. It is useful for comparision between driver versions.
		 * @return The current driver version.
		 */
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::GraphicsDriverVersion, std::string> GetDriverVersion() const = 0;
		// Implement feature such as : agsCheckDriverVersion which should return if graphics driver is compatible, compatible but outdated or incompatible with current GAL
		[[nodiscard]] virtual Earendil::Result<Earendil::Graphics::GraphicsDriverCompatibility, std::string> GetCurrentDriverVersionCompatibility() const = 0;
		// Implement feature such as : agsGetVersionNumber (as string, for display) or NvAPI_SYS_GetDriverAndBranchVersion
		[[nodiscard]] virtual std::string GetDriverVersionDescription() const = 0;
		// Implement a clear shader cache like Unreal Engine -clearPSODriverCache
		[[nodiscard]] virtual void ClearShaderCache() const = 0;
		// TODO : add a utility wrapper class that returns the correct values for the specified IGraphicsDevice


		[[nodiscard]] static inline constexpr const std::string_view GetServiceUniqueName()
		{
			return "GRAPHICS_DRIVER_SERVICE";
		}

	protected:
		[[nodiscard]] virtual bool IsContextCompatible_Internal(const ContextCompatibilityType& Context) const = 0;
	};

	static_assert(Earendil::Service::ServiceInterface<IGraphicsDriverService>);
}


#endif // EARENDIL_CORE_GRAPHICS_DRIVER_GRAPHICS_DRIVER_SERVICE_H