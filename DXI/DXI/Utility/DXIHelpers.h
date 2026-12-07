
//Copyright, Damian Andrysiak 2023, All Rights Reserved.

#ifndef DXI_HELPERS_H_INCLUDED
#define DXI_HELPERS_H_INCLUDED

#include "pch.h"
#include <iostream>

/***************************
 ********* DEFINES *********
 ***************************/

#define DEBUG_MODE _DEBUG || DEBUG

// Which lighting the light pass runs. The pass itself is unaffected either way, only the
// one call inside LightPass/pixel_shader.hlsl changes
//   1 | ShadeSurface, the original in Lighting.hlsl
//   0 | ShadeSurfaceDXI, the replacement being written in Shading.hlsl
// Reaches the shader as a define of the same name
#define DXI_LIGHT_PASS_SHADING_ENABLED 0

#define SAFE_RELEASE(Pointer) if (Pointer) (Pointer)->Release()

/**
 * Rounds a constant buffer size up to what D3D12 can place a view at. The structs
 * themselves are sized to a multiple of 16, which is a separate rule for HLSL's rows.
 *
 * @return  SizeInBytes rounded up to the next multiple of 256
 */
constexpr UINT64 AlignConstantBufferSize(const UINT64 SizeInBytes) noexcept
{
	constexpr UINT64 Alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;	// 256
	return (SizeInBytes + (Alignment - 1)) & ~(Alignment - 1);
}


// Naming helper for ComPtr<T>.
// Assigns NAME as the name of the object.
// The indexed variant will include the index in the name of the object.
#define NAME_D3D12_OBJECT(Object, NAME) Object->SetName(NAME)
#define NAME_D3D12_OBJECT_INDEXED(Object, Index, NAME) SetNameIndexed((Object)[Index].Get(), L#NAME, Index)


#define DISABLE_DEFAULT_CTOR(CLASS_NAME)                        \
		CLASS_NAME() = delete;                                  \

#define DISABLE_COPY(CLASS_NAME)                                \
		CLASS_NAME(const CLASS_NAME&) = delete;                 \
		CLASS_NAME& operator=(const CLASS_NAME&) = delete;      \

#define ENABLE_COPY(CLASS_NAME)                                 \
		CLASS_NAME(const CLASS_NAME&) = default;                \
		CLASS_NAME& operator=(const CLASS_NAME&) = default;     \

#define DISABLE_MOVE(CLASS_NAME)                                \
		CLASS_NAME(CLASS_NAME&&) = delete;                      \
		CLASS_NAME& operator=(CLASS_NAME&&) = delete;           \

#define ENABLE_MOVE(CLASS_NAME)                                 \
		CLASS_NAME(CLASS_NAME&&) = default;                     \
		CLASS_NAME& operator=(CLASS_NAME&&) = default;          \

#define DISABLE_COPY_MOVE(CLASS_NAME) DISABLE_COPY(CLASS_NAME) DISABLE_MOVE(CLASS_NAME) 


// assert with splitted condition and message inside | Asserts when Condition is False!
#define DXASSERT(CONDITION, MESSAGE) assert((CONDITION) && (MESSAGE))

// logging to the debugger output | Curly brackets are for keeping MsgBuffer inside scope
#define DXLOG(MESSAGE, ...)                                 \
        {                                                   \
            char MsgBuffer[4096]{};                         \
            sprintf_s(MsgBuffer, MESSAGE, __VA_ARGS__);     \
            OutputDebugStringA(MsgBuffer);                  \
        }                                                   \


