//Copyright, Damian Andrysiak 2026, All Rights Reserved.

// The engine as a Python module: `import dxi`.
//
// The renderer runs in the Python process, in the thread that calls it, and draws into a window
// the caller owns. That window is a native handle: a Qt widget's winId(), a Tk frame's id, or
// anything else with an HWND. The module never creates, shows or subclasses a window, so what
// happens to the window's messages, and when a frame is drawn, is the caller's.
//
//     r = dxi.Renderer(int(widget.winId()), widget.width(), widget.height())
//     r.tick()                      # one frame, from a timer or a paint event
//     r.resize(w, h)                # in pixels, as the window reports them
//     r.shutdown()                  # before the window goes away
//
// This file is deliberately outside DXI/, which CMake globs into the engine library: it is the
// only code that knows Python exists, and DXICore stays free of it.

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <array>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "D3D12Renderer.h"
#include "CommandLine.h"

namespace Py = pybind11;

namespace
{
	using Vec3 = std::array<float, 3>;

	/**
	 * Position, rotation and scale of an object as three numbers each. Rotation is Euler angles in
	 * degrees, X then Y then Z about the world axes, which is what the engine stores.
	 */
	struct PyTransform
	{
		Vec3 Position	= { 0.f, 0.f, 0.f };
		Vec3 Rotation	= { 0.f, 0.f, 0.f };
		Vec3 Scale		= { 1.f, 1.f, 1.f };
	};

	_NODISCARD XMFLOAT3 ToFloat3(const Vec3& Value) noexcept
	{
		return XMFLOAT3(Value[0], Value[1], Value[2]);
	}

	_NODISCARD Vec3 ToVec3(const XMFLOAT4& Value) noexcept
	{
		return { Value.x, Value.y, Value.z };
	}

	/**
	 * The renderer plus the checks that turn a bad call into a Python exception instead of a
	 * crash in the engine.
	 */
	class PyRenderer
	{
	public:

		PyRenderer(const uintptr_t WindowHandleValue,
					const UINT Width,
					const UINT Height,
					const std::wstring& Args,
					const bool bDebugUI)
		{
			const HWND WindowHandle = reinterpret_cast<HWND>(WindowHandleValue);

			if (!IsWindow(WindowHandle))
			{
				throw Py::value_error("window_handle is not a window");
			}

			if (Width == 0 || Height == 0)
			{
				throw Py::value_error("width and height have to be at least 1");
			}

			// The process command line is Python's, it says nothing about the engine, so the switches
			// come in as a string. The first parse of the process wins, a second renderer in the same
			// process runs with the switches of the first. Index 0 is the program name in a command line.
			DXICMD::Parse((L"dxi " + Args).c_str());

			Renderer = std::make_unique<D3D12Renderer>(Width, Height, L"dxi");
			Renderer->SetWindowHandle(WindowHandle);
			Renderer->SetDebugUIEnabled(bDebugUI);
			Renderer->SetStatsInWindowTitle(false);	// the window has a title of the caller's own

			// Takes a few seconds with a large scene, the shaders are compiled here. Throws
			// std::runtime_error on a failed D3D12 call, which Python sees as a RuntimeError.
			Renderer->Initialize();
		}

		// A renderer that is still running when the object is collected is torn down properly. The
		// caller should have called shutdown() already, while its window still existed.
		~PyRenderer()
		{
			Shutdown();
		}

		PyRenderer(const PyRenderer&)				= delete;
		PyRenderer& operator=(const PyRenderer&)	= delete;

		// Frame
		void Tick()
		{
			if (!IsAlive()) { return; }

			// Waits for the GPU on a full queue, nothing Python in there needs the interpreter
			Py::gil_scoped_release Release;
			Renderer->Tick();
		}

		void Resize(const UINT Width, const UINT Height)
		{
			if (!IsAlive()) { return; }

			Py::gil_scoped_release Release;
			Renderer->Resize(Width, Height);
		}

		// Waits for the GPU and stops all drawing. The renderer's memory stays until the object is
		// collected, settings read earlier stay valid, but nothing is drawn or changed any more.
		void Shutdown()
		{
			if (Renderer && Renderer->IsInitialized())
			{
				Py::gil_scoped_release Release;
				Renderer->Destroy();
			}
		}

		_NODISCARD bool IsAlive() const noexcept
		{
			return Renderer && Renderer->IsInitialized();
		}

