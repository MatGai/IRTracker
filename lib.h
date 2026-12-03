#ifndef IRTRACKER_LIB_H
#define IRTRACKER_LIB_H

#include "win.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include <iostream>
#include <stdint.h>

[[nodiscard]]
ATOM RegisterWindowClass(
	HINSTANCE instance,
	const wchar_t* window_class
);

HWND
CreateMainWindow(
	_In_ const wchar_t* class_name,
	_In_ HINSTANCE		 hinst,
	_In_ const wchar_t* window_title,
	_In_ uint32_t		 width,
	_In_ uint32_t		 height
);

#endif // !IRTRACKER_LIB_H