// Pre-defined types
#define DXFactory                       IDXGIFactory
#define DXFactory1                      IDXGIFactory1
#define DXFactory2                      IDXGIFactory2
#define DXFactory3                      IDXGIFactory3
#define DXFactory4                      IDXGIFactory4
#define DXDevice                        ID3D12Device
#define DXDevice1                       ID3D12Device1
#define DXDevice2                       ID3D12Device2
#define DXDevice3                       ID3D12Device3
#define DXDevice4                       ID3D12Device4
#define DXFence                         ID3D12Fence
#define DXResource                      ID3D12Resource
#define DXCommandQueue                  ID3D12CommandQueue
#define DXCommandList                   ID3D12CommandList
#define DXCommandList1                  ID3D12CommandList1
#define DXCommandList2                  ID3D12CommandList2
#define DXGraphicsCommandList           ID3D12GraphicsCommandList
#define DXGraphicsCommandList1          ID3D12GraphicsCommandList1
#define DXGraphicsCommandList2          ID3D12GraphicsCommandList2
#define DXGraphicsCommandList3          ID3D12GraphicsCommandList3
#define DXGraphicsCommandList4          ID3D12GraphicsCommandList4
#define DXGraphicsCommandList5          ID3D12GraphicsCommandList5
#define DXGraphicsCommandList6          ID3D12GraphicsCommandList6
#define DXCommandAllocator              ID3D12CommandAllocator
#define DXPipelineState                 ID3D12PipelineState
#define DXDescriptorHeap                ID3D12DescriptorHeap

#define DXDebugDevice                   ID3D12DebugDevice
#define DXDebugCommandQueue             ID3D12DebugCommandQueue
#define DXDebugCommandList              ID3D12DebugCommandList
#define DXDebugCommandList1             ID3D12DebugCommandList1
#define DXDebugCommandList2             ID3D12DebugCommandList2



// HEAP PROPERTIES
const CD3DX12_HEAP_PROPERTIES   DX_HEAP_PROPERTY_DEFAULT    = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
const CD3DX12_HEAP_PROPERTIES	DX_HEAP_PROPERTY_UPLOAD     = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
const CD3DX12_HEAP_PROPERTIES	DX_HEAP_PROPERTY_READBACK   = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_READBACK);
const CD3DX12_HEAP_PROPERTIES	DX_HEAP_PROPERTY_CUSTOM     = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_CUSTOM);

// TRANSFORMS
#define DX_IDENTITY_SCALE3          XMFLOAT3(1.f, 1.f, 1.f)
#define DX_IDENTITY_ROTATE3         XMFLOAT3(0.f, 0.f, 0.f)
#define DX_IDENTITY_TRANSLATE3      XMFLOAT3(0.f, 0.f, 0.f)

#define DX_IDENTITY_SCALE4          XMFLOAT4(1.f, 1.f, 1.f, 1.f)
#define DX_IDENTITY_ROTATE4         XMFLOAT4(0.f, 0.f, 0.f, 1.f)
#define DX_IDENTITY_TRANSLATE4      XMFLOAT4(0.f, 0.f, 0.f, 1.f)


/***************************
 ********* USINGS **********
 ***************************/

template<typename T>
using ComPtr = Microsoft::WRL::ComPtr<T>;

namespace Helpers
{
    /***************************
	 ****** HELPER STRUCTS *****
	 ***************************/

    struct CommandListDesc
    {
        UINT                        NodeMask;       //GPU Id
        D3D12_COMMAND_LIST_TYPE     Type;
        D3D12_COMMAND_LIST_FLAGS    Flags;
    };


    struct RootParamHelper
    {
        D3D12_ROOT_PARAMETER_TYPE       ParameterType;
        D3D12_SHADER_VISIBILITY         ShaderVisibility;

        RootParamHelper(D3D12_ROOT_PARAMETER_TYPE ParameterType,
            D3D12_SHADER_VISIBILITY ShaderVisibility,
            D3D12_ROOT_CONSTANTS RootConstant)
            : ParameterType(ParameterType)
            , ShaderVisibility(ShaderVisibility)
        {
            ActiveField.Constants = RootConstant;
        }

