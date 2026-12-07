#include "Plane.h"


static const VertexPositionUV VertexList[] =
{
	{ -0.5f,  0.5f, 0.5f , 0.0f, 0.0f }, // top left
	{ 0.5f , -0.5f, 0.5f , 1.0f, 1.0f }, // bottom right
	{ -0.5f, -0.5f, 0.5f , 0.0f, 1.0f }, // bottom left
	{  0.5f,  0.5f, 0.5f , 1.0f, 0.0f }  // top right
};

static constexpr DWORD IndicesList[] =
{
	0, 1, 2,
	0, 3, 1
	// Its order is because its clock-wise when using Triangle List topology
	// See: https://learn.microsoft.com/en-us/windows/win32/direct3d11/d3d10-graphics-programming-guide-primitive-topologies
};

using TypeOfVertex = VertexPositionUVNormalTangentBitangent;
static const auto TexNormalVertexList           = ComputeFaceNormalTangent<VertexPositionUV, TypeOfVertex>(VertexList, IndicesList);
static constexpr const UINT VertexBufferSize    = sizeof(TexNormalVertexList);
static constexpr UINT IndexBufferSize           = sizeof(IndicesList);
static constexpr UINT PlaneNumIndices           = IndexBufferSize / sizeof(TypeOfIndice);

Plane::Plane()
    : Primitive()
{ }

Plane::Plane(std::wstring Name)
    : Primitive(Name)
{ }

HRESULT Plane::Init(DXDevice* Device, DXGraphicsCommandList * CommandList)
{
    using Helpers::ThrowIfFailed;
    HRESULT Hr = Primitive::Init(Device, CommandList);

    SetNumIndices(PlaneNumIndices);

    VertexFactory.Init(Device, CommandList, VertexInitData<TypeOfVertex>::CreateVertexInitData(TexNormalVertexList, IndicesList, PlaneNumIndices));

    return Hr;
}
