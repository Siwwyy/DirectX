#include "Cube.h"

static VertexPositionUV VertexList[] =
{
    // front face
    { -0.5f,  0.5f, -0.5f, 0.0f, 0.0f },
    {  0.5f, -0.5f, -0.5f, 1.0f, 1.0f },
    { -0.5f, -0.5f, -0.5f, 0.0f, 1.0f },
    {  0.5f,  0.5f, -0.5f, 1.0f, 0.0f },

    // right side face
    {  0.5f, -0.5f, -0.5f, 0.0f, 1.0f },
    {  0.5f,  0.5f,  0.5f, 1.0f, 0.0f },
    {  0.5f, -0.5f,  0.5f, 1.0f, 1.0f },
    {  0.5f,  0.5f, -0.5f, 0.0f, 0.0f },

    // left side face
    { -0.5f,  0.5f,  0.5f, 0.0f, 0.0f },
    { -0.5f, -0.5f, -0.5f, 1.0f, 1.0f },
    { -0.5f, -0.5f,  0.5f, 0.0f, 1.0f },
    { -0.5f,  0.5f, -0.5f, 1.0f, 0.0f },

    // back face
    {  0.5f,  0.5f,  0.5f, 0.0f, 0.0f },
    { -0.5f, -0.5f,  0.5f, 1.0f, 1.0f },
    {  0.5f, -0.5f,  0.5f, 0.0f, 1.0f },
    { -0.5f,  0.5f,  0.5f, 1.0f, 0.0f },

    // top face
    { -0.5f,  0.5f, -0.5f, 0.0f, 1.0f },
    {  0.5f,  0.5f,  0.5f, 1.0f, 0.0f },
    {  0.5f,  0.5f, -0.5f, 1.0f, 1.0f },
    { -0.5f,  0.5f,  0.5f, 0.0f, 0.0f },

    // bottom face
    {  0.5f, -0.5f,  0.5f, 0.0f, 0.0f },
    { -0.5f, -0.5f, -0.5f, 1.0f, 1.0f },
    {  0.5f, -0.5f, -0.5f, 0.0f, 1.0f },
    { -0.5f, -0.5f,  0.5f, 1.0f, 0.0f },
};


// two triangles per face
static TypeOfIndice IndicesList[] =
{
    // front face
    0, 1, 2,
    0, 3, 1,

    // right face
    4, 5, 6,
    4, 7, 5,

    // left face
    8, 9, 10,
    8, 11, 9,

    // back face
    12, 13, 14,
    12, 15, 13,

    // top face
    16, 17, 18,
    16, 19, 17,

    // bottom face
    20, 21, 22,
    20, 23, 21,
};

using TypeOfVertex = VertexPositionUVNormalTangentBitangent;
static const auto TexNormalVertexList   = ComputeFaceNormalTangent<VertexPositionUV, TypeOfVertex>(VertexList, IndicesList);
static constexpr UINT VertexBufferSize  = sizeof(TexNormalVertexList);
static constexpr UINT IndexBufferSize   = sizeof(IndicesList);
static constexpr UINT CubeNumIndices    = IndexBufferSize / sizeof(TypeOfIndice);
Cube::Cube()
    : Primitive()
{ }

Cube::Cube(std::wstring Name)
    : Primitive(Name)
{ }

HRESULT Cube::Init(DXDevice * Device, DXGraphicsCommandList* CommandList)
{
    using Helpers::ThrowIfFailed;
    HRESULT Hr = Primitive::Init(Device, CommandList);

    SetNumIndices(CubeNumIndices);

    VertexFactory.Init(Device, CommandList, VertexInitData<TypeOfVertex>::CreateVertexInitData(TexNormalVertexList, IndicesList, CubeNumIndices));

    return Hr;
}