        RootParamHelper(D3D12_ROOT_PARAMETER_TYPE ParameterType,
            D3D12_SHADER_VISIBILITY ShaderVisibility,
            D3D12_ROOT_DESCRIPTOR Descriptor)
            : ParameterType(ParameterType)
            , ShaderVisibility(ShaderVisibility)
        {
            ActiveField.Descriptor = Descriptor;
        }

        RootParamHelper(D3D12_ROOT_PARAMETER_TYPE ParameterType,
            D3D12_SHADER_VISIBILITY ShaderVisibility,
            D3D12_ROOT_DESCRIPTOR_TABLE DescriptorTable)
            : ParameterType(ParameterType)
            , ShaderVisibility(ShaderVisibility)
        {
            ActiveField.DescriptorTable = DescriptorTable;
        }

        D3D12_ROOT_PARAMETER CreateRootParameter() const noexcept
        {
            D3D12_ROOT_PARAMETER Temp       = {};
            ZeroMemory(&Temp, sizeof(Temp));
            Temp.ParameterType              = ParameterType;
            Temp.ShaderVisibility           = ShaderVisibility;
            Temp.Constants                  = ActiveField.Constants;
            Temp.Descriptor                 = ActiveField.Descriptor;
            Temp.Descriptor                 = ActiveField.Descriptor;
            Temp.DescriptorTable            = ActiveField.DescriptorTable;
            return Temp;
        }

    private:
        union /* NoName */
        {
            D3D12_ROOT_CONSTANTS        Constants;
            D3D12_ROOT_DESCRIPTOR       Descriptor;
            D3D12_ROOT_DESCRIPTOR_TABLE DescriptorTable;
        } ActiveField;

    };

    struct SAMPLER_HELPER
    {
        static DXGI_SAMPLE_DESC CreateSampler(UINT Count, UINT Quality)
        {
            DXGI_SAMPLE_DESC Temp;
            ZeroMemory(&Temp, sizeof(Temp));
            Temp.Count      = Count;
            Temp.Quality    = Quality;
            return Temp;
        }
    };

    struct VERTEX_HELPER
    {
        DISABLE_COPY(VERTEX_HELPER)
        
        VERTEX_HELPER(DXDevice * Device, const UINT VertexBufferSize, 
            D3D12_HEAP_PROPERTIES HEAP_PROPERTY = DX_HEAP_PROPERTY_DEFAULT, 
            D3D12_RESOURCE_STATES RESOURCE_STATE = D3D12_RESOURCE_STATE_COMMON,
            LPCWSTR Name = L"VertexBuffer");

        _NODISCARD D3D12_VERTEX_BUFFER_VIEW CreateView(const UINT StrideInBytes, const UINT SizeInBytes);

        _NODISCARD auto GetPointer()
        {
            if (!VertexBuffer)
            {
                DXASSERT(false, "VertexBuffer can not be empty");
            }
            return VertexBuffer.Get();
        }

        // Release the resource, that class can not be later used!
        _NODISCARD auto ReleaseResource()
        {
            if (!VertexBuffer)
            {
                DXASSERT(false, "VertexBuffer can not be empty");
            }
            return std::move(VertexBuffer);
        }
        
        ComPtr<DXResource>  VertexBuffer;
    };

    struct INDEX_HELPER
    {
        DISABLE_COPY(INDEX_HELPER)

        INDEX_HELPER(DXDevice * Device, const UINT VertexBufferSize,
            D3D12_HEAP_PROPERTIES HEAP_PROPERTY = DX_HEAP_PROPERTY_DEFAULT,
            D3D12_RESOURCE_STATES RESOURCE_STATE = D3D12_RESOURCE_STATE_COMMON,
            LPCWSTR Name = L"IndexBuffer");

        _NODISCARD D3D12_INDEX_BUFFER_VIEW CreateView(const UINT SizeInBytes, DXGI_FORMAT IndexFormat = DXGI_FORMAT_R32_UINT);

