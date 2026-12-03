cmake_minimum_required (VERSION 3.10)
project ( "IRTracker" )

# Force C++20 standard for the project
set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )

# Add source to this project's executable.
add_executable (IRTracker "entry.cpp"  "win.h" "lib.h" "lib.cpp")


# TODO: Add tests and install targets if needed.