		// Input | Ignored once shut down, a timer can fire after the window has been closed
		void KeyDown(const UINT Key)						{ if (IsAlive()) { Renderer->OnKeyDown(static_cast<UINT8>(Key)); } }
		void KeyUp(const UINT Key)							{ if (IsAlive()) { Renderer->OnKeyUp(static_cast<UINT8>(Key)); } }
		void MouseLook(const int DeltaX, const int DeltaY)	{ if (IsAlive()) { Renderer->OnMouseMove(DeltaX, DeltaY); } }
		void LeftButtonDown(const int X, const int Y)		{ if (IsAlive()) { Renderer->OnLeftButtonDown(X, Y); } }
		void LeftButtonUp(const int X, const int Y)			{ if (IsAlive()) { Renderer->OnLeftButtonUp(X, Y); } }
		void CursorMove(const int X, const int Y)			{ if (IsAlive()) { Renderer->OnCursorMove(X, Y); } }

		// Scene
		_NODISCARD SIZE_T ObjectCount() const
		{
			return Get().GetPrimitiveCount();
		}

		_NODISCARD std::vector<std::wstring> ObjectNames() const
		{
			const D3D12Renderer& Engine = Get();

			std::vector<std::wstring> Names;
			Names.reserve(Engine.GetPrimitiveCount());

			for (SIZE_T Idx = 0; Idx < Engine.GetPrimitiveCount(); ++Idx)
			{
				Names.push_back(Engine.GetPrimitiveAt(Idx)->Name);
			}

			return Names;
		}

		_NODISCARD PyTransform GetTransform(const int Idx) const
		{
			const Primitive& Target = At(Idx);

			PyTransform Result;
			Result.Position	= ToVec3(Target.GetPosVector());
			Result.Rotation	= ToVec3(Target.GetRotVector());
			Result.Scale	= ToVec3(Target.GetScaleVector());
			return Result;
		}

		void SetTransform(const int Idx, const PyTransform& Value)
		{
			At(Idx).SetAbsoluteTransform(ToFloat3(Value.Position), ToFloat3(Value.Rotation), ToFloat3(Value.Scale));
		}

		_NODISCARD std::pair<bool, bool> GetOverlayFlags(const int Idx) const
		{
			const Primitive& Target = At(Idx);
			return { Target.bShowTangentFrame, Target.bShowOriginAxes };
		}

		void SetOverlayFlags(const int Idx, const std::optional<bool> TangentFrame, const std::optional<bool> OriginAxes)
		{
			Primitive& Target = At(Idx);

			if (TangentFrame)	{ Target.bShowTangentFrame	= *TangentFrame; }
			if (OriginAxes)		{ Target.bShowOriginAxes	= *OriginAxes; }
		}

		_NODISCARD std::tuple<bool, float, float> GetUVTiling(const int Idx) const
		{
			const Primitive& Target = At(Idx);
			return { Target.bUVTiling, Target.UVTiling.x, Target.UVTiling.y };
		}

		void SetUVTiling(const int Idx, const std::optional<bool> Enabled, const std::optional<float> U, const std::optional<float> V)
		{
			Primitive& Target = At(Idx);

			if (Enabled)	{ Target.bUVTiling = *Enabled; }
			if (U)			{ Target.UVTiling.x = std::clamp(*U, MIN_UV_TILING, MAX_UV_TILING); }
			if (V)			{ Target.UVTiling.y = std::clamp(*V, MIN_UV_TILING, MAX_UV_TILING); }
		}

		_NODISCARD int GetSelected() const
		{
			return Get().GetSelectedPrimitiveIdx();
		}

		void SetSelected(const int Idx)
		{
			Get().SelectPrimitive(Idx);
		}

		// Content | What can be added. Models are the meshes found on disk as (name, absolute path).
		_NODISCARD std::vector<std::pair<std::wstring, std::wstring>> CatalogModels() const
		{
			std::vector<std::pair<std::wstring, std::wstring>> Result;

			for (const ModelAsset& Asset : Get().GetCatalog().GetModels())
			{
				Result.emplace_back(Asset.Name, Asset.MeshPath);
			}

			return Result;
		}

