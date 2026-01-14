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

