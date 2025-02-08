#include <graphics/GraphicsDeviceFeature.h>

void Earendil::Graphics::GraphicsDeviceFeatures::Reset()
{
	HardwareNodeCount.Reset();
	SupportsDoubleFloat.Reset();
	SupportsOutputMergerLogicOp.Reset();
	MinimumSupportedShaderPrecision.Reset();
	SupportsShaderStencilRefAccess.Reset();
	SupportsShaderTypedUAVLoad.Reset();
}