		// Queued, the object exists from the next frame on. A request the scene has no room for is dropped
		// by the engine, so the caller compares object_count afterwards to know.
		void SpawnObject(const SpawnMesh Mesh, const int ModelIdx, const UINT Density, const std::optional<std::pair<int, int>> At)
		{
			D3D12Renderer& Engine = Get();

			if (Mesh == SpawnMesh::Model)
			{
				const int ModelCount = static_cast<int>(Engine.GetCatalog().GetModels().size());

				if (ModelIdx < 0 || ModelIdx >= ModelCount)
				{
					throw Py::index_error("model index out of range");
				}
			}

			PrimitiveSpawnRequest Request;
			Request.Mesh		= Mesh;
			Request.ModelIdx	= Mesh == SpawnMesh::Model ? ModelIdx : -1;
			Request.Density		= Density < 3 ? 3 : Density;	// fewer bands than that is not a sphere

			if (At)
			{
				Request.bAtCursor	= true;
				Request.CursorX		= At->first;
				Request.CursorY		= At->second;
			}

			Engine.RequestSpawnPrimitive(Request);
		}

		void SpawnLight(const LightType Type, const std::optional<std::pair<int, int>> At)
		{
			if (Type >= LightType::Count)
			{
				throw Py::value_error("not a light type");
			}

			LightSpawnRequest Request;
			Request.Type = Type;

			if (At)
			{
				Request.bAtCursor	= true;
				Request.CursorX		= At->first;
				Request.CursorY		= At->second;
			}

			Get().RequestSpawnLight(Request);
		}

		_NODISCARD SIZE_T LightCount() const
		{
			return Get().GetLightCount();
		}

		// Removes objects at once, which waits for the GPU. Every object behind a removed one moves up by the
		// number removed below it. Returns how many were removed.
		SIZE_T DeleteObjects(std::vector<int> Indices)
		{
			return Get().DeletePrimitives(std::move(Indices));
		}

		// A light as the outliner lists it: (name, type, position, direction, colour, intensity). The position of
		// a directional light is (0, 0, 0), it has none, and the direction of a point light means nothing.
		_NODISCARD Py::tuple LightInfo(const int Idx) const
		{
			const LightBase* const Found = Idx >= 0 ? Get().GetLight(static_cast<SIZE_T>(Idx)) : nullptr;
			if (Found == nullptr)
			{
				throw Py::index_error("light index out of range");
			}

			const Light Packed = Found->GetLightConstants();
			const XMFLOAT3& Color = Found->GetColor();

			return Py::make_tuple(
				Found->GetName(),
				Found->GetLightType(),
				Py::make_tuple(Packed.Position.x, Packed.Position.y, Packed.Position.z),
				Py::make_tuple(Packed.Direction.x, Packed.Direction.y, Packed.Direction.z),
				Py::make_tuple(Color.x, Color.y, Color.z),
				Found->GetIntensity());
		}

		// Mesh | What an editor needs to draw an object on its own. Raw little endian arrays that numpy
		// reads with frombuffer: (positions float32 x3, UVs float32 x2, normals float32 x3, indices uint32).
		// UVs or normals are empty for a layout without them. Everything is in the object's own space.
		_NODISCARD Py::tuple GetMesh(const int Idx) const
		{
			const VertexFactory& Mesh = At(Idx).VertexFactory;

			const auto Bytes = [](const auto& Values)
			{
				using Element = typename std::decay_t<decltype(Values)>::value_type;
				return Py::bytes(reinterpret_cast<const char*>(Values.data()), Values.size() * sizeof(Element));
			};

			static_assert(sizeof(TypeOfIndice) == 4, "The indices are handed over as uint32");
			return Py::make_tuple(Bytes(Mesh.CpuPositions), Bytes(Mesh.CpuUVs), Bytes(Mesh.CpuNormals), Bytes(Mesh.CpuIndices));
		}

		// The material an object is drawn with: (name, has one of its own, two sided, which of the six
		// slots hold a texture, in the order of MaterialTextureSlot). An object without a material of
		// its own reports the default one.
		_NODISCARD Py::tuple ObjectMaterial(const int Idx) const
		{
			const Primitive& Target = At(Idx);
			const Material* const Worn = Target.GetMaterial();

			std::vector<bool> Slots;
			for (UINT Slot = 0; Slot < MaterialTextureSlotCount; ++Slot)
			{
				Slots.push_back(Worn != nullptr && Worn->HasTexture(static_cast<MaterialTextureSlot>(Slot)));
			}

			return Py::make_tuple(Worn ? Worn->GetName() : std::wstring(), Target.HasOwnMaterial(), Worn && Worn->IsTwoSided(), Slots);
		}

