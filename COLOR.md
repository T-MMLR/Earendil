Rec.601 (SDTV) vs Rec.709 (HDTV)

# Color

The notion of _color_ is very much perceptual and cultural. The name we give to specific colors completely depends on the language and culture.

At what point do two tints become sufficiently different to be given specific names ?

In this article, we'll try and explain the notion of color through physical quantities.

## Light

The color we perceive come from light reflecting off the world and hitting photoreceptor cells in our retina.

## Color models


CIE XYZ uses three imaginary primaries : X, Y and Z, forming a basis in a linear space.

## Code color representations

[https://github.com/dmilos/color](https://github.com/dmilos/color) :
```c++
// Initialize with constant.
color::bgr<std::uint8_t>  b( ::color::constant::aqua_t{} );

//!< Use x11 green.
color::yiq<std::uint8_t>  y( ::color::constant::x11::green_t{} );

// Use intuitive/natural values for initialization.
// hue goes from 0 to 360, saturation and value from 0 to 100.
color::hsv<double>        h( { 120.0, 50.0, 60.0 } );

// Lightens will goes from 0 to 100. a and b from -127 to 127.
color::lab<float>         l( { 50.0, -10, 90 } );

// Well known rgb. Values are between 0 and 1.
color::rgb<float>         r( { 0.5, 0, 0.9 } );
```

PROS :
- Explicit about color model (strongly typed)
- Specify underlying type (std::uint8_t, float)

CONS :
- Mix of int/float types : sometimes the range is [0 ; 255], sometimes [0 ; 1]
- IEEE754 half precision floating point support ?

[https://github.com/opencv/opencv](https://github.com/opencv/opencv)

```c++
cv::Mat rgb, yuv, lab, xyz;

// RGB → YUV
cv::cvtColor(rgb, yuv, cv::COLOR_RGB2YUV);

// RGB → Lab
cv::cvtColor(rgb, lab, cv::COLOR_RGB2Lab);

// RGB → XYZ
cv::cvtColor(rgb, xyz, cv::COLOR_RGB2XYZ);
```

CONS :
- Not strongly typed, a single type (cv::Mat) for all color models

## Color management in other engines

### Unreal Engine

The editor only works in sRGB/Rec.709 :
- No HDR colors
- No wide color gamut
- The color can be entered in RGB/HSV and RGB hexadecimal
- sRGB preview can be turned on and off

When creating a color property, the `sRGB` meta tag can be used to force the color picker window to have a sRGB preview or not :
- Works on `FColor` and `FLinearColor`
- `meta=( sRGB="true" )`
- This is handled in *ColorStructCustomization.cpp*. The meta tag is queries to initialize a `TOptional<bool> sRGBOverride` to true. The widget _has this value set to true by default, everything is expected to be in sRGB_.

Some emissive properties support HDR color pickers :
- Use the exposure adjustment buttons or enter RGB values above 1.0
- Doesn't support wide color gamut

Three types are used to represent colors, in the RGB color space only.

`FLinearColor` represents a 32 bits per channel IEEE754 floating point RGBA linear color with Rec.709 primaries. Since values can go above [0 ; 1], it supports HDR but not a wide color gamut, such as Rec.2020.
`FFloat16Color` represents a 16 bits per channel IEEE754 floating point RGBA linear color with Rec.709 primaries. Since values can go above [0 ; 1], it supports HDR but not a wide color gamut, such as Rec.2020.
`FColor` represents an 8 bits per channel RGBA sRGB color with Rec.709 primaries in the range [0 ; 255]. On little endian plaforms, the components are stored as B, G, R, A. On big endian platforms, as A, R, G, B. Doesn't support HDR nor WCG.

`FColor` <-> `FLinearColor` conversion is done using a static lookup table (LUT) of 256 values. The alpha is conevrted between [0 ; 255] and [0 ; 1] but doesn't need to be gamma-transformed.
`FColor::ReinterpretAsLinear` directly converts the `FColor` [0 ; 255] to `FLinearColor` [0 ; 1] without performing gamma conversion.

See [ColorPicker docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/color-picker-in-unreal-engine).

### Unity

The `[ColorUsageAttribute(true,true)]` attribute can be added to a `UnityEngine.Color` field. The first parameter enables HDR color picker, the second one enables alpha in the color picker.

See [HDR color picker docs](https://docs.unity3d.com/6000.3/Documentation/Manual/hdr-color-picker-reference.html).

# Blackbody temperature

This is what Unreal Engine's *Blackbody* material node does :

```hlsl
// TODO convert to LUT
float3 MaterialExpressionBlackBody( float Temp )
{
	// Technically this approximation to the Planckian locus is only valid within the 1000-15000 temperature range, 
	// but we need to support temperatures outside this range too; especially the range between 0 and 1000.

	float u = ( 0.860117757f + 1.54118254e-4f * Temp + 1.28641212e-7f * Temp*Temp ) / ( 1.0f + 8.42420235e-4f * Temp + 7.08145163e-7f * Temp*Temp );
	float v = ( 0.317398726f + 4.22806245e-5f * Temp + 4.20481691e-8f * Temp*Temp ) / ( 1.0f - 2.89741816e-5f * Temp + 1.61456053e-7f * Temp*Temp );

	float x = 3*u / ( 2*u - 8*v + 4 );
	float y = 2*v / ( 2*u - 8*v + 4 );
	float z = 1 - x - y;

	float Y = 1;
	float X = Y/y * x;
	float Z = Y/y * z;

	// The XYZtoRGB transform can result in negative values, so we need to clamp here.
	return max( 0.0f, XYZ_2_LinearRGB( float3( X, Y, Z ) ) ) * pow( 0.0004 * Temp, 4 );
}
```

It taks a temperature [0 ; 15000] in Kelvin. It uses a polynomial approximation (terms u and v) that fit temperature to (u, v) coordinates of the CIE 1960 UCS space of the Planckian locus.

Then it converts values to CIExy, to CIE XYZ and finally to linear RGB.

The final scaling term `pow(0.0004 * Temp, 4);` corresponds to the Stefan-Boltzmann law which relates radiation itensity to thermal temperature.

This is an attempt to create a believable brightness intensity. The `0.0004` constant is arbitrary.
