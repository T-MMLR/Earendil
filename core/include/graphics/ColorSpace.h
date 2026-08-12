#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H
#define EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT
#include <graphics/DisplayMode.h> // HDRStandard
#include <cstdint> // std::uint32_t, std::size_t
#include <array> // std::array
#include <optional> // std::optional
#include <cstddef>

/*
  See : https://docs.blender.org/manual/en/latest/render/color_management/color_spaces.html
  https://en.wikipedia.org/wiki/List_of_color_spaces_and_their_uses
  https://photo.stackexchange.com/questions/75517/why-are-the-color-spaces-we-have-access-to-incomplete

  Blender considers that a color space is :
  - The color of the 3 primaries
  - The white point (reference value for pure white light when all 3 primaries are combined at the same intensity)
    This is the chromaticity of a white object under an illuminant.
  - A transfer function/response curve

  In Blender, input data (textures, vertex colors) has an associated color space. Specific textures like normal maps are considered non-color, linear.

  Rendering, compositing and lighting calculations are done in linear space;

  Blender supports displays and image of the following color spaces (through its OCIO configuration file) :
  - sRGB (Rec.709 primaries, D65 white point)
  - Rec.2020 (WCG)
  - Rec.1886
  - Display P3 (Apple)
  - Rec.2100 PQ EOTF (HDR, WCG), 10000 nits max luminance
  - Rec.2100 HLG EOTF (HDR, WCG) 1000 nits max luminance

*/
namespace Earendil::Graphics
{
	/**
	 * @brief These are color model identifiers.
	 * New color model definitions won't be supported through plugins.
	 */
	enum class ColorModel
	{
		/**
		 * @brief RGB triplet.
		 */
		RGB,
		HSL,
		HSV,
		CMYK,
		CIE_XYZ,
		CIE_xy,
		CIE_LAB,
		YCBCR,
		YCOCG,
		YUV_420,
		YUV_422,
		YUV_444
	};

	// TODO : support other color spaces through plugins ?
	/**
	 * Known color spaces.
	 * 
	 * D3D : DXGI_COLOR_SPACE_TYPE, use DXGI_COLOR_SPACE_TYPEToColorSpace from DXGIUtils.h to convert
	 * Vulkan : VkColorSpaceKHR
	 */
	enum class ColorSpace
	{
		/**
		 * 8bits per channel [0 ; 255], sRGB color space, 2.2 gamma
		 * 
		 * Rec.709 primaries.
		 * 
		 * Color model : RGB
		 */
		SRGB,
		/**
		 * Wide color gamut (WCG), high dynamic range, floating point.
		 * 
		 * [-0.5 ; 7.5] per channel. Usually 16 bits linear (gamma 1.0) floating point.
		 * Same Rec.709 primaries as RGB.
		 * 
		 * Color model : RGB
		 */
		SCRGB,
		/**
		 * Rec.709 primaries, Rec.601 transfer matrix.
		 * [0 ; 255] per channel. Usually 8, 10 or 12 bits per channel.
		 * Gamma 2.2.
		 * Color model : Ycbcr 
		 * 
		 * This type of format can usually not be used to create a render target. But the underlying
		 * graphics API's swapchain may be able to automatically convert the RGB render target to Ycbcr when presenting.
		 */
		YCBCR,
		/**
		 * Wide color gamut (WCG), standard dynamic range.
		 * 
		 * [0 ; 255] per channel. 10 or 12 bits.
		 * Gamma 2.2.
		 * Rec.2020 primaries.
		 */
		SRGB_REC_2020,
		/**
		 * HDR10
		 * RGB Rec.2020 primaries.
		 * High dynamic range.
		 * 
		 * ST.2084 PQ + HLG.
		 */
		HDR10_REC_2020,
		/**
		 * @brief An RGB color space with wide gamut support. It covers 53.6% of the CIE 1931 chromaticity diagram.
		 * 
		 * The color primaries differ from sRGB/Rec.709, except for the blue one.
		 * Gamma : 2.6
		 * 
		 * Color model : RGB
		 */
		DCI_P3,
		NUM,
	};

	/**
	 * CIE xy chromaticity color point.
	 * Also called CIE Yxy or CIE xyY
	 * 
	 * CIE XYZ -> CIE xy :
	 * x = X / (X + Y + Z) if (X + Y + Z) > 0 or 0
	 * y = Y / (X + Y + Z) if (X + Y + Z) > 0 or 0
	 * 
	 * x + y + z = 1
	 * We can only store x and y and recompute z.
	 */
	struct CIExyPoint
	{
	public:
		float x;
		float y;

		[[nodiscard]] explicit CIExyPoint(float xy[2]) noexcept : x{ xy[0] }, y{ xy[1] }
		{
		}