		// The materials found on disk: (name, folder of its maps, lone colour map, index of the loaded
		// material or -1). A folder is empty for a lone colour map, the colour map's path empty otherwise.
		_NODISCARD std::vector<std::tuple<std::wstring, std::wstring, std::wstring, int>> CatalogMaterials() const
		{
			std::vector<std::tuple<std::wstring, std::wstring, std::wstring, int>> Result;

			for (const MaterialAsset& Asset : Get().GetCatalog().GetMaterials())
			{
				Result.emplace_back(Asset.Name, Asset.Folder, Asset.DiffuseOnlyPath, Asset.LoadedIdx);
			}

			return Result;
		}

		// Queued like a spawn. A catalog_index of -1 puts the default material back.
		void AssignMaterial(const int Idx, const int CatalogIdx)
		{
			CheckCatalogMaterial(CatalogIdx);
			static_cast<void>(At(Idx));	// throws for an object that is not there

			MaterialAssignRequest Request;
			Request.PrimitiveIdx	= Idx;
			Request.CatalogIdx		= CatalogIdx;
			Get().RequestAssignMaterial(Request);
		}

		// The object under a pixel of the view wears it, and is selected. Nothing happens over empty space.
		void AssignMaterialAt(const int CatalogIdx, const std::pair<int, int> Pixel)
		{
			CheckCatalogMaterial(CatalogIdx);

			MaterialAssignRequest Request;
			Request.CatalogIdx	= CatalogIdx;
			Request.bAtCursor	= true;
			Request.CursorX		= Pixel.first;
			Request.CursorY		= Pixel.second;
			Get().RequestAssignMaterial(Request);
		}

		// Settings | Live, the engine reads them again every frame
		_NODISCARD TransformGizmoSettings& GetGizmoSettings()
		{
			return Get().GetTransformGizmoSettings();
		}

		_NODISCARD SelectionSettings& GetSelectionSettingsRef()
		{
			return Get().GetSelectionSettings();
		}

		_NODISCARD TangentFrameSettings& GetTangentFrameSettingsRef()
		{
			return Get().GetTangentFrameSettings();
		}

		_NODISCARD AxisGizmoSettings& GetAxisSettingsRef()
		{
			return Get().GetAxisGizmoSettings();
		}

		_NODISCARD UINT GetWidth() const	{ return Get().GetWindowWidth(); }
		_NODISCARD UINT GetHeight() const	{ return Get().GetWindowHeight(); }

		_NODISCARD bool GetVSync() const	{ return Get().IsVSyncEnabled(); }
		void SetVSync(const bool bEnabled)	{ Get().SetVSyncEnabled(bEnabled); }

	private:

		void CheckCatalogMaterial(const int CatalogIdx) const
		{
			if (CatalogIdx < -1 || CatalogIdx >= static_cast<int>(Get().GetCatalog().GetMaterials().size()))
			{
				throw Py::index_error("material index out of range");
			}
		}

		// The engine, or an exception for a renderer that never finished building
		_NODISCARD D3D12Renderer& Get() const
		{
			if (!Renderer)
			{
				throw std::runtime_error("the renderer was not created");
			}

			return *Renderer;
		}

		_NODISCARD Primitive& At(const int Idx) const
		{
			Primitive* const Target = Idx >= 0 ? Get().GetPrimitiveAt(static_cast<SIZE_T>(Idx)) : nullptr;

			if (Target == nullptr)
			{
				throw Py::index_error("object index out of range");
			}

			return *Target;
		}

		std::unique_ptr<D3D12Renderer> Renderer;
	};
}

