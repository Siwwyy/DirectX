//Copyright, Damian Andrysiak 2023, All Rights Reserved.

#ifndef DXI_MATH_H_INCLUDED
#define DXI_MATH_H_INCLUDED

#include "pch.h"
#include "SharedTypes.h"
#include "DXIHelpers.h"
#include <array> // for fixed-size array helpers

struct Vertex1
{
	constexpr Vertex1(float X, float Y, float Z, float R, float G, float B, float A)
		: Position(X, Y, Z)
		, Color(R, G, B, A) {}

	DirectX::XMFLOAT3 Position;
	DirectX::XMFLOAT4 Color;
};

struct TexVertex
{
	constexpr TexVertex(float X, float Y, float Z, float U, float V)
		: Position(X, Y, Z)
		, UV(U,V) {}

	DirectX::XMFLOAT3 Position;
	DirectX::XMFLOAT2 UV;
};

struct TexNormalVertex
{
	TexNormalVertex() = default;
	~TexNormalVertex() = default;
	constexpr TexNormalVertex(float X, float Y, float Z, float U, float V, float X1, float Y1, float Z1)
		: Position(X, Y, Z)
		, UV(U, V) 
		, Normal(X1, Y1, Z1)
	{
	}

	DirectX::XMFLOAT3 Position;
	DirectX::XMFLOAT2 UV;
	DirectX::XMFLOAT3 Normal;
};

// Convert an N-element C-style array of TexVertex to an N-element std::array of TexNormalVertex.
// The function preserves element count at compile-time (N).
// Function calculates Face Normals for each triangle.
template<size_t N, size_t M>
std::array<TexNormalVertex, N> CreateFaceNormal123(const TexVertex (&TexVertexArray)[N], const DWORD (&IndicesList)[M])
{
	constexpr size_t NumVertices			= N;
	constexpr size_t NumVerticesPerTriangle = 3;
	constexpr size_t NumTriangles			= M / NumVerticesPerTriangle; // Assuming each triangle is defined by 3 indices
	std::array<TexNormalVertex, N> Result{};

	for(size_t TriIdx = 0; TriIdx < NumTriangles; ++TriIdx)
	{
		const DWORD IdxX0			= IndicesList[TriIdx * NumVerticesPerTriangle + 0];
		const DWORD IdxX1			= IndicesList[TriIdx * NumVerticesPerTriangle + 1];
		const DWORD IdxX2			= IndicesList[TriIdx * NumVerticesPerTriangle + 2];
		const TexVertex& Vertex0	= TexVertexArray[IdxX0];
		const TexVertex& Vertex1	= TexVertexArray[IdxX1];
		const TexVertex& Vertex2	= TexVertexArray[IdxX2];
		const DirectX::XMVECTOR VertexPos0 = DirectX::XMVectorSet(Vertex0.Position.x, Vertex0.Position.y, Vertex0.Position.z, 0.0f);
		const DirectX::XMVECTOR VertexPos1 = DirectX::XMVectorSet(Vertex1.Position.x, Vertex1.Position.y, Vertex1.Position.z, 0.0f);
		const DirectX::XMVECTOR VertexPos2 = DirectX::XMVectorSet(Vertex2.Position.x, Vertex2.Position.y, Vertex2.Position.z, 0.0f);

		// Calculate normal using cross product of two edges of the triangle (assuming vertices are defined in a consistent winding order) see per Primitive Vertex List and Indices List
		// see https://www.scratchapixel.com/lessons/3d-basic-rendering/introduction-to-shading/shading-normals.html
		const DirectX::XMVECTOR Edge1	= DirectX::XMVectorSubtract(VertexPos1, VertexPos0);
		const DirectX::XMVECTOR Edge2	= DirectX::XMVectorSubtract(VertexPos2, VertexPos0);
		const DirectX::XMVECTOR Normal	= DirectX::XMVector3Normalize(DirectX::XMVector3Cross(Edge1, Edge2));

#if 1
		//DXLOG("Triangle %zu: Normal = (%f, %f, %f)", i, XMVectorGetX(Normal), XMVectorGetY(Normal), XMVectorGetZ(Normal))
#endif 

		// SANITY CHECKS
		XMVECTOR Epsilon	= XMVectorSplatEpsilon();
		XMVECTOR ZeroVector = XMVectorZero();

		bool IsNormalNearZero = XMVector3NearEqual(Normal, ZeroVector, Epsilon);
		DXASSERT(!IsNormalNearZero, "Normal vector can not be zero vector");

		XMVECTOR UnitVector		= XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);
		bool IsNormalUnitLength = XMVector3NearEqual(XMVector3Length(Normal), XMVector3Length(UnitVector), Epsilon);
		DXASSERT(IsNormalUnitLength, "Normal vector should be unit length vector");

		Result[IdxX0] = TexNormalVertex(Vertex0.Position.x, Vertex0.Position.y, Vertex0.Position.z,
									 Vertex0.UV.x, Vertex0.UV.y,
									XMVectorGetX(Normal), XMVectorGetY(Normal), XMVectorGetZ(Normal));
		Result[IdxX1] = TexNormalVertex(Vertex1.Position.x, Vertex1.Position.y, Vertex1.Position.z,
									 Vertex1.UV.x, Vertex1.UV.y,
									 XMVectorGetX(Normal), XMVectorGetY(Normal), XMVectorGetZ(Normal));
		Result[IdxX2] = TexNormalVertex(Vertex2.Position.x, Vertex2.Position.y, Vertex2.Position.z,
									 Vertex2.UV.x, Vertex2.UV.y,
									 XMVectorGetX(Normal), XMVectorGetY(Normal), XMVectorGetZ(Normal));
	}
	return Result;
}

