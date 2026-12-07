
//Copyright, Damian Andrysiak 2023, All Rights Reserved.

#include "DXIHelpers.h"

using Helpers::ThrowIfFailed;
using Helpers::RootParamHelper;
using Helpers::CommandListDesc;

/***************************
 ****** HELPER STRUCTS *****
 ***************************/

Helpers::VERTEX_HELPER::VERTEX_HELPER(DXDevice * Device, const UINT VertexBufferSize, D3D12_HEAP_PROPERTIES HEAP_PROPERTY, D3D12_RESOURCE_STATES RESOURCE_STATE, LPCWSTR Name)
{
	const auto VertexBufferDesc = CD3DX12_RESOURCE_DESC::Buffer(VertexBufferSize); // TODO CALCULATE ALIGNMENT TO 64KB?? No, for placed resources, committed resources creates implicit heap
	ThrowIfFailed(Device->CreateCommittedResource(
		&HEAP_PROPERTY,
		D3D12_HEAP_FLAG_NONE,								// no flags | TODO MAKE FLAGS IN FUTURE
		&VertexBufferDesc,
		RESOURCE_STATE,										// initial state, chosen by the caller. Data is copied in from an upload heap afterwards
		nullptr,											// optimized clear value must be null for this type of resource. used for render targets and depth/stencil buffers
		IID_PPV_ARGS(&VertexBuffer)));
	NAME_D3D12_OBJECT(VertexBuffer, Name);
	
}

D3D12_VERTEX_BUFFER_VIEW Helpers::VERTEX_HELPER::CreateView(const UINT StrideInBytes, const UINT SizeInBytes)
{
	if (!VertexBuffer)
	{
		DXASSERT(false, "VertexBuffer can not be empty");
		return D3D12_VERTEX_BUFFER_VIEW();
	}
	D3D12_VERTEX_BUFFER_VIEW VertexBufferView;
	ZeroMemory(&VertexBufferView, sizeof(VertexBufferView));
	VertexBufferView.BufferLocation = VertexBuffer->GetGPUVirtualAddress();
	VertexBufferView.StrideInBytes	= StrideInBytes;
	VertexBufferView.SizeInBytes	= SizeInBytes;
	return VertexBufferView;
}

Helpers::INDEX_HELPER::INDEX_HELPER(DXDevice * Device, const UINT IndexBufferSize, D3D12_HEAP_PROPERTIES HEAP_PROPERTY, D3D12_RESOURCE_STATES RESOURCE_STATE, LPCWSTR Name)
{
	const auto IndexBufferDesc = CD3DX12_RESOURCE_DESC::Buffer(IndexBufferSize);
	ThrowIfFailed(Device->CreateCommittedResource(
		&HEAP_PROPERTY,
		D3D12_HEAP_FLAG_NONE,
		&IndexBufferDesc,
		RESOURCE_STATE,
		nullptr,
		IID_PPV_ARGS(&IndexBuffer)));
	NAME_D3D12_OBJECT(IndexBuffer, Name);
}

D3D12_INDEX_BUFFER_VIEW Helpers::INDEX_HELPER::CreateView(const UINT SizeInBytes, DXGI_FORMAT IndexFormat)
{
	if (!IndexBuffer)
	{
		DXASSERT(false, "IndexBuffer can not be empty");
		return D3D12_INDEX_BUFFER_VIEW();
	}
	D3D12_INDEX_BUFFER_VIEW IndexBufferView;
	ZeroMemory(&IndexBufferView, sizeof(IndexBufferView));
	IndexBufferView.BufferLocation	= IndexBuffer->GetGPUVirtualAddress();
	IndexBufferView.Format			= IndexFormat;
	IndexBufferView.SizeInBytes		= SizeInBytes;
	return IndexBufferView;
}


/***************************
 ******** FUNCTIONS ********
 ***************************/

