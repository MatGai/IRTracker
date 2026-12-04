#ifndef IRTRACKER_LIB_H
#define IRTRACKER_LIB_H

#include "win.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <D3Dcompiler.h>
#include <DirectXMath.h>
#include <wrl.h>

#include <iostream>
#include <stdint.h>


/*
* Wrapper around RegisterClassExW 
*/
[[nodiscard]]
ATOM  
RegisterWindowClass(
	_In_ HINSTANCE instance,
	_In_ const wchar_t* window_class
);

/*
* Creates a window based on registered class and places it in the middle of the screen
*/
HWND
CreateMainWindow(
	_In_ const wchar_t*  class_name,
	_In_ HINSTANCE		 hinst,
	_In_ const wchar_t*  window_title,
	_In_ uint32_t		 width,
	_In_ uint32_t		 height
);

/*
* 
*/
[[nodiscard]]
HRESULT
InitialiseRenderingDependencies( 
	void 
);

#endif // !IRTRACKER_LIB_H