// Structs live in shaders/SharedTypes.h, only the sizes are here. Size is how much to copy,
// Stride is how far apart two views may sit. Not interchangeable
constexpr auto PrimitiveConstantBufferSize		= sizeof(PrimitiveConstantBuffer);
constexpr auto PrimitiveCbvStride				= AlignConstantBufferSize(PrimitiveConstantBufferSize);

constexpr auto CameraConstantBufferSize			= sizeof(CameraConstantBuffer);
constexpr auto CameraCbvStride					= AlignConstantBufferSize(CameraConstantBufferSize);

// Pad in SharedTypes.h when one of these fires, with scalars rather than an array
static_assert((PrimitiveConstantBufferSize % 16) == 0, "PrimitiveConstantBuffer needs a size divisible by 16");
static_assert((CameraConstantBufferSize % 16) == 0,    "CameraConstantBuffer needs a size divisible by 16");

struct alignas(256) CameraMatrices
{
	DirectX::XMFLOAT4X4 ProjMat;
	DirectX::XMFLOAT4X4 ViewMat;
	DirectX::XMFLOAT4X4 PrevViewProjMat;	// View * Proj as of the previous frame | velocity, per camera

	DirectX::XMFLOAT4	Position;
	DirectX::XMFLOAT4	Direction; 			// N | Direction of the camera.
	DirectX::XMFLOAT4	Up;					// V | Up direction of the camera, typically < 0.0f, 1.0f, 0.0f >.
	DirectX::XMFLOAT4	Right;				// U | Right vector of camera
};

static_assert((sizeof(CameraMatrices) % 256) == 0, "CameraMatrices size must be aligned to 256-bytes boudary");
constexpr auto CameraMatricesSize		= sizeof(CameraMatrices);
constexpr auto CameraMatricesAlignment	= alignof(CameraMatrices);

struct alignas(256) ObjectMatrices
{
	ObjectMatrices();
	ObjectMatrices(const DirectX::XMFLOAT3 InitRot,
				   const DirectX::XMFLOAT3 InitPosition,
				   const DirectX::XMFLOAT3 InitScale);
	~ObjectMatrices() = default;

	DirectX::XMFLOAT4	RotVec;
	DirectX::XMFLOAT4	ScaleVec;
	DirectX::XMFLOAT4	PositionVec;
	DirectX::XMFLOAT4X4 ScaleRotMat;						// transformation matrix scale+rot
	DirectX::XMFLOAT4X4 WorldMat;							// transformation matrix scale+rot+translation
	DirectX::XMFLOAT4X4 PrevWorldMat;						// previous transformation matrix scale+rot+translation
	
	// Init Function | Translation and rotation are added to whatever is already there,
	// scale replaces it. Handy for setting a scene up from the identity.
	void SetTransform(const XMFLOAT3 TranslateTransform	= DX_IDENTITY_TRANSLATE3,
					const XMFLOAT3 RotateTransform		= DX_IDENTITY_ROTATE3,
					const XMFLOAT3 ScaleTransform		= DX_IDENTITY_SCALE3) noexcept;

	// Where it should end up, nothing is added. Rotation in degrees. For whoever knows the
	// answer rather than the step: a widget that holds the value, a gizmo that dragged it there.
	void SetAbsoluteTransform(const XMFLOAT3 Position,
							const XMFLOAT3 RotationDegrees,
							const XMFLOAT3 Scale) noexcept;
};

/**
 * Rotation matrix of Euler angles in degrees, the product the object's own matrices are built
 * from: X, then Y, then Z, about the world axes. Row vector convention like the rest of the
 * engine, so a vector is turned by multiplying it from the left.
 */
_NODISCARD DirectX::XMMATRIX RotationFromEulerDegrees(const DirectX::XMFLOAT3& Degrees);

/**
 * The Euler angles RotationFromEulerDegrees turns into this rotation. The way back, for when
 * a rotation was composed as a matrix and has to be stored as the three numbers.
 *
 * Several angle triples describe one rotation, this returns the one with Y in -90 to 90. At
 * exactly +-90 degrees X and Z turn the same axis and only their sum matters, so all of it is
 * put on X and Z is zero.
 */
_NODISCARD DirectX::XMFLOAT3 EulerDegreesFromRotation(DirectX::FXMMATRIX Rotation);

/**
 * The matrix that carries a normal from local to world space: the inverse transpose of the
 * upper 3x3 of World, with nothing in the translation row or the w column. Row vector
 * convention, so a normal is multiplied from the left: WorldNormal = Normal * Result.
 *
 * LocalToWorld shears a normal under a non uniform scale, this one keeps it perpendicular to
 * the surface. The result is not unit length under scale, normalize it after.
 *
 * Like every other matrix it still has to be transposed for the GPU. A World with no inverse
 * (a scale of zero on an axis) falls back to its own 3x3, which is as good as any there.
 */
_NODISCARD DirectX::XMMATRIX NormalMatrixFromWorld(DirectX::FXMMATRIX World);

static_assert((sizeof(ObjectMatrices) % 256) == 0, "ObjectMatrices size must be aligned to 256-bytes boudary");
constexpr auto ObjectMatricesSize		= sizeof(ObjectMatrices);
constexpr auto ObjectMatricesAlignment	= alignof(ObjectMatrices);

#endif // DXI_MATH_H_INCLUDED
