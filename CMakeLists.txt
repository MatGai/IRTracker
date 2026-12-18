cmake_minimum_required (VERSION 3.10)
project ( "IRTracker" )

# Force C++20 standard for the project
set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )

# Add source to this project's executable.
add_executable ( IRTracker "entry.cpp"  "win.h" "dx12lib.h" "dx12lib.cpp"   "helpers.h" "window.h" "window.cpp")

# dissables exceptions handling with /Ehs-c- and makes compiler very padentic!
target_compile_options( IRTracker PRIVATE /W4 /WX /EHs-c- )

# needed for msvc stl
target_compile_definitions( IRTracker PRIVATE _HAS_EXCEPTIONS=0 )

target_link_libraries( IRTracker PRIVATE d3d12 dxgi )


# TODO: Add tests and install targets if needed.