		[[nodiscard]] explicit CIExyPoint(float x, float y) : x{ x }, y{ y }
		{
		}

		[[nodiscard]] CIExyPoint() noexcept = default;

		[[nodiscard]] constexpr float GetZ() const
		{
			const float z{ 1.0f - x - y };
			ASSERT(z >= 0.0f);
			ASSERT(z <= 1.0f);
			return z;
		}
	};

	/**
	 * A RGB color space gamut primaries, expressed in CIE xy coordinates model.
	 * 
	 * Defined by R, G and B primaries and the reference white point.
	 */
	struct ColorGamut
	{
	public:
		CIExyPoint RedPrimary;
		CIExyPoint GreenPrimary;
		CIExyPoint BluePrimary;
		/**
		 * Chromaticity of the reference white point. Usually D65 illuminant.
		 */
		CIExyPoint WhitePoint;
	};

	/**
	 * This identifies a color space and describes it :
	 * - The underlying mathematical color model
	 * - A color gamut
	 * - A human readable unique name
	 * The enum field UnderlyingColorModel also serves as a key in a registry to find that ColorSpaceProperties instance.
	 */
	struct ColorSpaceProperties
	{
	public:
		ColorModel UnderlyingColorModel;
		std::string_view Name;
		ColorGamut TheoreticalGamut;
		/**
		 * @brief A hint that indicates whether this color space is considered HDR.
		 * If no value, then this is unknown.
		 */
		std::optional<bool> IsHDR;
	};

	struct DisplayColorProperties
	{
	public:
		std::optional<ColorSpace> DisplayKnownColorSpace;
		std::optional<std::uint32_t> BitsPerChannel;

		/**
		 * Even though a ColorSpace enum was provided (DisplayKnownColorSpace), the actual gamut might slightly differ from
		 * the color space's theoretical one.
		 * 
		 * Might not be obtained from display, thus std::optional.
		 */
		std::optional<ColorGamut> Gamut;
		/**
		 * @brief Use HDRStandard::ANY_HDR to select the best available HDR signaling mode.
		 * Use HDRStandard::SDR to disable HDR signaling.
		 */
		std::optional<HDRStandard> HDRMode;
		/**
		 * @brief Black level luminance of the display or of the content (depending on if we are getting this value from a display or setting it).
		 */
		std::optional<float> MinLuminanceNits;
		std::optional<float> MaxLuminanceNits;
		std::optional<float> MaxCLLNits;
		std::optional<float> MaxFALLNits;
		// Usually 80 nits
		std::optional<float> WhiteLevelLuminanceNits;
		std::optional<DisplayTonemappingSide> TonemappingSide;
	};

	constexpr std::array<ColorSpaceProperties, static_cast<std::size_t>(ColorSpace::NUM)> KnownColorSpaceProperties
	{{
		// SRGB - SDR
		{.UnderlyingColorModel = ColorModel::RGB, .Name = "sRGB", .TheoreticalGamut = {}},
		// SCRGB - HDR
		{.UnderlyingColorModel = ColorModel::RGB, .Name = "scRGB", .TheoreticalGamut = {}, .IsHDR = true},
		// YCBCR
		{.UnderlyingColorModel = ColorModel::YCBCR, .Name = "YCbCr", .TheoreticalGamut = {}},
		// SRGB_REC_2020
		{.UnderlyingColorModel = ColorModel::RGB, .Name = "sRGB-Rec.2020", .TheoreticalGamut = {}},
		// HDR10_REC_2020
		{.UnderlyingColorModel = ColorModel::RGB, .Name = "HDR10-Rec.2020", .TheoreticalGamut = {}, .IsHDR = true},
		// DCI_P3
		{.UnderlyingColorModel = ColorModel::RGB, .Name = "DCI-P3", .TheoreticalGamut = {}},
	}};

	[[nodiscard]] constexpr std::size_t ColorSpaceToIndex(ColorSpace Space) noexcept
	{
		return static_cast<std::size_t>(Space);
	}

	[[nodiscard]] constexpr bool IsValidColorSpaceIndex(std::size_t ColorSpaceIndex) noexcept
	{
		return ColorSpaceIndex < KnownColorSpaceProperties.size();
	}

	[[nodiscard]] constexpr bool IsValidColorSpaceIndex(ColorSpace Space) noexcept
	{
		const std::size_t array_index{ ColorSpaceToIndex(Space) };
		return IsValidColorSpaceIndex(array_index);
	}

	[[nodiscard]] constexpr const ColorSpaceProperties& GetColorSpaceProperties(ColorSpace Space) noexcept
	{
		return KnownColorSpaceProperties[ColorSpaceToIndex(Space)];
	}
}

#endif // EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H


