# High Dynamic Range

## What is the dynamic range of a signal ?

In signal processing, the _dynamic range_ (*DR*) of a signal is the ratio (division) between the largest and the smallest measurable intensity values processed by the system.

- Dynamic range measures how effectively the system can handle the full span from very weak to very intense values.
- Above the maximum level of intensity, values are usually clipped/clamped, ignoring/flattening any peak outside this range.
- Below the minimum threshold, values are meaningless and indistinguishable from random noise (such as static electricity or background noise).
- This defines the **operating window** of the system.
- It is a constant, a property of a given system configuration.

$$ DR = \frac{A_{max}}{A_{min}} $$

*"A" being the signal intensity values.*

Although easy to understand, this definition expressed as a bare ratio only works for linear quantities and doesn't hold well for _power quantities_.
These ratios can also get pretty extreme in values, making them hard to grasp and to compare for humans.

### Types of quantities

**Power (and root-power) quantities** are physical signal values that are proportional to physical power (= amount of energy per unit of time, units Watts in SI).
Root-power quantities are physical signal values whose square are proportional to physical power (thus the name root power as their values need to be squared to behave like power quantities).

When dealing with power (or root-power) quantities or when the Dynamic Range gets very large, logarithmic formulations of the Dynamic Range are much more manageable.

Many aspects of human perception respond logarithmically, therefore these scales make more **perceptive** sense.

Power quantities :
- Electrical Power (SI : Watt)
- Soud/Acoustic Power (SI : Watt)
- Radiometric Radiant Flux (SI : Watt)
- Photometric (human perceived) Luminous Flux (SI : cd.sr) (related to Radiant Flux)

$$ DR =  10 \log_{10} \left(\frac{A_{max}}{A_{min}}\right) $$

Where $` A `$ is a signal that measures a power quantity.
Dynamic Range is now expressed in bel *B* or decibel *dB* (a tenth of a bel), which is a unitless, *base 10* relative power measurement in logarithmic scale. Bel and decibel are not part of the SI, it could work with any power or root-power quantity unit to indicate a relative change on a logarithmic scale.
A change of 1 bel (10 decibels) value corresponds to a factor of 10 in power, logarithmic scales transforms additions into multiplications and powers into multiplications. We often use decibel dB, one tenth of bel, *thus the 10 factor in the formula, otherwise the output would be in bel*.

__Ex__ :
- Gain of 10 : add 10 dB which corresponds to a multiplication by 10 of power


Root-power quantities :
- Voltage
- Current (from the electrical power formula, we can easily see how these two relate to power)
- Pixel intensity values of a screen

In that case, the factor becomes 20, and the unit is still dB :

$$ DR =  20 \log_{10} \left(\frac{A_{max}}{A_{min}}\right) $$

Here, the factor is 20 instead of 10. If we reuse the formula for the Dynamic Range of a power quantity :

$$ DR =  10 \log_{10} \left(\frac{P_{max}}{P_{min}}\right) $$

If our signal $` A `$ follows a root-power proportionality, we know that $` A^{2} \propto P `$

$$ DR =  10 \log_{10} \left(\frac{A_{max}^{2}}{A_{min}^{2}}\right) $$

$$ DR =  10 \log_{10} \left(\left(\frac{A_{max}}{A_{min}}\right)^{2}\right) $$

$$ DR =  10 \times 2 \log_{10} \left(\frac{A_{max}}{A_{min}}\right) $$

In photography, *stops* is another non-standard unit (not recognized by SI), which is a *base 2* equivalent of bel for a power quantity. 1 stop corresponds to a factor 2 change of power.

$$ DR = \log_{2} \left(\frac{A_{max}}{A_{min}}\right) $$

When the signal values correspond to amplitudes, use the root-power formula with the 20 factor. When measuring power quantities directly (like a power spectral density/PSD from a Fourier Transform, noise power or optical power), use the power equivalent, with the 10 factor.

### Stops VS EV in photography

In photography, the *E*xposure *V*alue (EV) is a made-up unit (not recognized by SI) that combines shutter speed and f-number.
This way, all the possible combinations that produces the same exposure have the same EV in the same scene.

$$ EV = \log_{2} \left(\frac{N^{2}}{t}\right) = 2 \times \log_{2}(N) - \log_{2}(t) $$

With $` N `$ the f-number and $` t `$ the shutter speed in seconds.

EV and stops are the same unit, but they are used in different context.

A change of 1 EV is a change of 1 stop, effectively doubling or halving the exposure of the camera (either by affecting exposure time through shutter speed or exposure area through f-number).

**EV is absolute level, whereas stops are relative to the current settings, making EV suitable for describing the absolute, contextless brightness of a scene or a color.**

## What about SNR ?

SNR stands for *S*ignal to *N*oise *R*atio. It is the ratio between a single measured value of a signal and its noise floor (constant, the threshold below which thé signal gets undistinguishable from noise).
The formula (and its power variants) is the same as the Dynamic Range : just replace $` A_{max} `$ with a measure of signal $` A(t) `$, and $` A_{min} `$ with $` A_{noise} `$.

From this definition, we can see that SNR is not a constant (as it varies based on the real measured signal) as opposed to Dynamic Range.
Dynamic Range uses extrema values, whereas SNR uses the actual given actual signal energy measurement at any point in time.
Higher SNR means cleaner signal (the noise denominator becomes less significant).

We can infer that :
$$ SNR(A(t)) \le DR(A) \forall t \forall A $$

PSNR (Peak SNR) is used to measure compression and reconstruction quality of a digital content (sound, image, video), using normalization by the highest pixel value, allowing to compare different reconstructions of different images using a common comparable value range.

## Optical transfer functions

In order to process an image or a video (such as recording with a camera or displaying), several signals come into play :
- The real scene's light intensity (luminance)
- An electrical signal within the camera's sensor and recording system
- An electrical signal within the viewer's computer
- Emitted light for display

A transfer function gives the response (output) for each possible input, when converting from one signal to another, because the transfer might not always be modeled as exactly linear/proportional.
-> Every time in our system an energy is converted into another one, a transfer function models the relationship in intensities between the two

For the human vision system (our eyes), these transfer functions are particularly useful to define how we perceive light stimuli. Photometry is the branch of physics that studies light phenomenon with respect to the perceived brightness for the average human eye.

