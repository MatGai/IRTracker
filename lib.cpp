#include "lib.h"

#include <algorithm>

//
// https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_defects.html#1012
// Based on the c++ standard, the static keyword is depreciated and only used for backwards comptatbility with C.
// Anonymous namespaces are the standard way to define objects that are used for internal linkage only. 
//
namespace
{
	using namespace Microsoft::WRL;

	constexpr uint8_t BACK_BUFFER_COUNT = 3;

	struct Render
	{
		// d3d12 objects
		ComPtr<ID3D12Device2>	          device;									// d3d12 device for objects and resources
		ComPtr<ID3D12CommandQueue>        command_queue;							// queue for sending stuff to GPU
		ComPtr<IDXGISwapChain4>	          swapchain;								// presentes rendered frame to window
		ComPtr<ID3D12Resource>	          backbuffers[ BACK_BUFFER_COUNT ];			// tracks backbuffer resource states like textures
		ComPtr<ID3D12GraphicsCommandList> commandlist;								// tracks GPU commands in a !!SINGLE THREAD!! on the CPU
		ComPtr<ID3D12CommandAllocator>    command_allocator[ BACK_BUFFER_COUNT ];	// backing memory for GPU commands for command list 
		ComPtr<ID3D12DescriptorHeap>	  rtv_descriptor_heap;						// where rtv textures are stored ( rtv used to clear back buffer of render and render geometry )
		uint32_t						  rtv_descriptor_size;						// size of descriptor depends on manufacturor ( AMD, Intel, NVidea ) so needs to be offset in correct context
		uint32_t						  current_back_buffer_index;				// stores index of current back buffer ?simple?

		// GPU sync stuff
		ComPtr<ID3D12Fence> fence;										// stores fence object
		uint64_t		    fence_value;								// stores next fence value signal
		uint64_t		    frame_fence_values[ BACK_BUFFER_COUNT ];	// used to keep track of fence values that where used to signal command queue
		HANDLE				fence_event;								// used to check if fence has not reached specified value where cpu will then stall

		bool vsync			   = true;  // wether present should wait for next verticle refresh  
		bool tearing_supported = false; // for g-sync
		bool fullscreen		   = false;
		
	};

	Render g_render { };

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

	void 
	GetHardwareAdapter(
		_In_	 IDXGIFactory1*	 base_factory,
		_In_	 IDXGIAdapter1** base_adapter,
		_In_opt_ bool high_performance_adapter = false
	)
	{
		*base_adapter = nullptr;
		
		ComPtr<IDXGIAdapter1> adapter;
		ComPtr<IDXGIFactory6> factory;
		if( SUCCEEDED( base_factory->QueryInterface( IID_PPV_ARGS( &factory ) ) ) )
		{
			//
			// DXGI Factory queries hardware adapters by enumurating available GPU adapters on the system.
			// In this case we use 'EnumAdapterByGpuPrefernce' as it sorts by most powerful first!
			// 
			DXGI_GPU_PREFERENCE gpu_preference = high_performance_adapter == true ? DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE : DXGI_GPU_PREFERENCE_UNSPECIFIED;
			for( size_t adapter_index = 0; 
				 SUCCEEDED( factory->EnumAdapterByGpuPreference(
					 adapter_index, 
					 gpu_preference,
					 IID_PPV_ARGS( &adapter )));
				++adapter_index )
			{
				DXGI_ADAPTER_DESC1 adapater_description;
				adapter->GetDesc1( &adapater_description );

				//
				// get the current adapter description and make sure it is not a software adapter, 
				// meaning it is probably warp. We want actual hardware! 
				//

				if( adapater_description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE )
				{
					continue; 
				}

				//
				// Now we try to initialise the adapter, create device fails if specified feature level not supported.
				//
				if( SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr /*set null to not create a device*/ ) ) )
				{
					break;
				}
			}
		}

		if( adapter.Get() == nullptr )
		{
			//
			// TODO: handle if dxgi version is <1.6 and 'EnumAdapterByGpuPreference' is not supported
			//
			return;
		}

		//
		// 
		//
		*base_adapter = adapter.Detach();
	}
}

[[nodiscard]]
ATOM 
RegisterWindowClass(
	_In_ HINSTANCE instance,
	_In_ const wchar_t* window_class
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

	WNDCLASSEXW window{ };

	window.cbSize = sizeof(WNDCLASSEXW);
	window.style = CS_HREDRAW | CS_VREDRAW;						  // redraw on height/width change https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
	window.lpfnWndProc = &WndProc;								  // pointer to windows procedure for messages 
	window.cbClsExtra = 0;
	window.cbWndExtra = 0;
	window.hInstance = instance;
	window.hIcon = LoadIcon(instance, NULL);;					  // must have valid icon resource
	window.hCursor = LoadCursor(NULL, IDC_ARROW);				  // load default pointer
	window.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);   // background brush colour
	window.lpszMenuName = nullptr;                                // class menus ? ? 
	window.lpszClassName = window_class;                          // name of the window
	window.hIconSm = LoadIcon(instance, NULL);					  // same issue as hIcon, this is for icon name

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
	if ( !class_name || !window_title )
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return nullptr;
	}

	// gets height and width of display monitor
	int32_t screen_width  = GetSystemMetrics(SM_CXSCREEN);
	int32_t screen_height = GetSystemMetrics(SM_CYSCREEN);

	int32_t window_width   = std::min<int32_t>( screen_width,  width );
	int32_t window_height  = std::min<int32_t>( screen_height, height );

	RECT window = {
		0,
		0,
		static_cast<LONG>(window_width),
		static_cast<LONG>(window_height),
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

	window_width  = window.right - window.left;
	window_height = window.bottom - window.top;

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

[[nodiscard]]
HRESULT
InitialiseRenderingDependencies( 
	void 
)
{
	HRESULT result = S_OK;
	uint32_t dxgi_factory_flags = 0;

#ifdef _DEBUG 
	// Enabling debug layer must be done before device creation
	{ 
		ComPtr<ID3D12Debug> debug;
		if( SUCCEEDED( D3D12GetDebugInterface( IID_PPV_ARGS( &debug ) ) ) )
		{
			debug->EnableDebugLayer();
			dxgi_factory_flags |= DXGI_CREATE_FACTORY_DEBUG;
		}
	}
#endif // !_DEBUG

	//
	// Before we query for adapters, DXGI factory must be creates. 
	// DXGI_CREATE_FACTORY_DEBUG enables errors during device creation.
	//

	ComPtr<IDXGIFactory4> factory; 
	result = CreateDXGIFactory2( dxgi_factory_flags, IID_PPV_ARGS( &factory ) );
	if( FAILED(result) )
	{
		return result;
	}

	{
		ComPtr<IDXGIAdapter1> hardware_adapter;
		GetHardwareAdapter(factory.Get(), &hardware_adapter );

		//
		// Feature level 11 is min supported hardware with DX12.
		//

		result = D3D12CreateDevice( hardware_adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS( &g_render.device ));
		if( FAILED(result) )
		{
			return result;
		}
	}

	// 
	// TODO: init command queue
	//

	//
	// TODO: init swap chain
	//

	//
	// TODO: init descriptor heaps
	//

	//
	// TODO: init frame resources
	//

	return result;
}
