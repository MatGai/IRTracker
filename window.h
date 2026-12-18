#ifndef IRTRACKER_WINDOW_H
#define IRTRACKER_WINDOW_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include <cstdint>

namespace dx12::lib::internal
{
	inline constexpr uint32_t BACK_BUFFER_COUNT = 3;

	struct IrWindow
	{
		// window stuff
		uint32_t viewport_width  = 0;
		uint32_t viewport_height = 0;
		RECT     window_bounds;
		HWND     handle = nullptr;

		const wchar_t name[MAX_PATH];

		bool vsync = true;  // wether present should wait for next verticle refresh  
		bool tearing_supported = false; // for g-sync
		bool fullscreen = false;

		Microsoft::WRL::ComPtr<IDXGISwapChain4>		  swap_chain;						 // presentes rendered frame to window
		Microsoft::WRL::ComPtr<ID3D12Resource>		  backbuffers[BACK_BUFFER_COUNT];	 // tracks backbuffer resource states like textures
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>  rtv_descriptor_heap;				 // where rtv textures are stored ( rtv used to clear back buffer of render and render geometry )

		uint32_t  rtv_descriptor_size;				 // size of descriptor depends on manufacturor ( AMD, Intel, NVidea ) so needs to be offset in correct context
		uint32_t  current_back_buffer_index;		 // stores index of current back buffer ?simple
	};

	[[nodiscard]]
	HRESULT RegisterNativeWindow(
		_In_ HINSTANCE instance
	) noexcept;

	[[nodiscard]]
	HWND
	CreateNativeWindow(
		_In_ HINSTANCE instance,
		_In_ const wchar_t* name,
		_In_ uint32_t width,
		_In_ uint32_t height,
		_Out_ IrWindow*& window
	) noexcept;

	[[nodiscard]]
	IrWindow*
	GetNativeWindow(
		_In_ HWND window_handle
	) noexcept;

	[[nodiscard]]
	bool
	FreeNativeWindow(
		_In_ HWND window_handle
	) noexcept;
}

#endif // !IRTRACKER_WINDOW_H