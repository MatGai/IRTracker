#include "dx12lib.h"
#include "window.h"

#include <algorithm>
#include <array>
#include <optional>

//
// https://www.open-std.org/jtc1/sc22/wg21/docs/cwg_defects.html#1012
// Based on the c++ standard, the static keyword is depreciated and only used for backwards comptatbility with C.
// Anonymous namespaces are the standard way to define objects that are used for internal linkage only. 
//
namespace
{
	using namespace dx12::lib::internal;
	using namespace Microsoft::WRL;

#define RETURN_IF_FAILED( result )  \
	do                              \
	{								\
		HRESULT hr__ = (result);    \
		if( FAILED( (hr__) ) )		\
		{							\
			return (hr__);			\
		}							\
	} while (false)                 

	// for now have same number of frames that will be queued to gpu aswell as backbuffers in the swap chain
	// this is good enough most of the time, but certain cases may want more frames to be queues than back buffers. 
	// this needs to be balanced, as too many frames being queued can increase latency
	constexpr size_t BACK_BUFFER_COUNT = 3;
	constexpr size_t MAX_WINDOW_COUNT  = 8;

	constexpr wchar_t WINDOW_CLASS_NAME[MAX_PATH] = L"IRTRACKER\0";

	struct Render
	{
		// d3d12 objects
		ComPtr<ID3D12CommandQueue>        command_queue;							// queue for sending stuff to GPU
		ComPtr<ID3D12GraphicsCommandList> commandlist;								// tracks GPU commands in a !!SINGLE THREAD!! on the CPU
		ComPtr<ID3D12CommandAllocator>    command_allocator[ BACK_BUFFER_COUNT ];	// backing memory for GPU commands for command list 

		// GPU sync stuff
		ComPtr<ID3D12Fence> fence;										// stores fence object
		uint64_t		    fence_value;								// stores next fence value signal
		uint64_t		    frame_fence_values[ BACK_BUFFER_COUNT ];	// used to keep track of fence values that where used to signal command queue
		HANDLE				fence_event;								// used to check if fence has not reached specified value where cpu will then stall

		bool use_warp_device   = false; // software adapter when no present GPU
	};

	// 
	struct CommandQueue
	{

	};

	struct IrApp
	{
		HINSTANCE instance;

		std::array<std::optional<IrWindow>, MAX_WINDOW_COUNT> windows;

		ComPtr<ID3D12Device2> device; // global d3d12 device for objects and resources
	};

	Render	g_render { };
	IrApp	g_app	{ };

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

				std::wcout << adapater_description.Description << std::endl;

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

	void
	SetWindowTopMostZ(
		_In_ bool set_top_most,
		_In_ HWND window_handle
	)
	{
		RECT rect;
		GetWindowRect( window_handle, &rect );

		SetWindowPos(
			window_handle,
			(set_top_most) ? HWND_TOPMOST : HWND_NOTOPMOST,
			rect.left,
			rect.top,
			rect.right - rect.left,
			rect.bottom - rect.top,
			SWP_FRAMECHANGED | SWP_NOACTIVATE
		);
	}


}


[[nodiscard]]
HWND
CreateRenderWindow(
	_In_ const wchar_t* window_name,
	_In_ uint32_t	    window_width,
	_In_ uint32_t       window_height,
	_In_opt_ bool		vsync = false
)
{
	
}

[[nodiscard]]
HRESULT
InitialiseRenderingDependencies( 
	HWND window_handle 
)
{
	HRESULT  result = S_OK;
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
	// Before we query for adapters, DXGI factory must be created.
	// DXGI_CREATE_FACTORY_DEBUG enables errors during device creation.
	//

	ComPtr<IDXGIFactory6> factory; 
	RETURN_IF_FAILED(CreateDXGIFactory2(dxgi_factory_flags, IID_PPV_ARGS(&factory)));
	//
	// TODO: query warp adapters
	//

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

#ifdef _DEBUG
	{
		ComPtr<ID3D12InfoQueue> info_queue;
		if (SUCCEEDED(g_render.device.As(&info_queue)))
		{
			// for DX12 debugging!
			info_queue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE );
			info_queue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_ERROR,      TRUE );
			info_queue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_WARNING,    TRUE );
		}

		// fitler out any debug messages that would just be annoying

		// Suppress whole categories of messages
		//D3D12_MESSAGE_CATEGORY categories[] = {};

		// Suppress messages based on their severity level
		D3D12_MESSAGE_SEVERITY severities[] =
		{
			//suppress information messages
			D3D12_MESSAGE_SEVERITY_INFO
		};

		// Suppress invididual messages based on their ids
		D3D12_MESSAGE_ID deny_ids[] =
		{
			D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE, //suppress message of unoptimised clear colour
			D3D12_MESSAGE_ID_MAP_INVALID_NULLRANGE,	// supress when a frame is captured by a debugger
			D3D12_MESSAGE_ID_UNMAP_INVALID_NULLRANGE // supress when a frame is captured by a debugger
		};

		D3D12_INFO_QUEUE_FILTER filter  = {};
		//filter.DenyList.NumCategories = _countof( categories );
		//filter.DenyList.pCategoryList = categories;
		filter.DenyList.NumSeverities   = _countof(severities);
		filter.DenyList.pSeverityList   = severities;
		filter.DenyList.NumIDs		    = _countof(deny_ids);
		filter.DenyList.pIDList         = deny_ids;

		RETURN_IF_FAILED( info_queue->PushStorageFilter(&filter) );
	}
