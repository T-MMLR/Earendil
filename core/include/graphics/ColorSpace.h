#pragma once

#ifndef EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H
#define EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/Asserts.h> // ASSERT

/*
  See : https://docs.blender.org/manual/en/latest/render/color_management/color_spaces.html
  https://en.wikipedia.org/wiki/List_of_color_spaces_and_their_uses
  https://photo.stackexchange.com/questions/75517/why-are-the-color-spaces-we-have-access-to-incomplete

  Blender considers that a color space is :
  - The color of the 3 primaries
  - The white point (reference value for pure white light when all 3 primaries are combined at the same intensity)
    This is the chromaticity of a white object under an illuminant.
  - A transfer function/response curve

*/
namespace Earendil::Graphics
{
	enum class ColorModel
	{
		RGB,
		HSL,
		HSV,
		CMYK,
		CIE_XYZ,
		CIE_xy,
		CIE_LAB,
		YCBCR,
	};

	/**
	 * D3D : DXGI_COLOR_SPACE_TYPE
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
		 * Rec.2020 primaries.
		 * High dynamic range.
		 * 
		 * ST.2084 PQ + HLG.
		 */
		HDR10_REC_2020,
		/**
		 * @brief An RGB color space with wide gamut support. It covers 53.6% of the CIE 1931 chromaticity diagram.
		 * 
		 * The color primaries differ from sRGB/Rec.709, except for the blue one.
		 * 
		 * Color model : RGB
		 */
		DCI_P3,
	};	

	struct ColorSpaceProperties
	{
	public:
		std::string_view Name;
		ColorModel UnderlyingColorModel;
		float RedPrimary[2];
		float GreenPrimary[2];
		float BluePrimary[2];
		/**
		 * Chromaticity of the white point. Usually D65 illuminant.
		 */
		float WhitePoint[2];
	};
}

#endif // EARENDIL_CORE_GRAPHICS_COLOR_SPACE_H