        _NODISCARD auto GetPointer()
        {
            if (!IndexBuffer)
            {
                DXASSERT(false, "IndexBuffer can not be empty");
            }
            return IndexBuffer.Get();
        }

        _NODISCARD auto ReleaseResource()
        {
            if (!IndexBuffer)
            {
                DXASSERT(false, "IndexBuffer can not be empty");
            }
            return std::move(IndexBuffer);
        }

        ComPtr<DXResource>  IndexBuffer;
    };


    struct Timer
    {
        double TimerFrequency = 0.0;
        long long LastFrameTime = 0;
        long long LastSecond = 0;
        double FrameDelta = 0;
        int Fps = 0;

        Timer()
        {
            LARGE_INTEGER Li;
            QueryPerformanceFrequency(&Li);

            // seconds
            //timerFrequency = double(li.QuadPart);

            // milliseconds
            TimerFrequency = double(Li.QuadPart) / 1000.0;

            // microseconds
            //timerFrequency = double(li.QuadPart) / 1000000.0;

            QueryPerformanceCounter(&Li);
            LastFrameTime = Li.QuadPart;
        }

        // Call this once per frame
        double GetFrameDelta()
        {
            LARGE_INTEGER Li;
            QueryPerformanceCounter(&Li);
            FrameDelta = double(Li.QuadPart - LastFrameTime) / TimerFrequency;
            if (FrameDelta > 0)
                Fps = 1000 / FrameDelta;
            LastFrameTime = Li.QuadPart;
            return FrameDelta;
        }
    };

    // Helper class for animation and simulation timing.
    class StepTimer
    {
    public:
        StepTimer() :
            m_ElapsedTicks(0),
            m_TotalTicks(0),
            m_LeftOverTicks(0),
            m_FrameCount(0),
            m_FramesPerSecond(0),
            m_FramesThisSecond(0),
            m_QpcSecondCounter(0),
            m_IsFixedTimeStep(false),
            m_TargetElapsedTicks(TicksPerSecond / 60)
        {
            QueryPerformanceFrequency(&m_QpcFrequency);
            QueryPerformanceCounter(&m_QpcLastTime);

            // Initialize max delta to 1/10 of a second.
            m_QpcMaxDelta = m_QpcFrequency.QuadPart / 10;
        }

        // Get elapsed time since the previous Update call.
        UINT64 GetElapsedTicks() const { return m_ElapsedTicks; }
        double GetElapsedSeconds() const { return TicksToSeconds(m_ElapsedTicks); }

        // Get total time since the start of the program.
        UINT64 GetTotalTicks() const { return m_TotalTicks; }
        double GetTotalSeconds() const { return TicksToSeconds(m_TotalTicks); }

        // Get total number of updates since start of the program.
        UINT32 GetFrameCount() const { return m_FrameCount; }

        // Get the current framerate.
        UINT32 GetFramesPerSecond() const { return m_FramesPerSecond; }

        // Set whether to use fixed or variable timestep mode.
        void SetFixedTimeStep(bool IsFixedTimestep) { m_IsFixedTimeStep = IsFixedTimestep; }

        // Set how often to call Update when in fixed timestep mode.
        void SetTargetElapsedTicks(UINT64 TargetElapsed) { m_TargetElapsedTicks = TargetElapsed; }
        void SetTargetElapsedSeconds(double TargetElapsed) { m_TargetElapsedTicks = SecondsToTicks(TargetElapsed); }

        // Integer format represents time using 10,000,000 ticks per second.
        static const UINT64 TicksPerSecond = 10000000;

        static double TicksToSeconds(UINT64 Ticks) { return static_cast<double>(Ticks) / TicksPerSecond; }
        static UINT64 SecondsToTicks(double Seconds) { return static_cast<UINT64>(Seconds * TicksPerSecond); }

        // After an intentional timing discontinuity (for instance a blocking IO operation)
        // call this to avoid having the fixed timestep logic attempt a set of catch-up 
        // Update calls.

