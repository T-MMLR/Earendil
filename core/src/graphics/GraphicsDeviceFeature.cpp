#include <graphics/GraphicsDeviceFeature.h>

using namespace Earendil::Graphics;

void GraphicsDeviceFeatures::Reset()
{
	HardwareNodeCount.Reset();
	SupportsDoubleFloat.Reset();
	SupportsOutputMergerLogicOp.Reset();
	MinimumSupportedShaderPrecision.Reset();
	SupportsShaderStencilRefAccess.Reset();
	SupportsShaderTypedUAVLoad.Reset();
	IsUMA.Reset();
	MaxSwapChainBufferCount.Reset();
}