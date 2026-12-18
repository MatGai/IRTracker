/**
* Library used to interface with directx 12, such as initialising devices/objects/lists, compilishing shaders, synchronisiation etc...

*/
#ifndef IRTRACKER_DX12LIB_H
#define IRTRACKER_DX12LIB_H

#include "win.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <D3Dcompiler.h>
#include <DirectXMath.h>

#include <wrl.h>
#include <iostream>
#include <stdint.h>

/*
*	Registers and creates a window, optionally returning the window handle, which will be null if 
*	window creation fails
*/
[[nodiscard]]
HWND
CreateRenderWindow(
	_In_ const wchar_t* window_name,
	_In_ uint32_t	    window_width,
	_In_ uint32_t       window_height,
	_In_opt_ bool		vsync = false
);

[[nodiscard]]
HRESULT
ResizeRenderWindow(
	_In_ HWND	  window_handle,
	_In_ uint32_t window_width,
	_In_ uint32_t window_height,
	_In_opt_ bool fullscreen = false
);

/*
* Inits the render pipeline, so command queue, swap chain render target vewis, command alloactor etc... 
* If any initialisation fails, it returns the error of the failed componenet.
*/
[[nodiscard]]
HRESULT
InitialiseRenderingDependencies(
	HWND window_handle
);


/*
* Inits root signautres, compiles shaders, creates vertex input layout etc..
*/
[[nodiscard]]
HRESULT
InitialiseRenderingAssets(
	HWND window_handle
);

#endif // !IRTRACKER_DX12LIB_H