        void ResetElapsedTime()
        {
            QueryPerformanceCounter(&m_QpcLastTime);

            m_LeftOverTicks = 0;
            m_FramesPerSecond = 0;
            m_FramesThisSecond = 0;
            m_QpcSecondCounter = 0;
        }

        typedef void(*LPUPDATEFUNC) (void);

        // Update timer state, calling the specified Update function the appropriate number of times.
        void Tick(LPUPDATEFUNC Update = nullptr)
        {
            LARGE_INTEGER CurrentTime;

            QueryPerformanceCounter(&CurrentTime);

            UINT64 TimeDelta = CurrentTime.QuadPart - m_QpcLastTime.QuadPart;

            m_QpcLastTime = CurrentTime;
            m_QpcSecondCounter += TimeDelta;

            // Clamp excessively large time deltas (e.g. after paused in the debugger).
            if (TimeDelta > m_QpcMaxDelta)
            {
                TimeDelta = m_QpcMaxDelta;
            }

            // Convert QPC units into a canonical tick format. This cannot overflow due to the previous clamp.
            TimeDelta *= TicksPerSecond;
            TimeDelta /= m_QpcFrequency.QuadPart;

            UINT32 LastFrameCount = m_FrameCount;

            if (m_IsFixedTimeStep)
            {
                // If the app is running very close to the target elapsed time (within 1/4 of a millisecond) just clamp
                // the clock to exactly match the target value. This prevents tiny and irrelevant errors
                // from accumulating over time. Without this clamping, a game that requested a 60 fps
                // fixed update, running with vsync enabled on a 59.94 NTSC display, would eventually
                // accumulate enough tiny errors that it would drop a frame. It is better to just round 
                // small deviations down to zero to leave things running smoothly.

                if (abs(static_cast<int>(TimeDelta - m_TargetElapsedTicks)) < TicksPerSecond / 4000)
                {
                    TimeDelta = m_TargetElapsedTicks;
                }

                m_LeftOverTicks += TimeDelta;

                while (m_LeftOverTicks >= m_TargetElapsedTicks)
                {
                    m_ElapsedTicks = m_TargetElapsedTicks;
                    m_TotalTicks += m_TargetElapsedTicks;
                    m_LeftOverTicks -= m_TargetElapsedTicks;
                    m_FrameCount++;

                    if (Update)
                    {
                        Update();
                    }
                }
            }
            else
            {
                m_ElapsedTicks = TimeDelta;
                m_TotalTicks += TimeDelta;
                m_LeftOverTicks = 0;
                m_FrameCount++;

                if (Update)
                {
                    Update();
                }
            }

            // Track the current framerate.
            if (m_FrameCount != LastFrameCount)
            {
                m_FramesThisSecond++;
            }

            if (m_QpcSecondCounter >= static_cast<UINT64>(m_QpcFrequency.QuadPart))
            {
                m_FramesPerSecond = m_FramesThisSecond;
                m_FramesThisSecond = 0;
                m_QpcSecondCounter %= m_QpcFrequency.QuadPart;
            }
        }

    private:
        // Source timing data uses QPC units.
        LARGE_INTEGER m_QpcFrequency;
        LARGE_INTEGER m_QpcLastTime;
        UINT64 m_QpcMaxDelta;

        // Derived timing data uses a canonical tick format.
        UINT64 m_ElapsedTicks;
        UINT64 m_TotalTicks;
        UINT64 m_LeftOverTicks;

        // Members for tracking the framerate.
        UINT32 m_FrameCount;
        UINT32 m_FramesPerSecond;
        UINT32 m_FramesThisSecond;
        UINT64 m_QpcSecondCounter;

        // Members for configuring fixed timestep mode.
        bool m_IsFixedTimeStep;
        UINT64 m_TargetElapsedTicks;
    };

