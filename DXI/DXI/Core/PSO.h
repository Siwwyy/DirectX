#ifndef PSO_H_INCLUDED
#define PSO_H_INCLUDED

#include "pch.h"
#include "DXIHelpers.h"
#include "DXIMath.h"


template<typename Derived>
struct BasePipelineStateDesc
{
	ComPtr<ID3D12PipelineState>							PipelineState;
	ComPtr<ID3D12RootSignature>							RootSignature;

	// Creates the PSO into PipelineState, the work is done by Derived::SetupPSO
	HRESULT SetupPSO(ComPtr<DXDevice> Device) noexcept
	{
		return static_cast<Derived*>(this)->SetupPSO(Device);
	}

};

struct GraphicsPipelineStateDesc
{
	ComPtr<ID3D12PipelineState>								PipelineState;
	ComPtr<ID3D12RootSignature>								RootSignature;
	ComPtr<ID3DBlob>										VertexShaderBlob;
	ComPtr<ID3DBlob>										PixelShaderBlob;
	std::vector<D3D12_INPUT_ELEMENT_DESC>					InputLayout;
	D3D12_RASTERIZER_DESC									RasterizerState			= CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	D3D12_BLEND_DESC										BlendState				= CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	D3D12_DEPTH_STENCIL_DESC								DepthStencilState		= CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	std::vector<DXGI_FORMAT>								RenderTargetFormats;
	DXGI_FORMAT												DepthStencilFormat		= DXGI_FORMAT_UNKNOWN;
	DXGI_SAMPLE_DESC										SampleDesc;
	D3D12_PRIMITIVE_TOPOLOGY_TYPE							PrimitiveTopologyType	= D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

	HRESULT SetupPSO(ComPtr<DXDevice> Device) noexcept
	{
		HRESULT Hr = S_OK;
		using namespace Helpers;

		// NOTE | An empty input layout is valid, a fullscreen pass builds its vertices out of SV_VertexID
		// NOTE | A missing pixel shader and no render targets are valid too, a depth only pass has neither
		DXASSERT(RootSignature, "Root signature must be set before creating the PSO.");
		DXASSERT(VertexShaderBlob, "Vertex shader blob must be set before creating the PSO.");
		DXASSERT(PixelShaderBlob || DepthStencilFormat != DXGI_FORMAT_UNKNOWN, "A PSO without a pixel shader must at least write depth.");

		D3D12_GRAPHICS_PIPELINE_STATE_DESC PsoDesc = {};
		PsoDesc.InputLayout = { InputLayout.data(), static_cast<UINT>(InputLayout.size()) };
		PsoDesc.pRootSignature = RootSignature.Get();
		PsoDesc.VS = CD3DX12_SHADER_BYTECODE(VertexShaderBlob.Get());
		// A depth only pass has no pixel shader at all, leave the bytecode empty for it
		PsoDesc.PS = PixelShaderBlob ? CD3DX12_SHADER_BYTECODE(PixelShaderBlob.Get()) : D3D12_SHADER_BYTECODE{};
		PsoDesc.RasterizerState = RasterizerState;
		PsoDesc.BlendState = BlendState;
		PsoDesc.DepthStencilState = DepthStencilState;
		PsoDesc.DSVFormat = DepthStencilFormat;
		PsoDesc.SampleMask = UINT_MAX;
		PsoDesc.SampleDesc = SampleDesc;
		PsoDesc.PrimitiveTopologyType = PrimitiveTopologyType;
		PsoDesc.NumRenderTargets = RenderTargetFormats.size();

		for(size_t TargetIdx = 0; TargetIdx < RenderTargetFormats.size(); ++TargetIdx)
		{
			PsoDesc.RTVFormats[TargetIdx] = RenderTargetFormats[TargetIdx];
		}

		ThrowIfFailed(Device->CreateGraphicsPipelineState(&PsoDesc, IID_PPV_ARGS(&PipelineState)));

		return Hr;
	}
};

struct ComputePipelineStateDesc
{
	ComPtr<ID3D12PipelineState>								PipelineState;
	ComPtr<ID3D12RootSignature>								RootSignature;

	ComPtr<ID3DBlob>										ComputeShaderBlob;

	HRESULT SetupPSO(ComPtr<DXDevice> Device) noexcept
	{
		HRESULT Hr = S_OK;
		using namespace Helpers;

		DXASSERT(RootSignature, "Root signature must be set before creating the PSO.");
		DXASSERT(ComputeShaderBlob, "Compute shader blob must be set before creating the PSO.");

		// Empty PSO
		ComPtr<ID3D12PipelineState> PipelineState;

		D3D12_COMPUTE_PIPELINE_STATE_DESC PsoDesc = {};
		PsoDesc.pRootSignature = RootSignature.Get();
		PsoDesc.CS = CD3DX12_SHADER_BYTECODE(ComputeShaderBlob.Get());
		PsoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		PsoDesc.NodeMask = 0;
		PsoDesc.CachedPSO = {};

		ThrowIfFailed(Device->CreateComputePipelineState(&PsoDesc, IID_PPV_ARGS(&PipelineState)));

		return Hr;
	}
};

using GraphicsPSO	= GraphicsPipelineStateDesc;
using ComputePSO	= ComputePipelineStateDesc;

#endif /* PSO_H_INCLUDED */
