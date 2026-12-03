#include "win.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include <iostream>
#include <stdint.h>

LRESULT
CALLBACK
WndProc(
	HWND window,
	UINT message, // https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues#system-defined-messages
	WPARAM wparamter,
	LPARAM lparamter
)
{
	switch ( message )
	{
		case WM_DESTROY:
		{
			PostQuitMessage( 0 );
			break;
		}
		default:
		{
			return DefWindowProc(window, message, wparamter, lparamter);
		}
	}

	return 0;
}

void 
RegisterWindowClass(
	_In_ HINSTANCE instance,
	_In_ const wchar_t* window_name
)
{
	//typedef struct tagWNDCLASSEXW {
	//	UINT        cbSize;
	//	UINT        style;
	//	WNDPROC     lpfnWndProc;
	//	INT         cbClsExtra;
	//	INT         cbWndExtra;
	//	HINSTANCE   hInstance;
	//	HICON       hIcon;
	//	HCURSOR     hCursor;
	//	HBRUSH      hbrBackground;
	//	LPCWSTR     lpszMenuName;
	//	LPCWSTR     lpszClassName;
	//	HICON       hIconSm;
	//} WNDCLASSEXW, * PWNDCLASSEXW;

	WNDCLASSEXW window = { 0 };

	window.cbSize        = sizeof(WNDCLASSEXW);
	window.style	     = CS_HREDRAW | CS_VREDRAW;				 // redraw on height/width change https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
	window.lpfnWndProc   = &WndProc;							 // pointer to windows procedure for messages 
	window.cbClsExtra    = 0;
	window.cbWndExtra    = 0;
	window.hInstance     = instance;
	window.hIcon	     = nullptr;								 // must have valid icon resource
	window.hCursor       = LoadCursor( NULL, IDC_ARROW );        // load default pointer
	window.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);  // background brush colour
	window.lpszMenuName  = nullptr;                              // class menus ? ? 
	window.lpszClassName = window_name;                          // name of the window
	window.hIconSm		 = nullptr;							     // same issue as hIcon, this is for icon name

	RegisterClassExW(&window);
}

HWND
CreateMainWindow(
	_In_ const wchar_t* window_name,
	_In_ HINSTANCE	  hinst,
	_In_ const wchar_t* window_title,
	_In_ uint32_t		  width,
	_In_ uint32_t		  height
)
{
	// gets height and width of display monitor
	int32_t screen_width  = ::GetSystemMetrics(SM_CXSCREEN);
	int32_t screen_height = ::GetSystemMetrics(SM_CYSCREEN);

	RECT window = {
		0,
		0,
		(LONG)width,
		(LONG)height,
	};
	// tells windows window can be minimised, maximised has thic-thrame
	AdjustWindowRectExForDpi(&window, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem() );

	int32_t window_width  = window.right - window.left;
	int32_t window_height = window.bottom - window.top;

	int32_t windowx = std::max<int32_t>(0, (screen_width - window_width) / 2);
	int32_t windowy = std::max<int32_t>(0, (screen_height - window_height) / 2);

	//HWND WINAPI CreateWindowExW(
	HWND hwnd = CreateWindowExW(
		NULL,				  //	_In_ DWORD dwExStyle,	
		window_name,		  //	_In_opt_ LPCWSTR lpClassName,
		window_title,		  //	_In_opt_ LPCWSTR lpWindowName,
		WS_OVERLAPPEDWINDOW,  //	_In_ DWORD dwStyle,
		windowx,			  //	_In_ INT X,
		windowy,			  //	_In_ INT Y,
		window_width,		  //	_In_ INT nWidth,
		window_height,		  //	_In_ INT nHeight,
		NULL,				  //	_In_opt_ HWND hWndParent,
		NULL,				  //	_In_opt_ HMENU hMenu,
		hinst,				  //	_In_opt_ HINSTANCE hInstance,
		NULL				  //	_In_opt_ LPVOID lpParam
	);
	// );

	return hwnd;
}

int32_t
WINAPI
main(
	void
)
{

	// 
	// We are taking control of the scaling of the window. This allows to natively work with physical pixels.
	// Need to handle moving monitor between different screens as DPI can differ.
	// 
	SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	HMODULE hInstance = GetModuleHandle(nullptr);

	RegisterWindowClass(hInstance, L"hi");
	HWND hwnd = CreateMainWindow(L"hi", hInstance, L"Engine", 1920, 1080);

	ShowWindow(hwnd, SW_SHOW);

	MSG message = {};
	while (message.message != WM_QUIT)
	{
		if (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&message);
			DispatchMessage(&message);
		}

		Sleep(25);
	};


	std::cout << "Hello CMake." << std::endl;
	return 0;
}
