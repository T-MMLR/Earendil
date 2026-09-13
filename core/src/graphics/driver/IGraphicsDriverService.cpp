#include <graphics/driver/IGraphicsDriverService.h>

using namespace Earendil::Graphics;

bool IGraphicsDriverService::IsContextCompatible(ContextCompatibilityType Context) const
{
	return IsContextCompatible_Internal(Context);
}
