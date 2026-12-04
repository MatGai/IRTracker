#include "lib.h"

//
// TODO: cleanup main function
//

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

	ATOM r = RegisterWindowClass(hInstance,  L"hi");
    if (FAILED(r))
    {   
        return -1;
    }

	HWND hwnd = CreateMainWindow(L"hi", hInstance, L"Engine", 1600, 960);

    HRESULT rslt = InitialiseRenderingDependencies();
    if( FAILED( rslt ))
    {
        return -1;
    }

	ShowWindow(hwnd, SW_SHOW);

    MSG message{};

    std::cout << "Hello CMake." << std::endl;

    while (true)
    {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                return static_cast<int>(message.wParam);
            }

            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }

	return 0;
}
