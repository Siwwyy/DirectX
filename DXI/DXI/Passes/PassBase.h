//Copyright, Damian Andrysiak 2026, All Rights Reserved.

#ifndef D3D12_PASSBASE_H_INCLUDED
#define D3D12_PASSBASE_H_INCLUDED

#include "pch.h"
#include "DXIShaderCompiler.h"
#include "ShaderRegisters.h"
#include "SharedTypes.h"
#include "RootSignatureBuilder.h"
#include "Primitive.h"
#include "PSO.h"


class PassBase
{
	DISABLE_COPY(PassBase)

public:

	PassBase() = default;
	virtual ~PassBase() = default;

	virtual HRESULT Init(DXDevice* Device, DXGraphicsCommandList* CommandList) noexcept = 0; // make this class abstract

	virtual void RenderPrimitive(DXGraphicsCommandList * const CommandList, const Primitive& Primitive) noexcept = 0;
	virtual void RenderFullScreen(DXGraphicsCommandList * const CommandList) noexcept = 0;

	// Pipeline of the pass, the caller binds these before feeding it any work
	_NODISCARD FORCEINLINE DXPipelineState* GetPipelineState() const noexcept
	{
		return PSO.PipelineState.Get();
	}
	_NODISCARD FORCEINLINE ID3D12RootSignature* GetRootSignature() const noexcept
	{
		return PSO.RootSignature.Get();
	}


protected:

	GraphicsPSO		PSO;
};


#endif // D3D12_PASSBASE_H_INCLUDED