ComPtr<IDXGIAdapter1> Helpers::GetAdapter(ComPtr<IDXGIFactory1> pFactory, D3D_FEATURE_LEVEL DeviceFeatureLevel, bool UseWarpAdapter,
	bool RequestHighPerformanceAdapter)
{
	if (UseWarpAdapter)
	{
		ComPtr<IDXGIAdapter1> WarpAdapter;
		ComPtr<IDXGIFactory4> TempFactory4;
		ThrowIfFailed(TempFactory4.As(&pFactory)); //check if conversion to other Interface is correct
		ThrowIfFailed(TempFactory4->EnumWarpAdapter(IID_PPV_ARGS(&WarpAdapter)));
		return WarpAdapter;
	}

	ComPtr<IDXGIAdapter1> Adapter;
	ComPtr<IDXGIFactory6> Factory6;
	//Look for gpu based on RequestHighPerformanceAdapter preferences
	if (SUCCEEDED(pFactory->QueryInterface(IID_PPV_ARGS(&Factory6))))
	{
		for (
			UINT AdapterIndex = 0;
			SUCCEEDED(Factory6->EnumAdapterByGpuPreference(
				AdapterIndex,
				RequestHighPerformanceAdapter == true ? DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE : DXGI_GPU_PREFERENCE_UNSPECIFIED,
				IID_PPV_ARGS(&Adapter)));
			++AdapterIndex)
		{
			DXGI_ADAPTER_DESC1 Desc;
			Adapter->GetDesc1(&Desc);

			if (Desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
			{
				// Don't select the Basic Render Driver adapter.
				// If you want a software adapter, please specify UseWarpAdapter to true
				continue;
			}

			// Check to see whether the adapter supports Direct3D 12, but don't create the
			// actual device yet.
			if (SUCCEEDED(D3D12CreateDevice(Adapter.Get(), DeviceFeatureLevel, __uuidof(ID3D12Device), nullptr)))
			{
				//it might raise exceptions! but it is ok, as nullptr is provided to D3D12CreateDevice!
				break;
			}
		}
	}

	//if we can not find adapter by its performance, look for first correct device
	if (!Adapter.Get())
	{
		for (UINT AdapterIndex = 0; SUCCEEDED(pFactory->EnumAdapters1(AdapterIndex, &Adapter)); ++AdapterIndex)
		{
			DXGI_ADAPTER_DESC1 Desc;
			Adapter->GetDesc1(&Desc);

			if (Desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
			{
				continue;
			}

			if (SUCCEEDED(D3D12CreateDevice(Adapter.Get(), DeviceFeatureLevel, __uuidof(ID3D12Device), nullptr)))
			{
				break;
			}
		}
	}

	return Adapter;
}

DXGraphicsCommandList* Helpers::CreateGraphicsCommandList(
	DXDevice* const Device,
	CommandListDesc CommandListDesc,
	DXCommandAllocator * CommandAllocator,
	DXPipelineState * PipelineState)
{
	DXGraphicsCommandList * CommandList = nullptr;

	ThrowIfFailed(Device->CreateCommandList(CommandListDesc.NodeMask, CommandListDesc.Type, CommandAllocator, PipelineState, IID_PPV_ARGS(&CommandList)));

	return CommandList;
}

DXGraphicsCommandList1* Helpers::CreateGraphicsCommandList1(
	DXDevice* const Device,
	CommandListDesc CommandListDesc)
{
	DXGraphicsCommandList1 * CommandList1 = nullptr;
	DXDevice4* Device4 = nullptr;	//Use Device4 to create a command list with closed state

	Device->QueryInterface(IID_PPV_ARGS(&Device4));
	ThrowIfFailed(Device4->CreateCommandList1(CommandListDesc.NodeMask, CommandListDesc.Type, CommandListDesc.Flags, IID_PPV_ARGS(&CommandList1)));

	return CommandList1;
}

DXCommandQueue * Helpers::CreateCommandQueue(DXDevice * const Device, D3D12_COMMAND_QUEUE_DESC CommandQueueDesc)
{
	DXCommandQueue * CommandQueue = nullptr;
	ThrowIfFailed(Device->CreateCommandQueue(&CommandQueueDesc, IID_PPV_ARGS(&CommandQueue)));
	return CommandQueue;
}

D3D12_ROOT_CONSTANTS Helpers::CreateRootConstant(UINT RegisterSpace, UINT ShaderRegister, UINT Num32BitValues)
{
	D3D12_ROOT_CONSTANTS Temp = {};
	Temp.RegisterSpace = RegisterSpace;
	Temp.ShaderRegister = ShaderRegister;
	Temp.Num32BitValues = Num32BitValues;
	return Temp; //RVO, no move needed (Probably)
}

D3D12_ROOT_DESCRIPTOR Helpers::CreateRootDescriptor(UINT RegisterSpace, UINT ShaderRegister)
{
	D3D12_ROOT_DESCRIPTOR Temp = {};
	Temp.RegisterSpace = RegisterSpace;
	Temp.ShaderRegister = ShaderRegister;
	return Temp;
}

D3D12_DESCRIPTOR_RANGE Helpers::CreateDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE RangeType, UINT NumDescriptors, UINT BaseShaderRegister, UINT RegisterSpace, UINT OffsetInDescriptorsFromTableStart)
{
	D3D12_DESCRIPTOR_RANGE DescriptorRange				= {};
	DescriptorRange.RangeType							= RangeType;
	DescriptorRange.NumDescriptors						= NumDescriptors;
	DescriptorRange.BaseShaderRegister					= BaseShaderRegister;
	DescriptorRange.RegisterSpace						= RegisterSpace;
	DescriptorRange.OffsetInDescriptorsFromTableStart	= OffsetInDescriptorsFromTableStart;
	return DescriptorRange;
}

D3D12_ROOT_DESCRIPTOR_TABLE Helpers::CreateRootDescriptorTable(UINT NumDescriptorRanges, const D3D12_DESCRIPTOR_RANGE * DescriptorRange)
{
	D3D12_ROOT_DESCRIPTOR_TABLE Temp	= {};
	Temp.NumDescriptorRanges			= NumDescriptorRanges;
	Temp.pDescriptorRanges				= DescriptorRange;
	return Temp;
}

std::vector<D3D12_ROOT_PARAMETER> Helpers::CreateRootParameters(std::initializer_list<RootParamHelper> Params)
{
	std::vector<D3D12_ROOT_PARAMETER> Temp;
	for (const Helpers::RootParamHelper& Param : Params)
	{
		Temp.emplace_back(Param.CreateRootParameter());
	}
	return Temp;
}