PYBIND11_MODULE(dxi, m)
{
	m.doc() = "DXI, a DirectX 12 deferred renderer, running in this process and drawing into a window you own.";
	m.attr("__version__") = "0.1";

	// How many objects and lights the scene has room for, a spawn past that is dropped
	m.attr("MAX_OBJECTS")	= static_cast<unsigned>(MAX_PRIMITIVES);
	m.attr("MAX_LIGHTS")	= static_cast<unsigned>(MAX_LIGHTS);	// a macro of SharedTypes.h

	// What spawn_object and spawn_light take
	Py::enum_<SpawnMesh>(m, "SpawnMesh")
		.value("Cube",		SpawnMesh::Cube)
		.value("Plane",		SpawnMesh::Plane)
		.value("Sphere",	SpawnMesh::Sphere)
		.value("Model",		SpawnMesh::Model);

	Py::enum_<LightType>(m, "LightType")
		.value("Directional",	LightType::Directional)
		.value("Point",			LightType::Point)
		.value("Area",			LightType::Area)
		.value("Spot",			LightType::Spot);

	// What the gizmo's handles do and which axes they follow
	Py::enum_<TransformMode>(m, "TransformMode")
		.value("Move",		TransformMode::Move)
		.value("Rotate",	TransformMode::Rotate);

	Py::enum_<TransformSpace>(m, "TransformSpace")
		.value("World",		TransformSpace::World)
		.value("Local",		TransformSpace::Local);

	Py::class_<PyTransform>(m, "Transform")
		.def(Py::init([](const Vec3& Position, const Vec3& Rotation, const Vec3& Scale)
			{
				return PyTransform{ Position, Rotation, Scale };
			}),
			Py::arg("position")	= Vec3{ 0.f, 0.f, 0.f },
			Py::arg("rotation")	= Vec3{ 0.f, 0.f, 0.f },
			Py::arg("scale")	= Vec3{ 1.f, 1.f, 1.f })
		.def_readwrite("position",	&PyTransform::Position)
		.def_readwrite("rotation",	&PyTransform::Rotation, "Euler angles in degrees")
		.def_readwrite("scale",		&PyTransform::Scale)
		.def("__repr__", [](const PyTransform& T)
			{
				char Buffer[192];
				sprintf_s(Buffer, "Transform(position=(%g, %g, %g), rotation=(%g, %g, %g), scale=(%g, %g, %g))",
					T.Position[0], T.Position[1], T.Position[2],
					T.Rotation[0], T.Rotation[1], T.Rotation[2],
					T.Scale[0], T.Scale[1], T.Scale[2]);
				return std::string(Buffer);
			});

	// Handed out by Renderer.gizmo, .selection, .tangent_frame and .axes as references into the engine, so an
	// assignment to one of these is the setting changed
	Py::class_<TransformGizmoSettings>(m, "GizmoSettings")
		.def_readwrite("enabled",			&TransformGizmoSettings::bEnabled)
		.def_readwrite("mode",				&TransformGizmoSettings::Mode)
		.def_readwrite("space",				&TransformGizmoSettings::Space)
		.def_readwrite("size",				&TransformGizmoSettings::Size, "Share of the screen height")
		.def_readwrite("line_thickness",	&TransformGizmoSettings::LineThickness, "Pixels")
		.def_readwrite("head_size",			&TransformGizmoSettings::HeadSize, "Pixels")
		.def_readwrite("grab_radius",		&TransformGizmoSettings::GrabRadius, "Pixels")
		.def_readwrite("move_snap",			&TransformGizmoSettings::MoveSnap, "World units, while Ctrl is held")
		.def_readwrite("rotate_snap",		&TransformGizmoSettings::RotateSnap, "Degrees, while Ctrl is held");

	Py::class_<SelectionSettings>(m, "SelectionSettings")
		.def_readwrite("enabled",			&SelectionSettings::bEnabled)
		.def_readwrite("show_tint",			&SelectionSettings::bShowTint)
		.def_readwrite("tint_strength",		&SelectionSettings::TintStrength)
		.def_readwrite("show_box",			&SelectionSettings::bShowBox)
		.def_readwrite("box_thickness",		&SelectionSettings::BoxThickness, "Pixels")
		.def_property("color",
			[](const SelectionSettings& S) { return Vec3{ S.Color.x, S.Color.y, S.Color.z }; },
			[](SelectionSettings& S, const Vec3& Value) { S.Color = XMFLOAT3(Value[0], Value[1], Value[2]); });

	// The master switch of each overlay is `enabled`. Off, nothing is drawn whichever objects are
	// flagged, see Renderer.set_overlay_flags
	Py::class_<TangentFrameSettings>(m, "TangentFrameSettings")
		.def_readwrite("enabled",			&TangentFrameSettings::bEnabled)
		.def_readwrite("show_tangent",		&TangentFrameSettings::bShowTangent, "Red, along growing U")
		.def_readwrite("show_bitangent",	&TangentFrameSettings::bShowBitangent, "Green, along growing V")
		.def_readwrite("show_normal",		&TangentFrameSettings::bShowNormal, "Blue, out of the surface")
		.def_readwrite("depth_test",		&TangentFrameSettings::bDepthTest)
		.def_readwrite("vector_length",		&TangentFrameSettings::VectorLength, "World units")
		.def_readwrite("line_thickness",	&TangentFrameSettings::LineThickness, "Pixels")
		.def_readwrite("vertex_percent",	&TangentFrameSettings::VertexPercent,
			"Share of a dense mesh's vertices that draw, small meshes always draw all");

	Py::class_<AxisGizmoSettings>(m, "AxesSettings")
		.def_readwrite("enabled",			&AxisGizmoSettings::bEnabled)
		.def_readwrite("depth_test",		&AxisGizmoSettings::bDepthTest)
		.def_readwrite("axis_length",		&AxisGizmoSettings::AxisLength, "World units")
		.def_readwrite("line_thickness",	&AxisGizmoSettings::LineThickness, "Pixels")
		.def_readwrite("head_size",			&AxisGizmoSettings::HeadSize, "Pixels");

	Py::class_<PyRenderer>(m, "Renderer",
		"The renderer. Construction builds the device, the swap chain and the scene, which compiles "
		"the shaders and takes a few seconds. Call every method from the thread that created it.")
		.def(Py::init<uintptr_t, UINT, UINT, std::wstring, bool>(),
			Py::arg("window_handle"), Py::arg("width"), Py::arg("height"),
			Py::arg("args") = std::wstring(),
			Py::arg("debug_ui") = false,
			"window_handle: an HWND as an int, for instance int(widget.winId()). width and height are the "
			"window's client size in pixels. args: engine switches written as on a command line, for "
			"instance '-nobreak -scene sponza', read once per process. debug_ui: the ImGui overlay, which "
			"only reacts to input that is forwarded to it.")

		// Frame
		.def("tick",		&PyRenderer::Tick,		"Updates and draws one frame")
		.def("resize",		&PyRenderer::Resize,	Py::arg("width"), Py::arg("height"),
			"Follows the window to a new client size in pixels. Zero pauses drawing, as when minimized.")
		.def("shutdown",	&PyRenderer::Shutdown,	"Waits for the GPU and stops. Call it before the window is destroyed.")
		.def_property_readonly("alive", &PyRenderer::IsAlive)
		.def_property_readonly("width",	&PyRenderer::GetWidth)
		.def_property_readonly("height", &PyRenderer::GetHeight)
		.def_property("vsync", &PyRenderer::GetVSync, &PyRenderer::SetVSync)

		// Input | Positions are client pixels, keys are Windows virtual key codes
		.def("key_down",			&PyRenderer::KeyDown,		Py::arg("vk"))
		.def("key_up",				&PyRenderer::KeyUp,			Py::arg("vk"))
		.def("mouse_look",			&PyRenderer::MouseLook,		Py::arg("dx"), Py::arg("dy"),
			"Turns the camera by a mouse movement in pixels, call it while the right button is held")
		.def("left_button_down",	&PyRenderer::LeftButtonDown,Py::arg("x"), Py::arg("y"),
			"Grabs a gizmo handle under the cursor, or else picks the object there")
		.def("left_button_up",		&PyRenderer::LeftButtonUp,	Py::arg("x"), Py::arg("y"))
		.def("cursor_move",			&PyRenderer::CursorMove,	Py::arg("x"), Py::arg("y"),
			"Drags a held handle, or lights the one under the cursor")

		// Scene
		.def_property_readonly("object_count", &PyRenderer::ObjectCount)
		.def("object_names",		&PyRenderer::ObjectNames)
		.def("get_transform",		&PyRenderer::GetTransform,	Py::arg("index"))
		.def("set_transform",		&PyRenderer::SetTransform,	Py::arg("index"), Py::arg("transform"))
		.def("get_overlay_flags",	&PyRenderer::GetOverlayFlags, Py::arg("index"),
			"(tangent_frame, origin_axes) of an object")
		.def("set_overlay_flags",	&PyRenderer::SetOverlayFlags, Py::arg("index"),
			Py::arg("tangent_frame") = std::nullopt, Py::arg("origin_axes") = std::nullopt)
		.def("get_uv_tiling",		&PyRenderer::GetUVTiling,	Py::arg("index"),
			"(enabled, u, v) of an object: how many times its textures repeat over the surface while enabled")
		.def("set_uv_tiling",		&PyRenderer::SetUVTiling,	Py::arg("index"),
			Py::arg("enabled") = std::nullopt, Py::arg("u") = std::nullopt, Py::arg("v") = std::nullopt,
			"Switches an object's UV tiling on or off and sets its tiles per axis, only the ones given. The tiles are kept while it is off.")
		.def_property("selected",	&PyRenderer::GetSelected, &PyRenderer::SetSelected,
			"Index of the selected object, -1 for none. A click in the view changes it too.")

		// Content
		.def("catalog_models",		&PyRenderer::CatalogModels,
			"The meshes found on disk as (name, path of the .obj), in the order spawn_object counts them")
		.def("spawn_object",		&PyRenderer::SpawnObject,
			Py::arg("mesh"), Py::arg("model_index") = -1, Py::arg("density") = 24u, Py::arg("at") = std::nullopt,
			"Adds a shape, or the catalog model model_index, from the next frame on. It goes in front of the "
			"camera, or with at=(x, y), a pixel of the view, where the cursor would point there, standing on "
			"the surface under it. density is the number of bands of a sphere.")
		.def("spawn_light",			&PyRenderer::SpawnLight,	Py::arg("type"), Py::arg("at") = std::nullopt,
			"Adds a light from the next frame on, at the camera or with at=(x, y) above the point under that pixel")
		.def_property_readonly("light_count", &PyRenderer::LightCount)
		.def("delete_objects",		&PyRenderer::DeleteObjects,	Py::arg("indices"),
			"Removes objects now, waiting for the GPU. Objects behind a removed one move up, so an index i becomes "
			"i - (how many removed indices are below it). The selection follows. Returns how many were removed.")

		.def("light_info",			&PyRenderer::LightInfo,		Py::arg("index"),
			"(name, LightType, position, direction, colour, intensity) of a light, for listing it")

		// Meshes and materials
		.def("get_mesh", 			&PyRenderer::GetMesh,		Py::arg("index"),
			"(positions, UVs, normals, indices) of an object as raw bytes: float32 x3, float32 x2, float32 x3, "
			"uint32. In the object's own space. UVs or normals are empty when the mesh has none.")
		.def("object_material",		&PyRenderer::ObjectMaterial,Py::arg("index"),
			"(name, has its own, two sided, [slot has a texture] x6) of the material the object is drawn with. "
			"Slots: diffuse, normal, specular, metalness, roughness, ambient occlusion.")
		.def("catalog_materials",	&PyRenderer::CatalogMaterials,
			"The materials found on disk as (name, folder of the maps, lone colour map, loaded index or -1)")
		.def("assign_material",		&PyRenderer::AssignMaterial,Py::arg("index"), Py::arg("catalog_index"),
			"Has the object wear the catalog material from the next frame on, -1 for the default one")
		.def("assign_material_at",	&PyRenderer::AssignMaterialAt, Py::arg("catalog_index"), Py::arg("at"),
			"The object under the pixel (x, y) of the view wears the material and is selected, from the next frame on")

		// Settings
		.def_property_readonly("gizmo",		&PyRenderer::GetGizmoSettings,		Py::return_value_policy::reference_internal)
		.def_property_readonly("selection",	&PyRenderer::GetSelectionSettingsRef,	Py::return_value_policy::reference_internal)
		.def_property_readonly("tangent_frame",	&PyRenderer::GetTangentFrameSettingsRef,	Py::return_value_policy::reference_internal)
		.def_property_readonly("axes",		&PyRenderer::GetAxisSettingsRef,		Py::return_value_policy::reference_internal)

		// Debug overlay | Only for a renderer made with debug_ui=True, whose window messages the host
		// forwards. Without a UI they report false.
		.def_static("handle_window_message",
			[](const uintptr_t Hwnd, const UINT Message, const uintptr_t WParam, const intptr_t LParam)
			{
				return DebugUI::HandleWindowMessage(reinterpret_cast<HWND>(Hwnd), Message, static_cast<WPARAM>(WParam), static_cast<LPARAM>(LParam));
			},
			Py::arg("hwnd"), Py::arg("message"), Py::arg("wparam"), Py::arg("lparam"))
		.def_static("wants_mouse",		&DebugUI::WantsMouse)
		.def_static("wants_keyboard",	&DebugUI::WantsKeyboard);
}