    /***************************
	 ******** FUNCTIONS ********
	 ***************************/
    [[nodiscard]] ComPtr<IDXGIAdapter1>	                GetAdapter(ComPtr<IDXGIFactory1> pFactory, D3D_FEATURE_LEVEL DeviceFeatureLevel, bool UseWarpAdapter = false, bool RequestHighPerformanceAdapter = false);

    // Creates a Command List. Optionally with Command Allocator and Pipeline State
    [[nodiscard]] DXGraphicsCommandList *				CreateGraphicsCommandList(DXDevice * const Device, CommandListDesc CommandListDesc, DXCommandAllocator * CommandAllocator, DXPipelineState * PipelineState = nullptr);

    // Creates a GraphicsCommandList1 in closed state, using Device4 inside
    [[nodiscard]] DXGraphicsCommandList1 *				CreateGraphicsCommandList1(DXDevice * const Device, CommandListDesc CommandListDesc);

    [[nodiscard]] DXCommandQueue *						CreateCommandQueue(DXDevice * const Device, D3D12_COMMAND_QUEUE_DESC CommandQueueDesc);

    [[nodiscard]] D3D12_ROOT_CONSTANTS					CreateRootConstant(UINT RegisterSpace, UINT ShaderRegister, UINT Num32BitValues);

    [[nodiscard]] D3D12_ROOT_DESCRIPTOR					CreateRootDescriptor(UINT RegisterSpace, UINT ShaderRegister);

    [[nodiscard]] D3D12_DESCRIPTOR_RANGE			    CreateDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE RangeType, UINT NumDescriptors, UINT BaseShaderRegister, UINT RegisterSpace, UINT OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND);

    [[nodiscard]] D3D12_ROOT_DESCRIPTOR_TABLE			CreateRootDescriptorTable(UINT NumDescriptorRanges, const D3D12_DESCRIPTOR_RANGE * DescriptorRange);

    [[nodiscard]] std::vector<D3D12_ROOT_PARAMETER>		CreateRootParameters(std::initializer_list<RootParamHelper> Params);


    // Inline definitions
    FORCEINLINE void ThrowIfFailed(HRESULT Hr)
    {
        auto HrToString = [&]
        {
            char s_Str[512] = {};
            sprintf_s(s_Str, "HRESULT of 0x%08X", static_cast<UINT>(Hr));
            return std::string{ s_Str };
        };

        if (FAILED(Hr))
        {
            //no need to pass argument to lambda
            DXLOG("HRESULT of %08d \n", static_cast<HRESULT>(Hr));
            throw std::runtime_error(HrToString());
        }
    }


    constexpr UINT CalculateConstantBufferByteSize(UINT ByteSize) noexcept
    {
        // Constant buffer size is required to be aligned.
        return (ByteSize + (D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT - 1)) & ~(D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT - 1);
    }


    template<class T>
    constexpr void ResetComPtrArray(T* ComPtrArray)
    {
        for (auto& Item : *ComPtrArray)
        {
            Item.Reset();
        }
    }


    template<class T>
    constexpr void ResetUniquePtrArray(T* UniquePtrArray)
    {
        for (auto& Item : *UniquePtrArray)
        {
            Item.reset();
        }
    }

    template <typename T, typename... Types, std::enable_if_t<!std::is_array_v<T>, int> = 0>
    _NODISCARD constexpr ComPtr<T> MakeCom(Types&&... Args)
	{ 
        return ComPtr<T>(new T(_STD forward<Types>(Args)...));
    }

    // Radians = Degrees × (p/180)
    _NODISCARD constexpr inline float ToRadians(const float Degrees) noexcept
    {
        constexpr float PI = 3.14159265358979323846;
        return Degrees * (PI / 180.f);
    }

    // Degrees = Radians × (180/p)
    _NODISCARD constexpr inline float ToDegrees(const float Radians) noexcept
    {
        constexpr float PI = 3.14159265358979323846;
        return Radians * (180.f / PI);
    }
}

#endif //D3D12_HELPER_H_INCLUDED