We can identify 3 common cases :
- When recording (scene light luminance -> electrical signal) : *O*pto-*E*lectronic *T*ransfer *F*unction (OETF)
  Scene light is converted to a voltage level through a sensor (camera photodetector sensors, or the human eye's photoreceptor cells)
- When displaying (electrical signal -> emitted light linear signal) : *E*lectro-*O*ptical *T*ransfer *F*unction (EOTF)
- Combining both into a single system (scene light luminance -> electrical signal -> emitted light linear signal) : *O*pto-*O*ptical *T*ransfer *F*unction
  This gives the full picture (pun intended) of the whole pipeline

Common transfer function curves :
- Linear (proportional), used by _raw_ formats when recording
- Gamma
- Logarithmic, used by _log_ formats on digital camera to help represent more of the dynamic range. Sony S-Log helps preserve both shadows and bright highlights without increasing format bit count.
- Perceptual Quantizer (PQ), for HDR content (as part of standard Rec.2100)
- Hybrid Log Gamma (HLG), for HDR TV broadcast content (as part of standard Rec.2100)

Rec.709 and sRGB are a mix of a small linear part, followed by a gamma curve (2.4 gamma for Rec.709 and 2.2 gamma for sRGB). Actually the Rec.709 standard uses a curve that is defined in Rec.1886.

## Gamma transfer functions and gamma correction

_Note : these functions use the term "gamma" as the name of the exponent parameter, but this has no relationship to the $` \Gamma `$ function in mathematics (the more général case of the factorial function, applied to complex numbers)._

Gamma correction was initially created to compensate CRT display brightness response, although it now serves another visual purpose nowadays. The emitted light intensity wasn't proportional to the input signal voltage : it followed a power law. Pre-transforming this electrical data by a correction function, such as the aforementionned inverse power function that we now call gamma, provided a more natural response and avoided crushing colors.

The way humans perceive color and brightness is non-linear. The human vision system responds non-linearly to scene light stimuli, approximated by a power law function (https://en.wikipedia.org/wiki/Weber%E2%80%93Fechner_law).
Notably, we are more sensitive to changes in darker tones than brighter highlights. That's why, a "middle grey" color is actually generally 18% reflective (and not 50% due to our human vision system's non linearity property). This "middle/18% grey" value may appear in color calibration software.

The idea would be to transform our signal from a physically linear quantity to a perceptually linear representation that better fits our vision system while not increasing the number of bits.

Gamma correction is a non-linear transformation applied to an image signal, in order to adjust and redistribute brightness values before encoding (for storage) or displaying.

In digital systems, where the color and brightness information is quantized, this helps maximize brightness distribution within a fixed number of bits for better perceived brightness and contrast.
If the signal was stored as linear, the bits that represent bright values would be wasted, and dark areas would exhibit banding.
-> This helps improve perceived contrast and image quality efficiently without requiring more data storage size or bandwidth when transmitting images.

Gamma encoding (compression) happens in cameras when recording (CMOS) and saving discrete quantized image data to the storage. Most image formats (JPEG, PNG) store gamma-encoded values, optionally with the gamma value stored in the file format's metadata.

$$ A_{out} = c \times A_{in}^{\gamma} $$

Here $` c `$ is just a scaling constant for controlling the amplitude, usually $` c = 1 `$ in normalized systems.
- If $` \gamma \lt 1 `$, this is an encoding operation (gamma compression). Brightens shadows.
- If $` \gamma \ge 1 `$, this is a decoding operation (gamma expansion). Darkens shadows. *This is applied automatically by the display hardware (monitor)*
- As we saw earlier, a common value for encoding gamma is 2.2, matching the human eye's sensitivity function power law
- All signal values should be between 0 and 1. You can map them to [0 ; 255] later for binary storage

In details, we could also write it out :

$$ A_{encoded} = A_{linear}^{\frac{1}{\gamma}} $$

$$ A_{linear} = A_{encoded}^{\gamma} $$

These formulas are just expansion of the same first formula, but with the emphasis put on encoding and decoding with the same gamma value.

## 24 bits (Truecolor)

The common storage format 24-bits RGB (8 bits per channel) is gamma encoded (with a 2.2 gamma) :
- RGB(128, 128, 128) is not midlle emitted brightness (50%), but only 22%. But to our eyes, it appears as the mid level grey.
- This is called Truecolor in marketing terms and is advertised of being able to reproduce 16 777 216 unique colors ($` 256^3 `$)

sRGB is a specification with defines a color gamut along with a transfer function for encoding, which resembles a 2.2 gamma, with a linear heads.


Any gamma-encoded image that is meant to be displayed as-is can be sent to the monitor.
Any image operation that assumes linear properties of the pixel values must first be gamma decoded, to get values in linear space :
- Blurring
- Bi/tri-linear sampling
- Blending
- Resizing

The operation rely on the linearity of values. The same happens when rendering a photorealistic image : all physical computations are done in linear space.

Afterwards, the result can be encoded back using gamma.

When building a 3D renderer, many texture maps support setting a sRGB flag :
- Most color maps should have this on, ideally the underlying graphics API can automatically apply gamma decoding when sampling
- Any kind of non color data (such as rougness/metalness for PBR BSDF, normal maps, opacity maps) shouldn't be gamma corrected, don't use sRGB !
- If the displayed render target has the sRGB flag, any value written to it is expected to be linear and will be gamma-encoded automatically during the write

CRT displays don't perform any kind of processing.

Modern LCD/OLED displays expect gamma-encoded signal, to which they apply their own EOTF :
- SDR : gamma 2.0 (Rec.709), gamma 2.4 (BT.1886) or sRGB (which is slightly more complex that basic gamma)
- HDR : PQ or HLG
- Modern displays have a small image processor which can apply filters and correction to the image (you can see this in the On Screen Display menu, which generally exposes settings for sharpness and color/brightness ajustements)

## What does HDR stands for ?

HDR stands for *H*igh *D*ynamic *R*ange. This term, in the context of digital images, refers to a higher than usual
dynamic range support in image color values authoring, storage or display.

## What is SDR and how is it different from HDR ?

HDR was coined in opposition to SDR (*S*tandard *D*ynamic *R*ange), which was retroactively named to describe color and brightness management of most video content authored, stored and displayed for decades.
SDR is sometimes also called LDR (*L*ow *D*ynamic *R*ange).


SDR corresponds to the characteristic of a cathode ray tube (CRT) display :
- SDR relies on the classic gamma curve for its electro-optical transfer function (EOTF)
- The maximum luminance is 100 cd/m² = 100 nits for a single pixel/point of the mosaic
- The minimum luminance (black level) is 0.1 cd/m² = 0.1 nits
- The color gamut used is Rec.709/sRGB
- In the digital world, we use 8 bits per channel, adding up to 24 bits per pixel (24 bits Truecolor)

*Luminance* is expressed in candelas per square meter (cd/m²) in the SI. It is a photometric (relative to the perceived brightness of the human eye) unit of the luminous intensity	per unit area in a solid angle. The corresponding radiometric (physically objective and independent of the human perception) is radiance (unit Watts per steradian per square meter).
The *nit* is more commonly used when dealing with display maximum/peak brightness but is not part of the SI. 1 nit = 1 cd/m².

## SDR comes from CRT displays

A CRT display use an electron gun to emit a collimated (made of parallel rays) beam of electrons to hit a narrow spot on the phosphorescent screen.
Electrons hitting the screen generate light thanks to the phosphor coating of the glass screen.
TODO : make a section about display technologies, backlight and dimming, explain the FALL and 10% luminance

There is a non linear relationship between the applied voltage as input of the electron gun and the beam's intensity. This is modeled with a gamma transfer function.
ITU-R Recommendation BT.1886 describes the EOTF of SDR : a gamma 2.4 transfer function.
A 2.2 gamma transfer function is sometimes also used.

## What does HDR provide ?

SDR provides 6 stops of Dynamic Range, whereas the human vision system can perceive around 14 stops.

High dynamic range doesn't only allow for higher brightness on the highlights but also enables darker shadows and smoother in-between gradients values.
HDR avoids blown out highlights (saturated intense colors) and crushed shadows. To support brighter display peak luminance (from ~300 nits at most for a LCD display to more than 1000 nits for a HDR display), we also need higher bit depth. 8 bits with sRGB encoding might be enough to hide the quantization errors, but when mapping to a larger color gamut and luminance range (ex : [0 ; 1000]), banding becomes noticeable. Most HDR technologies require at least 10 bits per channel, and up to 16 bits per channel.
This allows for larger peak brightness while providing more detail at any level in that larger dynamic range.

HDR generally provides larger gamut than sRGB (Rec.709 primaries). This is know as WCG (*W*ide *C*olor *G*amut).

A common reference gamut of object surface colors is called Pointer's gamut (named after scientist Michael R. Pointer).
It was constructed as a theoretical limit of diffuse surface colors, from 4089 samples.
It serves as an approximation and a reference for commonly seen colors.

Any other color space is generally compared to Pointer's using a coverage percentage. We aim at displaying, ideally, at least 100% of Pointer's Gamut.

On a chromaticity CIE xyY diagram, the boundary shape (horseshoe) is the visual locus : the whole set of human perceivable colors.

## Rendering in HDR, a misconception

Over the years, many game engines and realtime 3D applications have marketed that they do their rendering in "HDR". By that they usually just mean that all lighting computations and intermediate rendre targets use floating point linea numbers (at least 16 bits). It allows for greater précision and limits errors when accumulating light instead of the usually RGB 24bits (8 bits per channel).

However, many of those programs either clip luminance values over 1.0 (or 255 integer), or just apply a tonemapping operator to always remap and quantize back to [0 ; 255] for display.

We can't call this type of rendering pipeline HDR : all steps must keep maximum precision, allows values above 1.0 and correctly tonemap to the display's actual capabilities.

# Do these terms correspond to actual technologies or are they broad terms ?

## HDR10 vs HDR10+ vs DolbyVision vs FreesyncHDR vs RTX HDR

These names may be confusing : they refer to signaling technologies, certifications and vendor-specific implementations of HDR.

### HDR10 and HDR10+


HDR10 and HDR10+ are open HDR consumer content standards (created by Samsung, 20th Century Fox and Panasonic, no licensing, no patent) that implement Rec.2100 with added static metadata.
It needs to be supported by the display hardware and GPU manufacturer. This ecosystem is intended for both content creator and hardware vendors.
They define that data can be represented, delivered and transmitted using 10 bits per channel (even up to 16 bits for HDR10+). This is used for the whole pipeline : content mastering, content file encoding, display, wire signaling !

Regular LCD monitors usually only support luminance up to 300 nits.
HDR10 usually has a peak brightness of 1000 nits (the maximum theoretical limit is 10000 nits) whereas HDR10+ typically supports a peak luminance of 4000 nits.
HDR10 is not backwards compatible with SDR signal, the encoding transmitted from the GPU to the monitor (through HDMI2.0 or newer, DisplayPort 1.4 or newer, USB-C with DisplayPort mode) differs.

HDR10 and HDR10+ therefore rely on two standards : BT.2020 and BT.2100.

Rec.2100 is an international HDR television standard created in 2016 :
- It uses a wide color gamut color space, *the same primaries as Rec.2020*
- D65 white point
- It defines two HDR two transfer functions : PQ (*P*erceptual *Q*uantizer, **also called ST.2084**) and HLG (*H*ybrid *L*og *G*amma). They are described by their OETF, OOTF and EOTF.
- HLG is backwards compatible (matches) with the traditional SDR gamma function within the [0 ; 1] range, but avoids clipping for higher intensity values.
- PQ is not backwards compatible with SDR.
- It defines a set of supported 16:9 resolutions, up to 8K UHD (7680x4320).
- It defines a set of supported frame rates.
- 10 (mandatory) or 12 (optional) bits per channel.
- Wire signals in RGB, Ycbcr and Ictcp.
- **It is a standard that actual formats and protocols (implementations) adhere to**

While Rec.2100 is a recent, theoretical standard, several practical implementation exist : HDR10, HDR10+, DolbyVision, FreeSync HDR and G-Sync HDR.
They can implement a subset of the Rec.2100 norm.


| HDMI Version           | HDR10 Support | Max Bandwidth | Typical Use                                                                  |
|------------------------|----------|---------------|------------------------------------------------------------------------------|
| HDMI 1.4               | ❌ No    | 10.2 Gbps     | 1080p, early 4K (no HDR)                                                     |
| HDMI 2.0               | ❌ No        | 18 Gbps       | 4K HDR10 at 60Hz (no HDR)                                                    |
| HDMI 2.0a              | ✔ Yes   | 18 Gbps       | 4K HDR10 at 60Hz (HDR10 static metadata)                                     |
| HDMI 2.0b              | ✔ Yes   | 18 Gbps       | 4K HDR10 at 60Hz (added metadata support for HLG signaling)                  |
| HDMI 2.1               | ✔ Yes   | 48 Gbps       | 4K at 120Hz, 8K, VRR, HDR10+, HDR dynamic metadata, HDR HLG, HDR DolbyVision |



HDR10 is the basic HDR format for UHD HDR content. It uses *static* metadata, based on the SMPTE ST.2086 norm, meaning the same tonemapping transfer functions will be used for the entire runtime of your content :
- [DISPLAY] Display min/max luminance (often called mastering luminance) for the screen capabilities (in nits).
  - The max luminance is the "peak" for a single pixel/dimming zone. The display will usually not handle this value applied to the whole screen.
  - 16 bits unsigned integer [1 ; 65535] nits (no mapping needed) for maximum luminance
  - 16 bits unsigned integer mapped to [0.0001 ; 6.5535] nits for minimum luminance
  - Often called `max_display_mastering_luminance`, `min_display_mastering_luminance` respectively in the standard
- [CONTENT] MaxFALL (*M*aximum *F*rame *A*verage *L*ight *L*evel), the maximum of the average luminances of each frame of content (in nits)
  - Also called `max_picture_average_light_level` in the standard
  - 16 bits unsigned integer
  - Highest of the average luminance of all frames
- [CONTENT] MaxCLL (*M*aximum *C*ontent *L*ight *L*evel) is the all time maximum light level of any pixel of the content images (in nits)
  - `max_content_light_level` in the standard
  - 16 bits unsigned integer [1 ; 65535] nits (no mapping needed)
- We need those because not all displays actually support the theoretical 10000 nits range
- These are easy to compute for video/TV as the content is known in advance
- See [this](https://uhd-world-association.com/wp-content/uploads/2024/08/HDR-Video-Technology-Part1-MetadatandToneMapping.pdf) document, page 18

See this documentation on HDR10 metadata HDR10 : [https://professionalsupport.dolby.com/s/article/Calculation-of-MaxFALL-and-MaxCLL-metadata?language=en_US](https://professionalsupport.dolby.com/s/article/Calculation-of-MaxFALL-and-MaxCLL-metadata?language=en_US)
See this documentation on HD10 ecosystem [https://hdr10plus.org/html/HDR10+_Ecosystem_updated_Dec2025.html](https://hdr10plus.org/html/HDR10+_Ecosystem_updated_Dec2025.html).

HDR10's EOTF is ST.2084/PQ (*P*erceptual *Q*uantizer). As said before, the signal is not backwards compatible with SDR signals, as opposed to HLG. The color primaries are Rec.2020.

*Note : the standard Rec.2020 and Rec.2100 share the same color primaries, but different luminance ranges. You can also find the names BT2020 and BT2100.*

HDR10+ relies on *dynamic* metadata, allowing the tonemapping settings to change per frame or per scene, and was formalized as standard ST 2094-40.
HDR10+ is an whole video playback ecosystem.
HDR10+ supports bit depth of 10 bits per channel or more (up to 16 bits).
HDR10+ is managed by a 2018 created company : HDR10+ Technologies LLC.

**Windows supports HDR as its main HDR format since Windows 10 version 1703, but only HDR10 or HDR10+ Gaming (see below), HDR10+ is not supported on Windows.**

### HDR10+ Gaming

HDR10+ Gaming is an cousin of the HDR10+ standard, created by Samsung, announced in 2022.
It provides a certification for HDR10+ compatible gaming displays and a new signaling mode.

It standardizes :
- Source (game program) tone mapping to display color space
- Automated HDR calibration, ensuring minimal effort to calibrate colors
- Low latency HDR mode
- Support for Variable Refresh Rate
- Dynamic metadata, generated in realtime by the application

HDR10+, on the other hand, also supports dynamic metadata, read from video files, which require a specific playback format.

**HDR10+ Gaming is supported on Windows, whereas HDR10+ isn't.**

A developer documentation is available here : [https://hdr10plus.org/developer-documentation/?](https://hdr10plus.org/developer-documentation/?).
- You need to register with your identity, email address and phone number

A compatible GPU can send a HDR10+ gaming signal, which will be detected by an HDR10+ Gaming compatible display to switch to "HDR10+ Game mode".

HDR10+ Gaming API is not available per-se :
- NVidia : use NVAPI (starting R525 which is compatible with HDR10+ Gaming), with HDMI only. NV_DISPLAY_OUTPUT_MODE::NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING which was added in that release.
- Intel : use Intel GPU Control Library (IGCL), supported for ARC dedicated GPUs and Meteor Lake CPUs with iGPUs, with HDMI only
- Unreal Engine plugin, available on fab ([https://www.fab.com/listings/82da4a90-e93b-47a8-b001-28c763265b80](https://www.fab.com/listings/82da4a90-e93b-47a8-b001-28c763265b80)), wrapper over NVapi and IGCL. Demo project can be downloaded and source code of the plugin can be browsed.

Recommendations :
- Use HDR10+ Gaming if available, enable HDR10+ Gaming signal on the display
- Enable game mode on the display (using OSD) in order for HDR10+ Gaming to be available
- For verification and compliance inquiries, contact info[at]hdr10plus[dot]org. If HDR10+ correctly adopted, usage of the HDR10+ logo is granted.

### DolbyVision - proprietary

DolbyVision is a proprietary HDR format and standard, widely adopted. It supports up to 12 bits per channel 8K and 10000 nits max brightness with dynamic metadata. The encoding differs from HDR10, but it also uses the ST.2084/PQ EOTF with the Rec.2020 color space.
Everything is proprietary, you need a licence to build an app that supports DolbyVision. Most streaming services' apps support DolbyVision.
It must be supported by the container file format and the monitor hardware (certified by Dolby). When available, Windows uses DolbyVision as its preferred HDR mode. It is the premium option.
- Windows 10 version 1803 added the components to make DolbyVision work, but it isn't supported by D3D
- This is meant as a video playback format

### HLG - broadcasting/TV

HLG stands for *H*ybrid *L*og *G*amma. It both refers to a transfer function and to a HDR signaling and broadcasting system.

HLG is an HDR format, generally used for TV and broadcast, developed by the BBC and NHK.

HLG uses :
- HLG EOTF
- 10 bits per channel
- Rec.2020 color primaries
- No metadata

HLG transfer functions are also integrated in the broader Rec.2100 standard (with a 1000 nits peak luminance, and adjustable gamma value for the [0 ; 1] domain), making them usable for other HDR technologies.

The HLG EOTF, on the [0 ; 1] domain is exactly the same as SDR gamma, making it somewhat backwards compatible with SDR hardware. The lower part of the curve is a gamma function, whereas above 1.0, it becomes a logarithmic curve. A HLG signal can be displayed on a SDR TV, as long as it supports Rec.2020 primaries, but it won't be HDR obviously. If the display device doesn't support Rec.2020 primaries but only Rec.709, for instance, colors will be visibly distorted. HLG is very popular for broadcasting, as its backwards compatibility property and absence of metadata embedded in the signal makes it suitable to use with existing transmission technology, reducing manufacturing cost.

It is supported on YouTube.

It is supported by H.265, H.264 and VP9 video coding formats.

It requires at least HDMI2.0b.

#### Note : HLG OETF

You can find two common definitions of the HLG OETF, depending on which standard you consider.

**ARIB STD-B67 standard**

$$ E' =
\begin{cases}
\hfill r\sqrt{E}   \hfill & 0 \le E \lt 1 & \hfill \text{(gamma part/SDR)} \\
\hfill a\ln(E-b) + c \hfill & E \ge 1 & \hfill \text{(logarithmic part above 1)} \\
\end{cases}
$$

**Rec.2100 standard**

$$ E' =
\begin{cases}
\hfill 3\sqrt{E}   \hfill & 0 \le E \lt \frac{1}{12} & \hfill \text{(gamma part/SDR)} \\
\hfill a\ln(12E-b) + c \hfill & \frac{1}{12} \le E \lt 1 & \hfill \text{(logarithmic part above 1/12)} \\
\end{cases}
$$

Where :
- $ E $ is the luminance (linear light) in the range [0 ; 12] for ARIB STD-B67 standard and normalized [0 ; 1] for Rec.100
- $ E' $ is the transformed signal
- $ r $ is the reference white level, which has a signal value of 0.5
- $ a $, $ b $ and $ c $ are constants. $ a = 0.17883277 $, $ b = 1 - 4a = 0.28466892 $ and $ c = 0.5 - a \ln{4a} = 0.55991073 $

They correspond to the same function, but Rec.2100 applies a normalization by 12 to work with luminance input signals in [0 ; 1].

Source : [https://en.wikipedia.org/wiki/Hybrid_log%E2%80%93gamma#Technical_details](https://en.wikipedia.org/wiki/Hybrid_log%E2%80%93gamma#Technical_details)

The OOTF and EOTF are also defined here.

### AMD FreenSync HDR - certification

FreeSync HDR is just an AMD certification for monitors it ensures that the display hardware supports :
- Low latency in HDR-enabled mode
- At least some minimal HDR support
- Proper tonemapping pipeline
- Variable Refresh Rate support (HDMI2.1, DisplayPort) : VESA Adaptive Sync open standard (AMD FreeSync is the implementation of VESA Adaptive Sync on their GPUs, NVidia GSync requires an extra chip on the monitor)

AMD states that HDR color gamut, luminance accuracy and latency (HDR and SDR) is tested during the certification process.

FreeSync HDR is not a hardware technology nor a signaling protocol : **it still relies on HDR10 and its static metadata, HDMI or DisplayPort for signal carrying and PQ EOTF.**

It is part of the FreeSync Premium Pro certification.

The "FreeSync" and "FreeSync Premium" don't imply FreeSync HDR, only the FreeSync Premium Pro tier.

NVidia 1000 series (Pascal) and newer, with driver version 417.71+ support FreeSync.

`
The implementation of HDR in FreeSync Premium Pro differs from a conventional HDR pipeline. In the case of FreeSync Premium Pro, the display passes specifications and data straight to the PC. This allows games to directly tone map to the display, skipping bulky intermediate steps and reducing input latency. Furthermore, the baseline HDR requirements in FreeSync Premium Pro are greater than HDR 400 to provide at least twice the perceived color volume as SDR (sRGB).
`

Takeway : in an inefficient rendering system, you tonemap your content to a given HDR color space, send it to the display, and then the monitor has to tonemap it using its own hardware, to its native color space. This will introduce latency. Ideally, you would tonemap your content to match your display's native color space. **This matches HGIG's recommandations.**

`FreeSync HDR reduces display latency by disabling the monitor’s gamut mapper, reducing processing time on the display side`

Source : [https://www.amd.com/en/products/graphics/technologies/freesync.html#faq](https://www.amd.com/en/products/graphics/technologies/freesync.html#faq)

Tonemapping your content can be done with a LUT texture, which can be combined with a color grading/adjustment LUT, allowing for very fast tonemapping implementation that further reduces latency.

Source (AMD FreeSync Premium Pro demo) : [https://github.com/GPUOpen-LibrariesAndSDKs/FreesyncPremiumProSample/blob/master/readme.md](https://github.com/GPUOpen-LibrariesAndSDKs/FreesyncPremiumProSample/blob/master/readme.md)
- Uses cauldron (see FreeSync HDR wrapper [https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron/blob/b92d559bd083f44df9f8f42a6ad149c1584ae94c/src/VK/base/FreeSyncHDR.h#L32](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron/blob/b92d559bd083f44df9f8f42a6ad149c1584ae94c/src/VK/base/FreeSyncHDR.h#L32))
This official AMD demo supports :
- Vulkan and Windows
- HDR10 (Rec.2020 primaries + PQ or scRGB primaries linear) or FreeSync HDR (Gamma 2.2 or scRGB primaries linear)
- Toggle local dimming from code

AMD AGS exposes two new display color modes :
- `FreeSync2_scRGB` and `FreeSync2_Gamma22` (now renamed to `Mode_FreesyncHDR_scRGB` and `Mode_FreesyncHDR_Gamma22`)

#### FreeSync HDR scRGB

Rec.709 primaries but color values outside [0 ; 1] allowed and won't be clipped, will be displayed if native display color space supports them.

Framebuffer : R16G16B16A16 float [0 ; 1]

Tonemapping : don't apply gamma, multiply by the monitor's dynamic range (max luminance - min luminance) divided by 80 nits (white level)

#### FreeSync HDR Gamma 2.2

Need a more correct tonemapping implementation : the colors are expected to be encoded in the display's native color space after tonemapping.

Framebuffer : R10G10B10A2 unorm

Tonemapping : gamma 2.2, tonemap to queried display native space (which may not exactly be the standard Rec.709 or Rec.2020)


```c++
DXGI_FORMAT fsHdrGetFormat(DisplayMode displayMode)
    {
        switch (displayMode)
        {
        case DISPLAYMODE_SDR:
            return DXGI_FORMAT_R8G8B8A8_UNORM;

        case DISPLAYMODE_FSHDR_Gamma22:
            return DXGI_FORMAT_R10G10B10A2_UNORM;

        case DISPLAYMODE_FSHDR_SCRGB:
            return DXGI_FORMAT_R16G16B16A16_FLOAT;

        case DISPLAYMODE_HDR10_2084:
            return DXGI_FORMAT_R10G10B10A2_UNORM;

        case DISPLAYMODE_HDR10_SCRGB:
            return DXGI_FORMAT_R16G16B16A16_FLOAT;

        default:
            return DXGI_FORMAT_UNKNOWN;
        }
    }
```
They still use `SetHDRMetaData(DXGI_HDR_METADATA_TYPE_HDR10, ...)`.

Source : [https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron/blob/b92d559bd083f44df9f8f42a6ad149c1584ae94c/src/DX12/base/FreesyncHDR.cpp#L235](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron/blob/b92d559bd083f44df9f8f42a6ad149c1584ae94c/src/DX12/base/FreesyncHDR.cpp#L235)

Saved FreeSync HDR technical doc (part 1) : [https://web.archive.org/web/20230309032155/https://gpuopen.com/learn/using-amd-freesync-2-hdr-color-spaces/](https://web.archive.org/web/20230309032155/https://gpuopen.com/learn/using-amd-freesync-2-hdr-color-spaces/)

Part 2 : [https://web.archive.org/web/20250130012831/https://gpuopen.com/learn/using-amd-freesync-2-hdr-tone-mapping/](https://web.archive.org/web/20250130012831/https://gpuopen.com/learn/using-amd-freesync-2-hdr-tone-mapping/)

Part 3 : [https://web.archive.org/web/20250125000956/https://gpuopen.com/learn/using-amd-freesync-2-hdr-gamut-mapping/](https://web.archive.org/web/20250125000956/https://gpuopen.com/learn/using-amd-freesync-2-hdr-gamut-mapping/)

### NVidia GSync HDR and RTX HDR

GSync HDR needs dedicated hardware (licenced by NVidia) in the monitor. It usually supports at least 1000 nits and DXI-P3 color gamut.
NVidia RTX HDR is an NVidia-exclusive feature of RTX remix that uses AI to upgrades frames rendered in SDR to some kind of reconstructed HDR in realtime. Think of it for dynamic range as to what DLSS is to resolution.

### VESA DisplayHDR certifications

VESA (*V*ideo *E*lectronics *S*tandards *A*ssociation) created the DisplayHDR certification as an attempt to disambiguate display HDR capabilities for consumers.

It defines a number of HDR "levels", all of them requiring HDR10 support (but can be lower than 10 bits per channel). It is not a format, not a signaling technology/protocol, just a standard for HDR monitor certification aimed at creating trust in the customers minds.

They [website](https://displayhdr.org/) details certification evaluation methods, performance levels and provides a list of certified monitor hardware.

I recommend you read the performance criteria [page](https://displayhdr.org/performance-criteria/).

TODO : display condensed performance criteria table

DisplayHDR levels 400 and 500 (the lowest) are usually insufficient for proper HDR viewing experience.
Most importantly, DisplayHDR 400 only uses 8 bits per channel and screen-level dimming (no local dimming) : it doesn't meet the full HDR10 requirements.
- It accepts HDR10 input signal but tonemaps it and displays on a 8 bit panel

### HGIG - advocates HDR for gaming, provides recommendations

TODO : explain headroom

HGIG stands for *H*DR *G*aming *I*nterest *G*roup. It is a coalition of video game and TV industry specialists that make recommendations about HDR for gaming.
It does not provide any technology or API. Any hardware that advertizes a "HGIG mode" doesn't follow the guidelines.

[This](https://www.hgig.org/doc/ForBetterHDRGaming.pdf) document gives more information on HDR issues for gaming, on the wide variety of platforms :
- It contains specific guidelines for display manufacturers, console manufacturers and game developers
- It defines 4 categories (levels) of displays
  - Category 1 (min luminance = 0.1 nits, max luminance = 600 nits) ~ Vesa DisplayHDR600
  - Category 2 (min luminance = 0.1 nits, max luminance = 1000 nits) ~ Vesa DisplayHDR1000
  - Category 3 (min luminance = 0.1 nits, max luminance = 4000 nits)
  - Category 4 (min luminance = 0.0 nits, max luminance = 10000 nits)

Link : [https://www.hgig.org/](https://www.hgig.org/)

### Recap

*Recap :*

|                    | SDR                           | HDR10                         | scRGB/CCCS         |
|--------------------|-------------------------------|-------------------------------|--------------------|
| Output Color Space | Rec.709                       | Rec.2020                      | scRGB              |
| EOTF               | sRGB, gamma [0 ; 1]           | ST 2084 PQ [0 ; 10000]        | sRGB [-0.5 ; 7.5]  |
| D3D Pixel Format   | R8G8B8A8_UNORM                | R10G10B10A2_UNORM             | R16G16B16A16_FLOAT |
| Gamut Coverage     | 33% visible color 70% Pointer | 60% visible color 99% Pointer | 100% Pointer       |

*Warning* : HDR10+ is not supported on Windows, only HDR10, DolbyVision, FreesyncHDR, GSync HDR.

### Checking which HDR technology is being used

You can easily query Windows API to know if HDR is in use on a specific monitor.

You can use DXGI or vendor-specific APIs to query color space and luminance information, from which you can infer HDR standard used (HDR10 for example).

But there is no real debug tool that intercepts the signal and gives you acces to the raw metadata, like a "Wireshark" for HDMI.

You can use your monitor's OSD (*O*n *S*creen *D*isplay) to get more information. On my ASUS TUF monitor, I can just go to System Setup > Information :
- Color Depth : 8 bits
- Format : RGB
- Range : Full Range
- EOTF : sRGB
- **This is the same with Windows HDR on/off at OS level**
- We can deduce : SDR



## Apple and EDR

EDR (*E*xtended *D*ynamic *R*ange)

Apple XDR displays support HDR using their own pipeline and signaling :
- PQ (ST.2084) for HDR content mastering and playback
- Apple P3‑D65 color space
- 16 bits per channel
- Tonemapping on OS-side

Apple's EDR technology handles SDR and HDR content through a unified pipeline to be displayed on their own HDR monitors through a custom pipeline.
As we just saw, they define a common EOTF and color space for all content. Already existing HDR content will therefore need to be converted to that working space first.

These Apple XDR displays do not support HDR10/DolbyVision signal. If you try to display HDR10/DolbyVision content (like a video), it will first be decoded, converted by the OS to the internal pipeline (PQ+P3) in software.

Plugging an apple XDR display into a Windows computer won't allow it to display HDR content.
You can however plug a generic HDR10 monitor on a Mac and EDR will know how to correctly output metadata and tonemapped content with the right signal.

EDR represents pixel values intensities using 16 bits floating point numbers per channel :
- 0.0 is pure black
- 1.0 reference white (UI elements reference luminance) and SDR maximum intensity. Controlled by the brightness slider, default : 400-500 nits.
- > 1.0 are HDR intensity values which may be clipped
- Peak white is usually 1600 nits (3.2x the reference white), anything above is clipped

SDR content is correctly displayed with [0 ; 1] luminance ranges.
HDR content has its intensity values mapped from [0 ; 10] to [0 ; 1600] nits (2000 nits is the peak for a XDR display).

They are blended correctly together and ensures that UI elements stay readable (fixed at 400-500 nits).

Sensors measure ambient light in the room and change EDR settings dynamically :
- White point luminance
- Black point luminance
- This works even on SDR displays

https://developer.apple.com/videos/play/wwdc2021/10161/

## EDID

The *E*xtended *D*isplay *I*dentification *D*ata is a VESA standard which can be supported by a display hardware (monitor) so that it can provide identification data to the GPU.
This monitor metadata can contain :
- Manufacturer name
- Serial number of the device
- Manufacturing week and year
- Chromaticity data CIE 1931 xy coordinates (and bit depth)
- Display gamma
- Supported timings
- Display physical size (in centimeters)
- Luminance range data

E-EDID (Enhanced EDID) supports other fields.

These information can be transferred through HDMI or DisplayPort.

The EDID provided by the monitor can be intercepted and modified by :
- The OS (through INF files on Windows)
- The display driver
- Any user program/kernel mode driver


Windows INF files documentation : [https://learn.microsoft.com/en-us/windows-hardware/drivers/display/overriding-monitor-edids](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/overriding-monitor-edids)
Source : [https://en.wikipedia.org/wiki/Extended_Display_Identification_Data](https://en.wikipedia.org/wiki/Extended_Display_Identification_Data)
Also see : [https://learn.microsoft.com/en-us/windows-hardware/drivers/display/overriding-monitor-edids](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/overriding-monitor-edids)

### Windows EDID API to query HDR metadata

You usually can't access the EDID metadata directly. Be aware that the monitor's EDID metadata is not necessarily correct, some values might be missing or even intentionally replaced by software !

You can use DXGI APIs :
- [IDXGIOutput::GetDesc](https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgioutput-getdesc)
- [IDXGIOutput1::GetDesc1](https://learn.microsoft.com/fr-fr/windows/win32/api/dxgi/nf-dxgi-idxgiadapter1-getdesc1)
- Windows will usually fill missing or invalid values with default SDR ones (this can also happen when duplicating output).

| Field                   | Meaning                                                          | HDR Relevance                                     |
|-------------------------|------------------------------------------------------------------|---------------------------------------------------|
| **ColorSpace**          | A `DXGI_COLOR_SPACE_TYPE` enum describing the output color space | Determines whether the display is operating in HDR (e.g., `RGB_FULL_G2084_NONE_P2020`) |
| **BitsPerColor**        | Number of bits per color channel                                 | HDR10 requires 10‑bit or higher                   |
| **RedPrimary[2]**       | Chromaticity coordinates for red                                 | Defines the display’s color gamut                 |
| **GreenPrimary[2]**     | Chromaticity coordinates for green                               | Defines the display’s color gamut                 |
| **BluePrimary[2]**      | Chromaticity coordinates for blue                                | Defines the display’s color gamut                 |
| **WhitePoint[2]**       | Chromaticity coordinates for white point                         | Defines the display’s white point                 |
| **MinLuminance**        | Minimum luminance in nits                                        | Used for HDR tonemapping metadata                 |
| **MaxLuminance**        | Peak luminance in nits                                           | Indicates HDR peak brightness capability          |
| **MaxFullFrameLuminance** | Peak luminance for full‑screen white                            | Important for HDR tone‑mapping and calibration    |

It is important to query the display's actual gamut, as it may be slightly different from the common color spaces (Rec.709, Rec.2020).

The DXGI_COLOR_SPACE_TYPE enum encodes several information (look at the [doc](https://learn.microsoft.com/fr-fr/windows/win32/api/dxgicommon/ne-dxgicommon-dxgi_color_space_type) for more information) :
- Color model (RGB or Ycbcr)
- Transfer function (gamma 1.0/linear, 2.2, ST.2084 PQ)
- Channel values encoding range (FULL = [0 ; 255], STUDIO = [16 ; 235] for TV video content)
  - You can also find the terminology FULL=VESA and STUDIO = LIMITED/CEA (ex : NVAPI `NV_DYNAMIC_RANGE_VESA` and `NV_DYNAMIC_RANGE_CEA`)
- Siting/chroma subsampling (NONE or LEFT), usually only useful for video display
- Color primaries (Rec.709, Rec.2020)

To know if the display supports HDR (DXGI1.6 or later):
```c++
ComPtr<IDXGIOutput6> output_6{ nullptr };
	if (SUCCEEDED(Output->QueryInterface(IID_PPV_ARGS(output_6.GetAddressOf()))))
	{

		DXGI_OUTPUT_DESC1 desc_1{};
		if (SUCCEEDED(output_6->GetDesc1(&desc_1)))
		{
			const bool is_hdr{ desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 || desc_1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 };
			return is_hdr;
		}
	}
```
DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 corresponding to HDR10/DolbyVision, and DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020 corresponding to scRGB.
You can also check DXGI_OUTPUT_DESC1::BitsPerColor and the gamut primaries on top of that.

*Disambiguating MaxLuminance and MaxFullFrameLuminance* :
- In Win RT API, these correspond, respectively to AdvancedColorInfo::MaxLuminanceInNits and AdvancedColorInfo::MaxAverageFullFrameLuminanceInNits
- The Dolby documentation explains this in more details [here](https://professionalsupport.dolby.com/s/article/Calculation-of-MaxFALL-and-MaxCLL-metadata?language=en_US)
- MaxLuminance is also called MaxCLL (*Maximum* *C*ontent *L*ight *L*evel) when talking about the source content being mastered in HDR signal static metadata. It is the maximum luminance (in nits) which can be displayed for a single pixel (or small areas covering the screen). This is the "advertised" peak brightness (like 2000 or 1000 nits).
- MaxAverageFullFrameLuminanceInNits is also called MaxFALL (*Maximum* *F*rame *A*verage *L*ight *L*evel) in HDR signal static metadata. Because the peak brightness can not be sustained for the whole display on a large area, but only for a single pixel or dimming zone, this is the practical max brightness if the whole display was set uniformly to the brightest color.
- ABL (*A*uto *B*rightness *L*imiter) for OLED displays reduces overall brightness when large areas of the screen are too bright. It helps avoid burn-in and reduce power consumption.
- This is a HDR10 static metadata, while DolbyVision allows these values to be dynamic metadata (per scene or per frame).


## HDR image formats

Some file formats support HDR data for exchange and storage.

### Radiance HDR - RGBE

24 bits RGB (one byte per channel) mantissa and one byte of "exponent".
- Another variant of the format uses the XYZ color space

Commonly used for environment maps.

Extensions : .hdr, .pic

### OpenEXR - EXR

The most versatile format out there. Open standard created by Industrial Light & Magic (ILM).

Supports 16 bits and 32 bits integers or IEEE floating-point numbers.
Can encode data in up to 64 channels, of different pixel sizes.
Supports lossless and lossy compression schemes.

Extremely useful for compositing (deep images, several "layers" of information, rich metadata).

Extension : .exr

### AV1 - AV2 - AVIF

Open video coding format, supports SDR and HDR, 8/10/12 bits.

Extension : .avif

### TIFF

## Windows (ICM, WCS, ACM)

Microsoft introduced *I*mage *C*olor *M*anagement system (ICM) with Windows 2000/XP/Server 2003. It provides a basic framework and API to ensure correct color reproduction across acquisition and display devices.
Image data can be converted between color spaces using ICC profiles provided by devices drivers or manually installed by the user.
Scanners or digital cameras can output images and inform the OS about their native color space or request automatic sRGB conversion.

ICM provides an API for user apps to perform color space conversions, which is useful for authoring content in a specific space (such as performing image transformations in linear space).
ICM is fully integrated and compatible with Windows' Graphics Device Interface (GDI).



From Windows Vista and onward, *W*indows *C*olor *S*ystem (WCS) 1.0 superseded ICM 2.0 completely.
It provides automatic color calibration across devices, and supports higher bit depth (more than 32 bits per pixel), wider gamut, multichannel workflows (more than 3) and HDR (with BT.2100 signals).
Under the hood, WCS, introduces the Color Infrastructure and Translation Engine (CITE). This newer processing pipeline also supports floating point color representation. The CITE engine ultimately applies a final color space translation when outputing to a display device, according to its configured color profile.
The color profiles are defined in XML (CIECAM02) or ICC v4 while keeping backwards compatibility with ICM's ICC profiles.

Windows often uses "Advanced Color" as an umbrella term for all of its operating system feature related to color management afterwards.
*Source : [https://learn.microsoft.com/en-us/windows/win32/wcs/advanced-color-icc-profiles](https://learn.microsoft.com/en-us/windows/win32/wcs/advanced-color-icc-profiles)*

With Advanced Color not supported (or before it existed) :
- Windows won't perform any kind of color transformation for the program's output, it just assumes SDR sRGB
- If you want more advanced color reproduction, you have to do it yourself, implementing gamut mapping as part of your rendering pipeline

Wide Color Gamut (WCG) refers to a color space with a larger color reproduction gamut than sRGB. It doesn't imply HDR, as the notion of dynamic range only applies to brightness levels.
sRGB only covers about 35% of human visible color (the full spectral locus of CIExy chromaticity diagrams).

Advanced Color, Auto Color Management and Auto HDR enable advanced color features for more modern display capabilities (HDR, WCG, high bit depth).
Advanced Color does not directly imply HDR, it can also be a SDR display with wider color gamut for example.

In Windows 10 version 1703, HDR support was added (HDR10, BT.2100 signaling), at the kernel level. System composition (at DWM level) was improved :
- This is the first "Avanced Color" feature
- It can now be performed using IEEE half precision floating-point (16 bits) instead of the usual (8 bits integer) depth.
- It supports the wide-gamut, high dynamic range scRGB color space (created by Microsoft), instead of the standard sRGB. It has the same primaries and white point (D65) as sRGB but allows coordinates to go below or above [0 ; 1] : [-0.5 ; 7.5[. _Important : scRGB is linear, floating-point, and doesn't use gamma-encoding as opposed to sRGB, making it ideal for compositing and image operations_. It covers 80% of the visible color space but also introduces imaginary colors (coordinates that don't map to any valid visible color, that fall outside of the color triangle). The values > 1.0 allow for higher dynamic range. The values < 0.0 can represent colors outside of the sRGB gamut (WCG).
- This is known as the Canonical Composition Color Space (CCCS), it's the internal, universal DWM working color space for all composition operations. It is not meant for display.
- The BT.2100 ST.2084 color space is not supported as it is too expensive for realtime composition. scRGB is much cheaper and covers a larger gamut.
- HDR signaling (BT.2100 standard) is done over DisplayPort or HDMI, using 10 bits per channel
- The app's rendered color data is now correctly preserved by the OS pipeline and correctly displayed on HDR-compatible monitors
- DWM converts the app's framebuffer from its provided color space to CCCS, performs all window/overlay blending operations
- The display driver takes the DWM composited final buffer and transforms it from CCCS to the output color space (BT.2100 ST.2084), performing any enabled color calibration 

Windows 10 version 1803 added the components that support DolbyVision HDR, but it was never integrated within D3D.

With the Windows 10 version 2004 (20H1) update, Microsoft introduced a new GPU-accelerated color transformation pipeline for display.
It provides better color accuracy over the previous much more basic GDI gamma ramp pipeline, along with adding support for HDR content output.
This doesn't require any setup from the programmer's perspective, only compliance from the hardware and device driver manufacturers.
- Color calibration is the process of ensuring that the display correctly matches its color space
- Manufacturing errors can make the monitor's panel display colors inaccurately
- Display manufacturers are responsible for making optical measurement of the panel's emitted light and generate a color transform that cancels out any inaccuracies. 
- Windows, at runtime, loads that monitor metadata to apply the transform to the display framebuffer (using the GPU hardware if possible) and allow apps to access that metadata through a hardware-agnostic API


Starting with the 2022 (22H2) update of Windows 11, Microsoft released another color compatibility system : Automatic Color Management (ACM).
This ensures that colors are displayed consistently for all apps, whether they manage their color manually or not.
- This update adds advanced color management on SDR displays, to make it more unified with the HDR workflow
- The DWM still performs composition in FP16/scRGB
- If the output display is SDR, the display kernel supports wider gamut (but standard luminance dynamic range), through higher bit depth UINT10+ (at least 10 bits) channels and SDR signaling
- Advanced Color and ACM is now available for both HDR and SDR displays !

Full Avanced Color support, the hardware should be at least :
- AMD Radeon RX 400 series +
- NVIDIA GeForce 10 series (Pascal) +
- Intel Core 10th generation (Ice Lake) +

| DR  | Luminance Interpretation | Luminance value of 1.0                            |
|-----|--------------------------|---------------------------------------------------|
| SDR | Display-referred         | Monitor white level                               |
| HDR | Scene-referred           | Fixed : 80 nits (nominal reference white in sRGB) |

### Support
[This](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range#system-requirements-and-operating-system-support) documentation lists the requirements for HDR to be supported on Windows :
- Windows 10 version 1709 or later (basic Advanced Color support : HDR10)
- Windows 11 version 22H2 or later (for Avanced Color support for SDR displays)
- The display must implement HDR10 signaling or any signal compliant with BT.2100 ST.2084 (PQ)
- Windows 11 22H2 will display the HDR certification in the Display's Avanced Settings section
- For GPUs : NVidia GeForce 10XX series (Pascal) or later, AMD Radeon RX 400 series or later, sile Intel Core 10th gen (Ice Lake) or newer
- GPU graphics driver should use WDDM 2.7 or later (HDR displays, Windows 10 version 2004) or WDDM 3.0 or later (SDR displays support with Advanced Color, Windows 11 version 21H2)
- D3D11, D3D12, D2D, DXGI, Win2D, XAML, 

### Windows querying APIs

#### WinRT DisplayInformation

Query from a HWND :

```c++
	auto factory{ winrt::get_activation_factory<DisplayInformation,
		IDisplayInformationStaticsInterop>() };

	DisplayInformation display_info{ nullptr };

	winrt::check_hresult(
		factory->GetForWindow(
			window,
			winrt::guid_of<DisplayInformation>(),
			winrt::put_abi(display_info)
		)
	);

	return display_info;
```

Query from a HMONITOR :

```c++
	auto factory{ winrt::get_activation_factory<DisplayInformation,
		IDisplayInformationStaticsInterop>() };

	DisplayInformation display_info{ nullptr };

	winrt::check_hresult(
		factory->GetForMonitor(
			monitor,
			winrt::guid_of<DisplayInformation>(),
			winrt::put_abi(display_info)
		)
	);
```

For a UWP/CoreWindow app (not compatible with Win32) :

```c++
	// Not usable for win32, see : https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/desktop-to-uwp-supported-api

	auto factory{ winrt::get_activation_factory<DisplayInformation>() };
	// Query the statics interface
	IDisplayInformationStatics statics{ factory.as<IDisplayInformationStatics>() };
	return statics.GetForCurrentView();
```

*DisplayInformation* members :
- [https://learn.microsoft.com/fr-fr/uwp/api/windows.graphics.display.displayinformation?view=winrt-26100](https://learn.microsoft.com/fr-fr/uwp/api/windows.graphics.display.displayinformation?view=winrt-26100)
- Get information about DPI, resolution scale, resolution
- Use GetAdvancedColorInfo method to get a AdvancedColorInfo instance
- Register a callback on DisplayInformation::AdvancedColorInfoChanged to know if Advanced Color configuration changed (such as toggling HDR on or off, changing luminance or color gamut settings at runtime)

#### AdvancedColorInfo

Only available for UWP apps (which have a core window).
GetAdvancedColorInfo was added in Windows 10 version 1803 (SDK 17134)

Use [DisplayInformation::GetAdvancedColorInfo](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.display.displayinformation.getadvancedcolorinfo?view=winrt-26100) to get a [AdvancedColorInfo](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.display.advancedcolorinfo?view=winrt-26100) instance.
Using its [AdvancedColorInfo::CurrentAdvancedColorKind](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.display.advancedcolorinfo.currentadvancedcolorkind?view=winrt-26100) property, know what type of advanced color management is supported :
- SDR (composition in RGB 24 bits, sRGB gamma)
- WCG SDR (composition in FP16 scRGB), output as sRGB
- HDR (composition in FP16 scRGB), output as BT.2100 ST.2084

Some events are provided to respond to color capabilities changes.
Returns info about the main display (= the display that contains the center of the window).

#### IDXGIOutput4

[IDXGIOutput4::CheckOverlayColorSpaceSupport](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgioutput4-checkoverlaycolorspacesupport) checks that a specific image format supports a specific display color space on this display for composition swapchains (overlays).

#### IDXGIOutput6

DXGI 1.6 and above.

Supports regular and UWP apps, compatible with DirectX.
Only supports HDR, no SDR with advanced color capabilities (like Windows 11 2022 auto color management).

[IDXGIOutput6::GetDesc1](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_6/nf-dxgi1_6-idxgioutput6-getdesc1) returns a [DXGI_OUTPUT_DESC1](https://learn.microsoft.com/en-us/windows/win32/api/DXGI1_6/ns-dxgi1_6-dxgi_output_desc1) instance.
It is obtained from the ST.2086 HDR static metadata.
Check the [DXGI_OUTPUT_DESC1::ColorSpace](https://learn.microsoft.com/en-us/windows/win32/api/dxgicommon/ne-dxgicommon-dxgi_color_space_type) property, determine which advanced color features are active :
- DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709 : standard SDR, standard gamut (no HDR, no WCG) or SDR with advanced color capabilities (WCG), it is unfortunate that windows doesn't distinguish the two !
- DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 : HDR display with **ALL** advanced color capabilities (HDR10, PQ EOTF). Windows will usually report this when HDR is enabled at OS level.
- DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020  : HDR display with advanced color capabilities (scRGB)

Returns info about the main display (= the display that contains the center of the window).

DXGI_OUTPUT_DESC1 also contains min/max luminance, number of bits per channel, and color gamut primaries.

DXGI doesn't allow you to query for other supported but not active advanced color kinds !

Check IDXGIFactory1::IsCurrent every frame, if FALSE, or in reaction to a WM_DISPLAYCHANGE/WM_SIZE message, query a new DXGI_OUTPUT_DESC1 to get updated values.
- Indeed, the values can change at runtime, is the OS changes HDR settings or a new display is plugged
- Even if IDXGIFactory1::IsCurrent returns TRUE, the OS might still have updated the display configuration (ex : luminance or color gamut), or the screen's OSD menu can be used to change settings. Do not cache these values !
- If available, a reliable way to know if these values changed is the DisplayInformation::AdvancedColorInfoChanged event

For a more complete example, see the section [Windows EDID API to query HDR metadata](#windows-edid-api-to-query-hdr-metadata) above.

See the [Microsoft D3D12 HDR sample](https://github.com/Microsoft/DirectX-Graphics-Samples/tree/master/Samples/Desktop/D3D12HDR).

Swapchain setup :
- FLIP mode not BITBLT (otherwise not compatible with Advanced Color processing for DWM)
- If not FLIP mode, it will only work on FULLSCREEN EXLUSIVE or be clamped otherwise
- 1 (IDEAL) : Use DXGI_FORMAT_R16G16B16A16_FLOAT (= FP16 scRGB, the CCCS of DWM). Floating points format is treated by default as DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709 color space. Consumes 64 bits per RGBA pixel (beware of memory and bandwidth consumption). Works for all types of advanced color displays (SDR/WCG SDR/HDR). Luminance of RGB(1,1,1) is 80 nits, 1000 nits white is RGB(12.5, 12.5, 12.5). Wide gamut uses negative values. 
- 2 : Or use DXGI_FORMAT_R10G10B10A2_UNORM (HDR10) and manually specify the color space [IDXGISwapChain3::SetColorSpace1](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiswapchain3-setcolorspace1), to DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 (HDR10 / BT.2100) instead of the default sRGB. Consumes 32 bits per pixel. *This is only for HDR display, the swapchain must not be using any kind of blending/transparency/overlay but is more performant, useful for video players*.

SetColorSpace1's support can be checked with :
```c++
::UINT ColorSpaceSupport{ 0 };
HRESULT hr{ SwapChain4->CheckColorSpaceSupport(ColorSpace, &ColorSpaceSupport) };

// ...

if (SUCCEEDED(hr) && (ColorSpaceSupport & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) != 0)
{
    // Call SetColorSpace1
}
```

If no advanced color features are supported, or your window overlaps two monitors with different configuration, the DWM will automatically clip anything outside of [0 ; 1].

In an application that needs to draw both SDR and HDR content (like UI elements in a video game) :
- Ensure that the SDR content looks consistent in HDR
- Windows allows users to set the SDR white reference point (pure white RGB(1.0, 1.0, 1.0)) luminance if displayed in HDR. The default nominal white level is 80 nits (D2D1_SCENE_REFERRED_SDR_WHITE_LEVEL), but each HDR display can have a different one !!!
- Allow the user to set this value in the game settings (first start screen) or get it from the Windows configuration set by the user

[winuser.h QueryDisplayConfig](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig) an [DISPLAYCONFIG_SDR_WHITE_LEVEL](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-displayconfig_sdr_white_level) to access the display's current white level.

RGB_FULL_G22_NONE_P709 is the default SDR sRGB Rec.709 gamma 2.2 color space. Usually, it uses R8G8B8A8_UNORM formats.
RGB_FULL_G10_NONE_P709 is the default HDR color space.
RGB_FULL_G2084_NONE_P2020 is not the default HDR color space. It is compatible with R8G8B8A8_UNORM and R10G10B10A2_UNORM (best, but forces a conversion to the OS'CCCS).

**This is everything required to setup HDR on Windows with D3D12. The graphics driver will correctly detect HDR and signal the display appropriately.**

#### IDXGISwapChain3

[IDXGISwapChain3::CheckColorSpaceSupport](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiswapchain3-checkcolorspacesupport) checks whether the current swapchain settings support being displayed to the specified color space. This can be useful to later call SetColorSpace1.

#### IDXGISwapChain4

**[IDXGISwapChain4::SetHDRMetaData](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_5/nf-dxgi1_5-idxgiswapchain4-sethdrmetadata) is no longer recommended to call directly.**
What Microsoft recommends now is to query the display HDR capabilities, color space, gamut and luminance ranges and tonemap your content appropriately.

It allows the app to set the HDR and WCG header matadata for HDR and HDR10+.
Don't call it unless you know what you are doing.

You pass it a `DXGI_HDR_METADATA_HDR10` (associated with type `DXGI_HDR_METADATA_TYPE_HDR10`), which allows you to :
- Specify the RGB primaries in xy color space
- The white point in xy color space
- Luminance levels

There is also a type `DXGI_HDR_METADATA_TYPE_HDR10PLUS` but it doesn't seem to correspond to any documented metadata type.
HDR10+ is not supported on windows anyway (only HDR10 and DolbyVision, D3D only supporting HDR10).

*Warning* : The official Microsoft documentation recommends not using SetHDRMetaData anymore.

The metadata is not guaranteed to be sent to the monitor (some GPU drivers might strip this data or replace it).
The better approach is to only set the swapchain's color space and match your tonemapping to the display's capabilities.


See [this](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range) for the more modern approach.

#### Setting HDR metadata using vendor-specific API

Since `IDXGISwapChain4::SetHDRMetaData` is not recommended, and it might not be available (pre DXGI1.5) or not working as expected, there are more reliable ways to set HDR metadata per monitor.
Microsoft explains in their own documentation that the values in `DXGI_OUTPUT_DESC1` (obtained from a call to `IDXGIOutput6::GetDesc1`) might contain invalid or default data. Indeed, if EDID properties could not be queried, it fills the missing values with default ones from a SDR configuration.
Furthermore, DXGI doesn't provide any reliable way to enable HDR for a specific display, Windows might detect it when setting display color space and swapchain format, but it isn't guaranteed.


Vendor-specific APIs will give you the most control, at the expanse of being non-portable.
Again, it is important to remember that all of this is totally optional to make a D3D12 app work with HDR ! This is just to go the extra step and query more accurate information.

D3D12 and DXGI swapchains are capable of being setup for HDR and the graphics driver will correctly enable HDR automatically (if not disabled at OS level and supported by display).

##### NVidia (NVAPI)

All NVidia GPUs from the 900 and 1000 series (and above) support HDR output : [source](https://developer.nvidia.com/high-dynamic-range-display-development).

NVidia provides access to this feature for NVidia hardware through the [*NVAPI*](https://developer.nvidia.com/nvapi/get-started). You can also use it for GPU driver management, enabling NVidia HLSL extensions or querying advanced hardware and memory information.

I recommend using this mirror git repo : [https://github.com/NVIDIA/nvapi/tree/main](https://github.com/NVIDIA/nvapi/tree/main). You can use it in your project as a git submodule (or download it with `FetchContent_Declare` if you are using CMake). It doesn't contain the full source code of NVidia proprietary software, only the headers and compiled x84/x64 static libraries.

**Note : NVidia's NVAPI is only available on Windows.**

Most functions related to display and color management will be prefixed with `NvAPI_Disp_<...>`.

You can get NVidia monitor ID (type NvU32) from display name using `NvAPI_DISP_GetDisplayIdByDisplayName` :
- First use Windows' `GetMonitorInfoA` to get monitor name from HMONITOR (access the `MONITORINFOEX::szDevice` field)
- It returns a Windows display name such as "\\\\.\\DISPLAY1\"
- NVidia doc ([https://archive.docs.nvidia.com/gameworks/content/gameworkslibrary/coresdk/nvapi/group__dispcontrol.html#ga5845ed3c1a568167d3ab658e667d7d11](https://archive.docs.nvidia.com/gameworks/content/gameworkslibrary/coresdk/nvapi/group__dispcontrol.html#ga5845ed3c1a568167d3ab658e667d7d11)) states that the expected display names on Windows should be formatted like "\\\\DISPLAY1", while Windows display names contain a slightly different format : "\\\\.\\DISPLAY1\\".
- It isn't clear if we need to manually reformat this name

Use `NvAPI_DISP_GetEdidData` to query raw EDID data (don't use for tonemapping, don't try to parse every field) :
- The returned flags also tell you where the EDID data comes from (see `NV_EDID_FLAG` : raw, modified by driver, forced by software, monitor INF file)
- The EDID data is a raw byte array
- Call in two passes, first to get a buffer size (passing a nullptr buffer), then allocate the buffer and call again
- The version field should be `NV_EDID_DATA_VER`

`NvAPI_Disp_GetHdrCapabilities` allows to query HDR capabilities of a display/monitor, without HDR being necessarily enabled on Windows or on the current display mode, returning a `NV_HDR_CAPABILITIES` type :
- isST2084EotfSupported : is HDR10 (PQ EOTF) supported, which means that `NV_HDR_MODE_UHDA` can be enabled (regular HDR10 on Windows)
- isTraditionalHdrGammaSupported : is older HDR+gamma supported (you most likely don't want to support this)
- isEdrSupported : Extended Dynamic Range on SDR displays (Apple specific)
- driverExpandDefaultHdrParameters : if some values are 0 (from EDID), this value indicates if the driver can replace them with meaningful values or if the reported zero values should be kept
- isTraditionalSdrGammaSupported : regular HDMI2.0a SDR gamma
- isDolbyVisionSupported : DolbyVision support
- isHdr10PlusSupported : HDR10+ support
- isHdr10PlusGamingSupported : HDR10+ Gaming support
- isNvidiaCertifiedDisplay : GSync HDR certification
- Display gamut primaries and white point. Values are 16 bits integer which need to be mapped from [0 ; 50000] to [0 ; 1]. Just divide by 50000.
  - The display's actual native gamut might not be exactly Rec.709, Rec.2020, that's why querying is important to correctly perform tonemapping
- Luminance ranges of the currently displayed **content** (not the display's actual capabilities)
  - desired_content_max_luminance : [0 ; 65535] nits, no mapping needed
  - desired_content_min_luminance : [0 ; 65535] to [0 ; 6.5535] nits, divide by 10000
  - desired_content_max_frame_average_luminance : [0 ; 65535] nits, no mapping needed
- You can also access raw HDR static metadata, but this may be useless or redundant with the previous fields

**Use this `NvAPI_Disp_GetHdrCapabilities` method for querying HDR compatibility and display hardware capabilities even if the display isn't currently in an HDR display mode.**

`NvAPI_Disp_GetHdrToneMapping` can query how tonemapping is performed for a monitor :
- NV_HDR_TONEMAPPING_APP specifies that tonemapping to the expected output color space has to be done on the application side (you have to code it)
- NV_HDR_TONEMAPPING_GPU specified that the GPU hardware will perform tonemapping from the application's source color space to the display's expected color space
- Most code I have seen keep this setting at NV_HDR_TONEMAPPING_GPU to remove the hassle of implementing this step
- There is a setter function `NvAPI_Disp_SetHdrToneMapping`

`NvAPI_Disp_GetOutputMode` queries which actual signaling technology is being used for output :
- SDR
- HDR10
- HDR10+ Gaming
- (no HDR10+, no DolbyVision)
- There is a setter function `NvAPI_Disp_SetOutputMode` which returns the old output mode through the inout parameter

`NvAPI_Disp_GetSourceColorSpace` queries the rendered source color space HDR metadata of an application :
- The application is identified by the last parameter (`NvU64 sourcePID`), which is a process ID (you can use Windows' `GetCurrentProcessId`)
- The color space types are
  - sRGB (which corresponds to `DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709`)
  - xRGB (which corresponds to scRGB/linear float16 `DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709`)
  - REC2100 (which corresponds to BT.2100 HDR10 `DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020`)
- There is a setter function `NvAPI_Disp_SetSourceColorSpace`
- This is a nice, easy to use API if the content you want to display falls in these color spaces
- If it doesn't fit your needs and you want more control over the static metadata, see the following functions

You can also similarly use `NvAPI_Disp_GetSourceHdrMetadata` to get the whole static HDR metadata set by an application (such as a call to IDXGISwapChain4::SetHDRMetaData).
- There is a setter function `NvAPI_Disp_SetSourceHdrMetadata` for setting HDR static metadata
- Again, `NvAPI_Disp_SetSourceColorSpace` is just a nice helper, which sets pre-defined color spaces !

For controlling HDR settings, use `NvAPI_Disp_HdrColorControl` :
- Can get or set `NV_HDR_COLOR_DATA`
- Check field `NV_HDR_MODE hdrMode`
  - `NV_HDR_MODE_OFF` (and obsolete `NV_HDR_MODE_SDR`) : SDR
  - `NV_HDR_MODE_UHDA` : **Use this for HDR**, HDR enabled (source : Windows CCCS = scRGB, output display : HDR10, RGB or YCC, 10 or 12 bits, PQ EOTF)
	- On my Windows computer, when HDR is enabled, this is generally what will be returned by `NvAPI_Disp_HdrColorControl` (GET).
  - `NV_HDR_MODE_UHDA_PASSTHROUGH` : HDR enabled (HDR10, no tonemap, 10 bits, signal already assumed to be in HDR10 format)
  - `NV_HDR_MODE_DOLBY_VISION`, `NV_HDR_MODE_EDR`, `NV_HDR_MODE_SDR`, `NV_HDR_MODE_UHDA_NB` and `NV_HDR_MODE_UHDBD` are obsolete
- Will only return valid gamut and luminance values if HDR is enabled
  - max_display_mastering_luminance : [1 ; 65535] to [1.0 ; 65535] nits, no mapping needed
  - min_display_mastering_luminance : [1 ; 65535] to [1.0 ; 6.5535] nits, divide by 10000
  - max_content_light_level (MaxCLL) : [1 ; 65535] to [1.0 ; 65535] nits, no mapping needed
  - max_frame_average_light_level (MaxFALL) : [1 ; 65535] to [1.0 ; 65535] nits, no mapping needed
  - Just like for the `NV_HDR_CAPABILITIES` type, division by 10000 for luminance values is only needed for min luminance
  - Gamut values (primaries and white point) : [0.0 ; 50000] to [0 ; 1], divide by 50000
- Otherwise, if invalid data or HDR mode not HDR enabled, use `NvAPI_Disp_ColorControl` for SDR

**As a quick recap, apply the 10000 nits division to these luminance values :**
- `NV_HDR_COLOR_DATA::mastering_display_data::min_display_mastering_luminance` [1.0 ; 6.5535] nits
- `NV_HDR_METADATA::min_display_mastering_luminance` [0.0 ; 6.5535] nits
- `NV_HDR_CAPABILITIES::display_data::desired_content_min_luminance` [1.0 ; 6.5535] nits

For controlling SDR settings, use `NvAPI_Disp_ColorControl` with `NV_COLOR_DATA` struct. It provides basic data :
- Color format (`NV_COLOR_FORMAT`) for data transmission. This is what we can also call the color model.
  - NV_COLOR_FORMAT_RGB             = 0,
  - NV_COLOR_FORMAT_YUV422,
  - NV_COLOR_FORMAT_YUV444,
  - NV_COLOR_FORMAT_YUV420, 
  - NV_COLOR_FORMAT_DEFAULT         = 0xFE, 
  - NV_COLOR_FORMAT_AUTO            = 0xFF
- Bits per channel (NV_BPC) : 6, 8, 10, 12, 16
- Desktop color depth (this seems redundant, `NV_DESKTOP_COLOR_DEPTH`), adds HDR and WCG usage information to previous member field
  - NV_DESKTOP_COLOR_DEPTH_DEFAULT         = 0x0,                                    // set if the current setting should be kept
  - NV_DESKTOP_COLOR_DEPTH_8BPC            = 0x1,                                    //8 bit int per color component (8 bit int alpha)
  - NV_DESKTOP_COLOR_DEPTH_10BPC           = 0x2,                                    //10 bit int per color component (2 bit int alpha)
  - NV_DESKTOP_COLOR_DEPTH_16BPC_FLOAT     = 0x3,                                    //16 bit float per color component (16 bit float alpha)
  - NV_DESKTOP_COLOR_DEPTH_16BPC_FLOAT_WCG = 0x4,                                    //16 bit float per color component (16 bit float alpha) wide color gamut
  - NV_DESKTOP_COLOR_DEPTH_16BPC_FLOAT_HDR = 0x5,                                    //16 bit float per color component (16 bit float alpha) HDR
  - NV_DESKTOP_COLOR_DEPTH_MAX_VALUE       = NV_DESKTOP_COLOR_DEPTH_16BPC_FLOAT_HDR, // must be set to highest enum value
- NV_DYNAMIC_RANGE
  - NV_DYNAMIC_RANGE_VESA [0 ; 255] range RGB (a.k.a. FULL in D3D terminology, PC display)
  - NV_DYNAMIC_RANGE_CEA [16 ; 235] range typically YCbCr (a.k.a. LIMITED or STUDIO in D3D terminology, usually for video content or TV broadcasting)
    Values in [0 ; 255] will get clipped to CEA range. Consoles may have dedicated hardware to a avoid clipping and scale/offset to the correct LIMITED range
  - NV_DYNAMIC_RANGE_AUTO chooses automatically (based on EDID and OS settings I guess)

All these API functions come with versioned payload structs :
- Ex : `NV_HDR_COLOR_DATA` has `NV_HDR_COLOR_DATA_VER` which is defined to either `NV_HDR_COLOR_DATA_VER2` or `NV_HDR_COLOR_DATA_VER1`
- I recommend using this version macro, as it should match the latest version
- Find the corresponding version types for each payload struct !
- Check the return type (`NvAPI_Status`) for failure, and display error message with `NvAPI_GetErrorMessage`
- I have seen some code patterns that first try explicitly with `NV_HDR_COLOR_DATA_VER2` and, in case of failure, retry with the older `NV_HDR_COLOR_DATA_VER1`


**Tests :**

On Windows 10 version 22H2

`NvAPI_Disp_SetOutputMode` :

| Requested Mode                           | Current Mode (`NvAPI_Disp_GetOutputMode` beforehand) | Current Mode (`NvAPI_Disp_SetOutputMode` returned inout param)   | `NvAPI_Disp_GetOutputMode` aftrwards     | Windows HDR Setting | Result                                                                                          |
|------------------------------------------|------------------------------------------------------|------------------------------------------------------------------|------------------------------------------|--------------------|--------------------------------------------------------------------------------------------------|
| NV_DISPLAY_OUTPUT_MODE_SDR               | NV_DISPLAY_OUTPUT_MODE_SDR                           | NV_DISPLAY_OUTPUT_MODE_SDR                                       | NV_DISPLAY_OUTPUT_MODE_SDR               | OFF                | No error. No setting changed.                                                                    |
| NV_DISPLAY_OUTPUT_MODE_HDR10             | NV_DISPLAY_OUTPUT_MODE_SDR                           | NV_DISPLAY_OUTPUT_MODE_SDR                                       | NV_DISPLAY_OUTPUT_MODE_HDR10             | OFF                | Turns OS HDR On temporarily (Windows Setting)                                                    |
| NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | NV_DISPLAY_OUTPUT_MODE_SDR                           | NV_DISPLAY_OUTPUT_MODE_SDR                                       | NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | OFF                | Turns OS HDR On temporarily (Windows Setting, no specific indication that this is HDR10+ Gaming) |
| NV_DISPLAY_OUTPUT_MODE_SDR               | NV_DISPLAY_OUTPUT_MODE_HDR10                         | <untouched : input param> because of error                       | NV_DISPLAY_OUTPUT_MODE_HDR10             | ON                 | Error : `NVAPI_RESOURCE_IN_USE`. No setting changed.                                             |
| NV_DISPLAY_OUTPUT_MODE_HDR10             | NV_DISPLAY_OUTPUT_MODE_HDR10                         | NV_DISPLAY_OUTPUT_MODE_HDR10                                     | NV_DISPLAY_OUTPUT_MODE_HDR10             | ON                 | No error. No setting changed. Probably because before (HDR10) == after (HDR10).                  |
| NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | NV_DISPLAY_OUTPUT_MODE_HDR10                         | NV_DISPLAY_OUTPUT_MODE_HDR10                                     | NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | ON                 | No error. No setting changed. Probably because before (HDR10) ~= after (HRD10+ Gaming).          |

On Windows 11 version 23H2 - LG TV SSCR2

`NvAPI_Disp_SetOutputMode` :

| Requested Mode                           | Current Mode (`NvAPI_Disp_GetOutputMode` beforehand) | Current Mode (`NvAPI_Disp_SetOutputMode` returned inout param)   | `NvAPI_Disp_GetOutputMode` aftrwards     | Windows HDR Setting | Result                                                                                          |
|------------------------------------------|------------------------------------------------------|------------------------------------------------------------------|------------------------------------------|--------------------|--------------------------------------------------------------------------------------------------|
| NV_DISPLAY_OUTPUT_MODE_SDR               | NV_DISPLAY_OUTPUT_MODE_SDR                           | NV_DISPLAY_OUTPUT_MODE_SDR                                       | NV_DISPLAY_OUTPUT_MODE_SDR               | OFF                | No error. No setting changed.                                                                    |
| NV_DISPLAY_OUTPUT_MODE_HDR10             | NV_DISPLAY_OUTPUT_MODE_SDR                           | NV_DISPLAY_OUTPUT_MODE_SDR                                       | NV_DISPLAY_OUTPUT_MODE_HDR10             | OFF                | Turns OS HDR On temporarily (Windows Setting)                                                    |
| NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | NV_DISPLAY_OUTPUT_MODE_SDR                           | <untouched : input param> because of error                       | NV_DISPLAY_OUTPUT_MODE_SDR               | OFF                | Error : `NVAPI_RESOURCE_IN_USE`. No setting changed.                                             |
| NV_DISPLAY_OUTPUT_MODE_SDR               | NV_DISPLAY_OUTPUT_MODE_HDR10                         | <untouched : input param> because of error                       | NV_DISPLAY_OUTPUT_MODE_HDR10             | ON                 | Error : `NVAPI_RESOURCE_IN_USE`. No setting changed.                                             |
| NV_DISPLAY_OUTPUT_MODE_HDR10             | NV_DISPLAY_OUTPUT_MODE_HDR10                         | NV_DISPLAY_OUTPUT_MODE_HDR10                                     | NV_DISPLAY_OUTPUT_MODE_HDR10             | ON                 | No error. No setting changed. Probably because before (HDR10) == after (HDR10).                  |
| NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING  | NV_DISPLAY_OUTPUT_MODE_HDR10                         | <untouched : input param> because of error                       | NV_DISPLAY_OUTPUT_MODE_HDR10             | ON                 | Error : `NVAPI_RESOURCE_IN_USE`. No setting changed.                                             |


We can conclude that this function (and its query counterpart `NvAPI_Disp_GetOutputMode`) control **the OS-level setting** for HDR activation.
This changes the value of "HDR enabled" Windows display setting for this monitor, you can see the toggle changing in the Settings App > Display > [Select your display] > HDR Enabled. It causes a display mode change, with a few seconds of black screen. On my monitor, I can clearly see when HDR is being turned on.

Since this affects a user-level option, which might be turned off voluntarily by the user, the best practice would be to ask before applying this override.

We can also see that both  `NV_DISPLAY_OUTPUT_MODE_HDR10` and `NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING` enable HDR in Windows but the HDR10+ Gaming mode isn't displayed differently nor explicitly exposed in the settings.
- `NvAPI_Disp_GetOutputMode` can still correctly return `NV_DISPLAY_OUTPUT_MODE_HDR10PLUS_GAMING` if set from NVAPI
- The Windows settings toggle (manual user set) gets reported as `NV_DISPLAY_OUTPUT_MODE_HDR100000`

The difference in behavior in the two tests can not just be explained by the Windows versions, this was conducted on two different computers with disparate driver versions.
This override is gracefully reverted when the process is terminated !


On AMD's side, they provide the AGS (*A*MD *G*PU *S*ervice) library :

#### Issues on laptops and vendor-specific API

On a desktop computer, you can plug your monitor either on the motherboard's ports (which will use the integrated GPU) or on each dedicated GPU's external ports.

This physically connects the display to the GPU that will "own" it. The dedicated GPU can render images to a framebuffer in its own VRAM, which will be presented to the connected monitor directly.

On a laptop, the main screen is connected and "owned" by the integrated GPU (iGPU). Even if you disable the iGPU and force the use of the dedicated GPU (dGPU), this won't change the physical connection of the devices.

Also, at runtime, based on your performances settings, power being plugged or not, the system might decide to switch between iGPU and dGPU.

*One of the symptoms of this is not being able to access the monitor through vendor-specific APIs* :
- For instance, NVAPI's `NvAPI_DISP_GetDisplayIdByDisplayName` or `NvAPI_EnumNvidiaDisplayHandle` will always fail with error code NVAPI_NVIDIA_DEVICE_NOT_FOUND
- This means that you won't be able to use these vendor-specific APIs to control HDR or color data

In these cases, the display is owned by the iGPU, available to the OS (Windows), but the dGPU has no complete knowledge of it. You might still be able to query basic information, such as :
- Memory stats
- Temperatures
- Power states
- Fan settings
- Clock settings

No display-related task can be performed by these APIs in this case. However, D3D, through the DXGI API can still see all the displays and query their capabilities, using `IDXGIAdapter::EnumOutputs`, even if they are not directly plugged into the GPU (DXGI Adapter).

The way the dGPU can display images is by rendering the frame in its VRAM, letting the iGPU copy it to its internal memory, allowing the screen to present the frame normally.
The iGPU is essentially "stealing" the work of the dGPU, and can, at any time, disable the dGPU and render everything by itself, based on the power management strategy  : in D3D this triggers a device lost event.

dGPU (NVidia, AMD...) -> system available memory -> iGPU -> [embedded DisplayPort] display

or

iGPU -> [embedded DisplayPort] display -> [embedded DisplayPort] display

but never

dGPU (NVidia, AMD...)

You can see which GPU is rendering to the display in the windows settings : Settings > System > Display > scroll down to Advanced display settings. On my computer, it says : "connected to Intel(R) Iris(R) Xe Graphics", which is the iGPU. If I switch to a graphics heavy workload, it will display my dGPU's name.
-> It doesn't really show that only the iGPU "owns" the display connection. Every image has to go through it, the dGPU's DAC isn't plugged directly to the embedded display

Copying the framebuffer to the system main memory (blit operation) may introduce a little bit of latency (copying data through PCIE).
On NVidia GPUs, this management feature is implemented directly in the dGPU driver and is known as [Optimus](https://en.wikipedia.org/wiki/Nvidia_Optimus).
Optimus tries to analyze the types of workload any application performs on the computer. It intercepts certain function calls and library loads :
- D3D calls
- DirectX Video Acceleration (video playback) calls
- CUDA
- Vulkan

Using these detection strategies, it can decide whether to switch off the dGPU and let the iGPU handle everything. This is the default solution on laptops equipped with NVidia GPUs.
NVidia Optimus can not bypass this hardware limitation of the display being connected to the iGPU. Instead of a basic power switching strategy where the dGPU is forcefully disabled along with its driver, and control is given back to the iGPU, Optimus tells the iGPU to either :
- Perform full rendering and display
- Or, display a framebuffer, rendered by the dGPU and copied using the faster "Optimus Copy Engine" from VRAM to system memory
- Optimus can switch between the two at runtime, seamlessly


Some modern gaming laptops have added a new chip on the motherboard : the MUX switch.
MUX is the short for *multiplexer*.

This gives the user (and user programs) control over this default behavior :
- You can forcefully bypass the iGPU and connect the display directly to the dGPU
- This piece of hardware acts as a switch, controlled by code, over the *physical* connection of the display to either the iGPU or the dGPU. It actually reroutes the electrical signal of the embedded DisplayPort connection.
- By default, some laptops have the MUX switch set to "Auto", which means that the GPU driver can decide to switch between iGPU and dGPU based on power settings, performance needs
- Users can override this, using softwares like [Asus Armoury Crate](https://rog.asus.com/articles/rog-gaming-laptops/maximize-your-rog-laptops-performance-with-a-mux-switch/) or [MSI Center](https://fr.msi.com/faq/faq-8805)
- Most laptops (especially the oldest and the less expensive ones) *don't have a MUX switch* and still rely on the old behavior
- The OS or software can control the MUX switch using ACPI. On Windows, this feature is called ADS (*A*utomatic *D*isplay *S*witch) : [https://learn.microsoft.com/en-us/windows-hardware/drivers/display/automatic-display-switch](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/automatic-display-switch), for Windows 11 v24H2.

We can now have the following configuration :

dGPU (NVidia, AMD...) -> [embedded DisplayPort] display

The MUX switch is a hardware solution that provides better latency in full dGPU graphics workloads, replacing NVidia Optimus (software only) in that case.
Using a MUX switch and switching to fully dGPU direct display, G-Sync can work.

#### Turning on HDR

HDR might be turned off at the OS level by the user. There is no reliable way to force it on from cone, nor should you try to do it.
You can have an error message in your application prompting the user to enable HDR.

#### Tonemapping

Most of the time the HDR content being rendered exceeds the gamut and dynamic range capabilities of the display (whether it is SDR/WCG SDR/HDR).

Tonemap your rendered content to "compress" the range of colors to fit the representable colors on the display.
Most tonemappers can be configured with a min and max luminance, which can be read from the display's information (see [DXGI_OUTPUT_DESC1](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_6/ns-dxgi1_6-dxgi_output_desc1)).
If your rendered content is an HDR video, query its metadata to get the scene information, or run a realtime histogram analysis.

Use a known tonemapper, like ACES.

## Displays

Regular LCD displays can reach up to around 300 nits, and the overall backlight can lead to bleeding and lack of local contrast.

For good HDR you need local brightness control.
LCD displays can benefit from local dimming matrices. DHR LCD monitors can usually reach up to 1000 nits peak luminance.
LCD displays with quantum dots can display wide color gamuts.

OLED monitors allow each pixel to individually control its brightness, which is good for HDR and provides excellent black levels. Peak brightness is in the 600 nits.

## Unreal Engine

See [this](https://dev.epicgames.com/documentation/en-us/unreal-engine/high-dynamic-range-display-output-in-unreal-engine) Epic Games documentation.

Unreal Engine uses the ACES Viewing Transform.

Several CVar control HDR support :
- `r.AllowHDR` (0/1, default = 0), to enable HDR support. Can't be changed at runtime, only used at init time when creating SwapChain (set in DefaultEngine.ini)
- `r.HDR.EnableHDROutput` (0/1, default = 0), to enable HDR at runtime. Requires `r.AllowHDR` to be enabled. When toggling at runtime, the SwapChain is recreated with the appropriate HDR requested support.
- The `-hdr` and `-nodhr` command line arguments override `r.AllowHDR`
- `r.HDR.Display.ColorGamut` sets the color gamut of the display. Don't override, it is set automatically by HDRConfigureCVars using FPlatformMisc::ChooseHDRDeviceAndColorGamut. For instance, in editor sRGB (D65) is used, while Rec.2020 (D65) is chosen for packaged games.
- `r.HDR.Display.OutputDevice` specifies the format of the output encoding (SDR, Dolby, HDR10...). It is also set from the same function.

In C++, use HDRHelper.h IsHDREnabled() to check everything.

See FD3D12DynamicRHI::SetupDisplayHDRMetaData for the display HDR support testing (it uses IDXGIOutput6::GetDesc1 internally).

HDR is only supported in fullscreen exclusive mode (use the `fullscreen` command or ALT+ENTER). Borderless of windowed is not supported.

# Acronyms and definitions :

| Name | Definition                                                                                                 |
|------|------------------------------------------------------------------------------------------------------------|
| EOTF | Electro-Optical Transfer Function : video signal to output display linear light values                     |
| OETF | Opto-Electronic Transfer Function : scene light to video signal (camera)                                   |
| OOTF | Opto-Optical Transfer Function : scene light to displya (full pipeline), composition of OETF and then EOTF |

See : [this](https://en.wikipedia.org/wiki/Transfer_functions_in_imaging) recap for transfer functions in image and signal processing

https://blog.telestream.com/2022/11/transfer-functions-and-their-functions-in-high-dynamic-range-workflow/
https://en.wikipedia.org/wiki/Transfer_functions_in_imaging
https://pro.sony/ue_US/technology/s-log
https://blog.johnnovak.net/2016/09/21/what-every-coder-should-know-about-gamma/

https://learn.microsoft.com/en-us/windows/win32/wcs/windows-color-system
https://learn.microsoft.com/en-us/windows/win32/gdi/icm-enabled-bitmap-functions
https://learn.microsoft.com/en-us/windows-hardware/drivers/image/implementing-image-color-management
https://devblogs.microsoft.com/directx/auto-color-management/

https://learn.microsoft.com/en-us/windows/win32/wcs/display-calibration-mhc
https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range
https://github.com/microsoft/DirectXTK12/wiki/Using-HDR-rendering

https://github.com/microsoft/DirectX-Graphics-Samples/tree/master/Samples/Desktop/D3D12HDR

https://blogs.nvidia.com/blog/rtx-video-hdr-remix-studio-driver/

https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range#handling-dynamic-display-capabilities

https://developer.nvidia.com/hdr-gdc-2018

http://asawicki.info/news_1703_programming_hdr_monitor_support_in_direct3d

https://docs.godotengine.org/en/latest/tutorials/rendering/hdr_output.html

FreeSync and FreeSync HDR support : https://asawicki.info/news_1704_programming_freesync_2_support_in_direct3d.html

Very complete document on HDR, terminology and metadata : https://uhd-world-association.com/wp-content/uploads/2024/08/HDR-Video-Technology-Part1-MetadatandToneMapping.pdf

Part 2 : https://uhd-world-association.com/wp-content/uploads/2024/10/UWA-7-TUWA-005.2-2-2022-HDR-Video-Technology-Part-2-2-Application-Guide-Post-Production-20230906.pdf

Amazing presentation by Timothy Lottes on dynamic range : https://gdcvault.com/play/1023512/Advanced-Graphics-Techniques-Tutorial-Day

https://d29g4g2dyqv443.cloudfront.net/sites/default/files/akamai/gameworks/hdr/UHDColorForGames.pdf
^ Must read