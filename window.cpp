#include "window.h"

#include <optional>
#include <array>

namespace
{
	using namespace dx12::lib::internal;
	using namespace Microsoft::WRL;

	constexpr size_t  MAX_WINDOW_COUNT = 16;
	constexpr wchar_t WINDOW_CLASS_NAME[] = L"IRTRACKERWINDOW\0";

	std::array< std::optional<IrWindow>, MAX_WINDOWS> g_windows{ };


	[[nodiscard]]
	std::optional<IrWindow>* GetUnallocatedWindow(
		void
	) noexcept
	{
		for (std::optional<IrWindow>& window : g_windows)
		{
			if (!window)
			{
				return &window;
			}
		}
		return nullptr;
	}

	void 
	UpdateWindowBounds(
		IrWindow& window
	) noexcept
	{

	}

	LRESULT
	CALLBACK
	WndProc(
		HWND handle,
		UINT message, // https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues#system-defined-messages
		WPARAM wparamter,
		LPARAM lparamter
	) noexcept
	{
		//
		// TODO: better manage window not being initialised, currently relying on WM_NCCREATE to always work
		//
		IrWindow* window = reinterpret_cast<IrWindow*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
		switch (message)
		{
			case WM_NCCREATE:
			{ // message first sent on window creation, lparam holds CREATESTRUCTW, which holds our window ptr...
				CREATESTRUCTW* create = reinterpret_cast<CREATESTRUCTW*>(lparamter);
				window = static_cast<IrWindow*>(create->lpCreateParams);
				window->handle = handle;

				SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));

				return 1;
			}
			case WM_SIZE:
			{
				window->viewport_width = LOWORD(lparamter);
				window->viewport_height = HIWORD(lparamter);
				return 0;
			}
			case WM_DESTROY:
			{
				PostQuitMessage(0);
				break;
			}
			default:
			{
				return DefWindowProc(handle, message, wparamter, lparamter);
			}
		}

		return DefWindowProc(handle, message, wparamter, lparamter);
	}

}

[[nodiscard]]
HRESULT
dx12::lib::internal::RegisterNativeWindow(
	_In_ HINSTANCE instance
) noexcept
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

	WNDCLASSEXW window_class{};

	window_class.cbSize = sizeof(WNDCLASSEXW);
	window_class.style = CS_HREDRAW | CS_VREDRAW;						// redraw on height/width change https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
	window_class.lpfnWndProc = &WndProc;								// pointer to windows procedure for messages 
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = instance;
	window_class.hIcon = LoadIcon(instance, NULL);;				// must have valid icon resource
	window_class.hCursor = LoadCursor(NULL, IDC_ARROW);					// load default pointer
	window_class.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);   // background brush colour
	window_class.lpszMenuName = nullptr;                                // class menus ? ? 
	window_class.lpszClassName = WINDOW_CLASS_NAME;                     // name of the window
	window_class.hIconSm = LoadIcon(instance, NULL);				// same issue as hIcon, this is for icon name

	if ( !RegisterClassExW(&window_class) )
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

	return S_OK;
}


[[nodiscard]]
HWND
dx12::lib::internal::CreateNativeWindow(
	_In_ HINSTANCE instance,
	_In_ const wchar_t* name,
	_In_ uint32_t width,
	_In_ uint32_t height,
	_Out_opt_ IrWindow*& window
) noexcept
{
	IrWindow* free_window = GetUnallocatedWindow();
	if (free_window == nullptr)
	{
		SetLastError(ERROR_NO_SYSTEM_RESOURCES);
		return nullptr;
	}

	if (!name || wcsnlen_s(name, MAX_PATH) == MAX_PATH)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return nullptr;
	}

	// gets height and width of display monitor
	int32_t screen_width = GetSystemMetrics(SM_CXSCREEN);
	int32_t screen_height = GetSystemMetrics(SM_CYSCREEN);

	int32_t calculated_width = std::min<int32_t>(screen_width, width);
	int32_t calculated_height = std::min<int32_t>(screen_height, height);

	RECT window_bounds = {
		0,
		0,
		static_cast<LONG>(width),
		static_cast<LONG>(height),
	};

	// tells windows window can be minimised, maximised has thic-thrame
	if (
		!AdjustWindowRectExForDpi(
			&window_bounds,
			WS_OVERLAPPEDWINDOW,
			FALSE,
			0,
			GetDpiForSystem()
		)
		)
	{
		return nullptr;
	}

	width = window_bounds.right - window_bounds.left;
	height = window_bounds.bottom - window_bounds.top;

	int32_t windowx = std::max<int32_t>(0, (screen_width - width) / 2);
	int32_t windowy = std::max<int32_t>(0, (screen_height - height) / 2);

	//HWND WINAPI CreateWindowExW(
	HWND hwnd = CreateWindowExW(
		NULL,					//	_In_ DWORD dwExStyle,	
		WINDOW_CLASS_NAME,		//	_In_opt_ LPCWSTR lpClassName,
		name,					//	_In_opt_ LPCWSTR lpWindowName,
		WS_OVERLAPPEDWINDOW,	//	_In_ DWORD dwStyle,
		windowx,				//	_In_ INT X,
		windowy,				//	_In_ INT Y,
		width,					//	_In_ INT nWidth,
		height,					//	_In_ INT nHeight,
		NULL,					//	_In_opt_ HWND hWndParent,
		NULL,					//	_In_opt_ HMENU hMenu,
		instance,				//	_In_opt_ HINSTANCE hInstance,
		NULL					//	_In_opt_ LPVOID lpParam
	);
	// );

	RECT client{};
	if (GetClientRect(hwnd, &client))
	{
		window->viewport_width = static_cast<uint32_t>(client.right - client.left);
		window->viewport_height = static_cast<uint32_t>(client.bottom - client.top);
		window->window_bounds = client;
	}

	return hwnd;
}

IrWindow*
dx12::lib::internal::GetNativeWindow(
	_In_ HWND window_handle
) noexcept
{

	if (g_windows.empty())
	{
		return nullptr;
	}

	for ( std::optional<IrWindow>& window : g_windows )
	{
		if ( window && window->handle == window_handle )
		{
			return &*window;
		}
	}

	return nullptr;
}

bool
dx12::lib::internal::FreeNativeWindow(
	_In_ HWND window_handle
) noexcept
{
	IrWindow* window = GetNativeWindow( window_handle );
	if ( window == nullptr )
	{
		return false;
	}

	return DestroyWindow( window_handle );
}