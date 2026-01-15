# Color

The notion of _color_ is very much perceptual and cultural. The name we give to specific colors completely depends on the language and culture.

At what point do two tints become sufficiently different to be given specific names ?

In this article, we'll try and explain the notion of color through physical quantities.

## Light

The color we perceive come from light reflecting off the world and hitting photoreceptor cells in our retina.

## Color models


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
