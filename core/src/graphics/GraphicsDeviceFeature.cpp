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
	SupportsRasterizerOrderedViews.Reset();
	IsUMA.Reset();
	MaxSwapChainBufferCount.Reset();
	SupportsMultisampling.Reset();
}

bool Earendil::Graphics::GraphicsDeviceFeatures::IsCompatibleWith(const GraphicsDeviceFeatures& Requirements) const
{
#define CHECK_COMPATIBILITY(FeatureVariable) \
	if (!FeatureVariable.IsCompatibleWith(Requirements.FeatureVariable)) return false;
	
	CHECK_COMPATIBILITY(HardwareNodeCount)
	CHECK_COMPATIBILITY(SupportsDoubleFloat)
	CHECK_COMPATIBILITY(SupportsOutputMergerLogicOp)
	CHECK_COMPATIBILITY(MinimumSupportedShaderPrecision)
	CHECK_COMPATIBILITY(SupportsShaderStencilRefAccess)
	CHECK_COMPATIBILITY(SupportsShaderTypedUAVLoad)
	CHECK_COMPATIBILITY(SupportsRasterizerOrderedViews)
	CHECK_COMPATIBILITY(IsUMA)
	CHECK_COMPATIBILITY(MaxSwapChainBufferCount)
	CHECK_COMPATIBILITY(SupportsMultisampling)

#undef CHECK_COMPATIBILIY
	return true;
}
