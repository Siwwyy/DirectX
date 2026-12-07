//Copyright, Damian Andrysiak 2023, All Rights Reserved.

#include "Win32Proc.h"

#include <windowsx.h>	//for GET_X_LPARAM, LOWORD would break on the negative coordinates a captured drag can report

#include "DebugUI.h"

HWND Win32Proc::hwnd			= nullptr;
POINT Win32Proc::LastMousePos	= {};
bool Win32Proc::bIsRotating		= false;
bool Win32Proc::bIsLeftDown		= false;

int Win32Proc::Run(HINSTANCE hInstance, int nCmdShow, CurrentApp * DX12App)
{
	const std::wstring	WindowTitleStr	= DX12App->GetWindowName();
	const LONG          MaxWidth		= DX12App->GetWindowWidth();
	const LONG          MaxHeight		= DX12App->GetWindowHeight();

	WNDCLASSEX WindowClass{};
	WindowClass.cbSize = sizeof(WNDCLASSEX);
	WindowClass.style = CS_HREDRAW | CS_VREDRAW;
	WindowClass.lpfnWndProc = WindowProc;
	WindowClass.hInstance = hInstance;
	WindowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	WindowClass.lpszClassName = L"D3D12SampleClass";
	RegisterClassEx(&WindowClass);

	RECT WindowRect = { 0, 0, MaxWidth, MaxHeight };
	AdjustWindowRect(&WindowRect, WS_OVERLAPPEDWINDOW, FALSE);

	hwnd = CreateWindow(
		WindowClass.lpszClassName,
		WindowTitleStr.c_str(),
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		WindowRect.right - WindowRect.left,
		WindowRect.bottom - WindowRect.top,
		nullptr,        // We have no parent window.
		nullptr,        // We aren't using menus.
		hInstance,
		DX12App);

	// The renderer draws into a window it does not own, so it is told which one before it builds
	// anything. The same call is what a host with a window of its own makes.
	DX12App->SetWindowHandle(hwnd);

	DX12App->Initialize();

	ShowWindow(hwnd, nCmdShow);

	MSG Msg = {};
	while (Msg.message != WM_QUIT)
	{
		if (PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&Msg);
			DispatchMessage(&Msg);
		}
	}

	DX12App->Destroy();

	// Return this part of the WM_QUIT message to Windows.
	return static_cast<char>(Msg.wParam);
}

LRESULT Win32Proc::WindowProc(HWND hWnd, UINT Message, WPARAM wParam, LPARAM lParam)
{
	CurrentApp* DX12App = reinterpret_cast<CurrentApp*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
	//DXASSERT(DX12App == nullptr, "Can not retrieve app pointer");

	// The debug UI gets first look at every message. When it takes one, the camera must
	// not act on it too, otherwise dragging a slider would also spin the view.
	const bool bUIHandled = DebugUI::HandleWindowMessage(hWnd, Message, wParam, lParam);

	// A drag that began in the view stays the view's until the button is released. The UI has
	// seen the message either way, but it must not keep the end of the drag from the gizmo: a
	// release over the panel would otherwise leave the object stuck to the cursor.
	if (bIsLeftDown && DX12App)
	{
		if (Message == WM_MOUSEMOVE)
		{
			LastMousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			DX12App->OnCursorMove(LastMousePos.x, LastMousePos.y);
			return 0;
		}

		if (Message == WM_LBUTTONUP)
		{
			bIsLeftDown = false;
			ReleaseCapture();
			DX12App->OnLeftButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			return 0;
		}
	}

	if (bUIHandled)
	{
		return 0;
	}

	// create an instance of timer
	//Helpers::Timer timer;
	switch (Message)
	{
	case WM_CREATE:
	{
		// Save the CurrentApp* passed in to CreateWindow.
		const auto pCreateStruct = reinterpret_cast<LPCREATESTRUCT>(lParam);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pCreateStruct->lpCreateParams));
	}
	return 0;


	case WM_KEYDOWN:
	{
		// Typing into a widget should not also drive the camera
		if (!DebugUI::WantsKeyboard())
		{
			DX12App->OnKeyDown(static_cast<UINT8>(wParam));
		}
	}
	return 0;

	case WM_KEYUP:
	{
		DX12App->OnKeyUp(static_cast<UINT8>(wParam));
	}

	return 0;

	// Mouse look | Hold the right button and drag to rotate the camera
	// Selecting | A click picks the object under the cursor, or grabs a handle of the selected one
	case WM_LBUTTONDOWN:
	{
		// Not while the cursor is over a panel, that click belongs to the UI, and not while the
		// camera is being turned either, that drag owns the capture
		if (DX12App && !bIsRotating && !DebugUI::WantsMouse())
		{
			SetCapture(hWnd);
			bIsLeftDown = true;
			DX12App->OnLeftButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		}
	}
	return 0;

	case WM_RBUTTONDOWN:
	{
		// Not while the cursor is over a panel, that click belongs to the UI
		if (DebugUI::WantsMouse())
		{
			return 0;
		}

		// Capture keeps the moves coming even when the drag leaves the window
		SetCapture(hWnd);
		LastMousePos	= { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		bIsRotating		= true;
	}
	return 0;

	case WM_RBUTTONUP:
	{
		ReleaseCapture();
		bIsRotating = false;
	}
	return 0;

	case WM_MOUSEMOVE:
	{
		const POINT MousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };

		if (bIsRotating && DX12App)
		{
			DX12App->OnMouseMove(MousePos.x - LastMousePos.x, MousePos.y - LastMousePos.y);
		}

		// The gizmo lights the handle under the cursor, which needs to know where it is even
		// while no button is down. The renderer ignores it over a panel itself.
		if (DX12App)
		{
			DX12App->OnCursorMove(MousePos.x, MousePos.y);
		}

		// Tracked even while idle, otherwise the first move of a drag would jump
		LastMousePos = MousePos;
	}
	return 0;

	// The client area changed size, also with a width and height of zero when minimized.
	// Everything the renderer sized to the screen follows, see D3D12Renderer::Resize.
	case WM_SIZE:
	{
		if (DX12App)
		{
			DX12App->Resize(static_cast<UINT>(LOWORD(lParam)), static_cast<UINT>(HIWORD(lParam)));
		}
	}
	return 0;

	case WM_PAINT:
	{
		//auto DeltaTime = timer.GetFrameDelta();
		DX12App->Tick(); // Update, then Render
	}
	return 0;

	case WM_CLOSE:
	case WM_DESTROY:
	{
		DX12App->Destroy();
		PostQuitMessage(0);
	}
	return 0;

	default:;
	}
	return DefWindowProc(hWnd, Message, wParam, lParam);
}