#endif // !_DEBUG

	D3D12_COMMAND_QUEUE_DESC queue_description = { };
	queue_description.Type	   = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queue_description.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	queue_description.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
	queue_description.NodeMask = 0;

	RETURN_IF_FAILED( g_render.device->CreateCommandQueue( &queue_description, IID_PPV_ARGS( &g_render.command_queue ) ) );

	DXGI_SWAP_CHAIN_DESC1 swap_chain_description = { };

	swap_chain_description.Width  = g_render.viewport_width;
	swap_chain_description.Height = g_render.viewport_height;
	swap_chain_description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swap_chain_description.Stereo = false;						// for seperate left/right eye views. I think this is for VR. 
	swap_chain_description.SampleDesc = { 1, 0 };				// multi-sample... not supported on flip-model;
	swap_chain_description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swap_chain_description.BufferCount = BACK_BUFFER_COUNT;
	swap_chain_description.Scaling = DXGI_SCALING_STRETCH;
	swap_chain_description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swap_chain_description.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;

	//
	// TODO: check for tearing support, it is recommened to always have it enabled on supported systems. 
	//
	swap_chain_description.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

	ComPtr<IDXGISwapChain1> swap_chain;

	//
	// DXGI does not allow swap chain to traget a window which as fullscreen styles (no boarder + topmost)
	// so remove topmost for creating the swapchain
	//
	bool prev_is_fullscreen = g_render.fullscreen;
	if ( prev_is_fullscreen )
	{
		SetWindowTopMostZ( false );
	}

	RETURN_IF_FAILED(factory->CreateSwapChainForHwnd(
		g_render.command_queue.Get(), // need a queue for swap chain to force a flush
		g_render.window_handle,
		&swap_chain_description,
		nullptr,
		nullptr,
		&swap_chain
	));

	if ( prev_is_fullscreen )
	{
		SetWindowTopMostZ( true );
	}

	//
	// With tearing spport we must handle alt+enter rather than letting DXGI do it.
	//
	RETURN_IF_FAILED( factory->MakeWindowAssociation( g_render.window_handle, DXGI_MWA_NO_ALT_ENTER ) );
	RETURN_IF_FAILED( swap_chain.As( &g_render.swap_chain ) );

	{
		D3D12_DESCRIPTOR_HEAP_DESC heap_descriptor = {  };
		heap_descriptor.NumDescriptors = BACK_BUFFER_COUNT; // see desc of BACK_BUFFER_COUNT
		heap_descriptor.Type  = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		heap_descriptor.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		RETURN_IF_FAILED( g_render.device->CreateDescriptorHeap( &heap_descriptor, IID_PPV_ARGS( &g_render.rtv_descriptor_heap ) ) ); 
		g_render.rtv_descriptor_size = g_render.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV); // RTV heap sizes vary between gpus
	}

	{
		D3D12_CPU_DESCRIPTOR_HANDLE handle = g_render.rtv_descriptor_heap->GetCPUDescriptorHandleForHeapStart();
		for ( size_t index = 0; index < BACK_BUFFER_COUNT; index++ )
		{
			RETURN_IF_FAILED( g_render.swap_chain->GetBuffer( index, IID_PPV_ARGS( &g_render.backbuffers[index] ) ) );
			g_render.device->CreateRenderTargetView( g_render.backbuffers[index].Get( ), nullptr, handle );		
			handle.ptr += g_render.rtv_descriptor_size; // ofset into next descriptor handle by its size

			RETURN_IF_FAILED( g_render.device->CreateCommandAllocator( D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS( &g_render.command_allocator[index] ) ) ); 
		}
	}

	g_render.current_back_buffer_index = g_render.swap_chain->GetCurrentBackBufferIndex();

	return S_OK;
}

[[nodiscard]]
HRESULT
InitialiseRenderingAssets(
	void
)
{

	{
		RETURN_IF_FAILED(
			g_render.device->CreateCommandList(
				0,
				D3D12_COMMAND_LIST_TYPE_DIRECT,
				g_render.command_allocator[g_render.current_back_buffer_index].Get(),
				nullptr,
				IID_PPV_ARGS(&g_render.commandlist)
			)
		);

		// close whilst not presenting
		RETURN_IF_FAILED(g_render.commandlist->Close());
	}

	{
		RETURN_IF_FAILED(g_render.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_render.fence)));

		g_render.fence_value = 0;
		g_render.fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);

		if (!g_render.fence_event)
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}
	}
}