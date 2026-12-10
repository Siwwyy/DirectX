//Copyright, Damian Andrysiak 2026, All Rights Reserved.

#ifndef D3D12_BASEPASS_H_INCLUDED
#define D3D12_BASEPASS_H_INCLUDED

#include "PassBase.h"

// What the base pass writes into the albedo target instead of the surface colour.
// Values come from the BASE_PASS_DEBUG_* defines of shaders/SharedTypes.h, so the root
// constant this is cast into cannot mean something different in the shader.
//
// Derivatives come from ddx/ddy, which compare a value against its neighbour inside the
// 2x2 pixel quad the GPU always shades together. They are how the hardware knows how fast
// a value changes across the screen, which is what mip selection is built on.
enum class BasePassDebugMode : UINT
{
	Off					= BASE_PASS_DEBUG_OFF,					// Normal rendering
	UVDensity			= BASE_PASS_DEBUG_UV_DENSITY,			// Magnitude of both UV derivatives, texture packed per pixel
	UVDerivativeDdx		= BASE_PASS_DEBUG_UV_DDX,				// Raw signed ddx(UV), u in red and v in green
	UVDerivativeDdy		= BASE_PASS_DEBUG_UV_DDY,				// Raw signed ddy(UV), u in red and v in green
	MipLevel			= BASE_PASS_DEBUG_MIP_LEVEL,			// Texel density, the mip the hardware would pick from it
	MipColors			= BASE_PASS_DEBUG_MIP_COLORS,			// The mip the sampler picks from the albedo, one colour per mip
	WorldDerivatives	= BASE_PASS_DEBUG_WORLD_DERIVATIVES,	// How fast the world position moves per pixel
	NormalLength		= BASE_PASS_DEBUG_NORMAL_LENGTH,		// How far the interpolated normal drifts off unit length
	Velocity			= BASE_PASS_DEBUG_VELOCITY,				// The velocity target, amplified enough to be visible

	Count				= BASE_PASS_DEBUG_COUNT
};

// Root constants, like the other passes: a debug mode, a bias, a limit and the UV tiling of the
// draw, 6 of the 64 DWORDs a root signature gets.
constexpr UINT BasePassConstantCount = sizeof(BasePassConstants) / sizeof(UINT32);

// Where the UV tiling sits among them, in DWORDs. It is the one value that changes per draw, so
// it is written alone, with the object's CBV, instead of resending the whole struct.
constexpr UINT BasePassUVTilingOffset = static_cast<UINT>(offsetof(BasePassConstants, UVTiling) / sizeof(UINT32));
constexpr UINT BasePassUVTilingCount = 2;

// Which mip every material texture is sampled from, picked in the panel. The shader adds the
// bias to the LOD the hardware would choose and then keeps it inside the limit, so the limit
// always wins over the bias. Both apply to all six material slots, each judged by its own size.
struct MipSettings
{
	float Bias			= 0.0f;	// Mips added to the LOD, 0 leaves the hardware choice alone
	UINT  MinResolution	= 0;	// Smallest texels on the shorter side a mip may have, 0 for no limit

	static constexpr float	MIN_BIAS	= -4.0f;
	static constexpr float	MAX_BIAS	= 4.0f;
};

class BasePass : public PassBase
{
	DISABLE_COPY(BasePass)

public:

	BasePass();
	~BasePass() = default;

	/**
	 * Initialize the pipeline state object (PSO) for the base pass
	 */
	HRESULT Init(DXDevice* Device, DXGraphicsCommandList* CommandList) noexcept override;

	void RenderPrimitive(DXGraphicsCommandList * const CommandList, const Primitive& Primitive) noexcept override;
	void RenderFullScreen(DXGraphicsCommandList * const CommandList) noexcept override;

	// Same shaders and root signature as the regular pipeline, only with culling off.
	// Both variants exist up front because the cull mode is baked into the PSO.
	_NODISCARD FORCEINLINE DXPipelineState* GetTwoSidedPipelineState() const noexcept
	{
		return TwoSidedPSO.PipelineState.Get();
	}

	// Pipeline a material should be drawn with
	_NODISCARD DXPipelineState* GetPipelineStateFor(const bool bTwoSided) const noexcept
	{
		return bTwoSided ? GetTwoSidedPipelineState() : GetPipelineState();
	}

	// Root parameter indices, the caller binds them before RenderPrimitive
	// Assigned by the builder in Init rather than written out here, so they cannot
	// disagree with the order the root signature was actually assembled in.
	UINT PrimitiveCBVIdx	= 0;	// b0 | Per object
	UINT MaterialTableIdx	= 0;	// Descriptor table covering every material slot
	UINT ViewIdx			= 0;	// b1 | BasePassConstants, set as root constants

private:

	// Culling disabled, for materials that keep their back faces
	GraphicsPSO		TwoSidedPSO;
};

#endif // D3D12_BASEPASS_H_INCLUDED
