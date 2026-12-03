#include "lib.h"


//
// https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_defects.html#1012
// Based on the c++ standard, the static keyword is depreciated and only used for backwards comptatbility with C.
// Anonymous namespaces are the standard way to define objects that are used for internal linkage only. 
//
namespace
{
	LRESULT
	CALLBACK
	WndProc(
		HWND window,
		UINT message, // https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues#system-defined-messages
		WPARAM wparamter,
		LPARAM lparamter
	)
	{
		switch (message)
		{
			case WM_DESTROY:
			{
				PostQuitMessage(0);
				break;
			}
			default:
			{
				return DefWindowProc(window, message, wparamter, lparamter);
			}
		}

		return 0;
	}
}

[[nodiscard]]
ATOM RegisterWindowClass(
	HINSTANCE instance,
	const wchar_t* window_class
)
{
	if (!window_class)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return 0;
	}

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

	window.cbSize = sizeof(WNDCLASSEXW);
	window.style = CS_HREDRAW | CS_VREDRAW;						  // redraw on height/width change https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
	window.lpfnWndProc = &WndProc;								  // pointer to windows procedure for messages 
	window.cbClsExtra = 0;
	window.cbWndExtra = 0;
	window.hInstance = instance;
	window.hIcon = nullptr;										  // must have valid icon resource
	window.hCursor = LoadCursor(NULL, IDC_ARROW);				  // load default pointer
	window.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);   // background brush colour
	window.lpszMenuName = nullptr;                                // class menus ? ? 
	window.lpszClassName = window_class;                          // name of the window
	window.hIconSm = nullptr;							          // same issue as hIcon, this is for icon name

	return RegisterClassExW(&window);
}

HWND
CreateMainWindow(
	_In_ const wchar_t*  class_name,
	_In_ HINSTANCE		 hinst,
	_In_ const wchar_t*  window_title,
	_In_ uint32_t		 width,
	_In_ uint32_t		 height
)
{
	if (!class_name || !window_title)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return nullptr;
	}

	// gets height and width of display monitor
	int32_t screen_width = ::GetSystemMetrics(SM_CXSCREEN);
	int32_t screen_height = ::GetSystemMetrics(SM_CYSCREEN);

	RECT window = {
		0,
		0,
		(LONG)width,
		(LONG)height,
	};
	// tells windows window can be minimised, maximised has thic-thrame
	if (
		!AdjustWindowRectExForDpi(
			&window,
			WS_OVERLAPPEDWINDOW,
			FALSE,
			0,
			GetDpiForSystem() 
		)
	   )
	{
		return nullptr;
	}

	int32_t window_width = window.right - window.left;
	int32_t window_height = window.bottom - window.top;

	int32_t windowx = std::max<int32_t>(0, (screen_width - window_width) / 2);
	int32_t windowy = std::max<int32_t>(0, (screen_height - window_height) / 2);

	//HWND WINAPI CreateWindowExW(
	HWND hwnd = CreateWindowExW(
		NULL,				  //	_In_ DWORD dwExStyle,	
		class_name,		      //	_In_opt_ LPCWSTR lpClassName,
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
