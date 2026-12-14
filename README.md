C++ Assignment

This repository contains two C++ programs developed using the Windows API.

Problem 1: Circle Rasterization

- Displays a 20 × 20 grid of points.
- Allows the user to draw a circle using the mouse.
- Highlights grid points that represent the circle boundary in blue.
- Displays the original circle in blue and inner and outer circles in red.
- Drawing a new circle resets the previous selection.

Problem 2: Best-Fit Circle

- Displays a 20 × 20 grid of points.
- Click grid points to select or deselect them.
- Press G to calculate and display the best-fit circle.
- Press C to clear all selected points.
- Uses algebraic least-squares circle fitting with Gaussian elimination.

Technologies Used

- C++
- Windows API (Win32)
- GCC Compiler

How to Compile and Run

Compile Problem 1:

g++ Problem1.cpp -o Problem1.exe -lgdi32 -luser32 -mwindows

Compile Problem 2:

g++ Problem2.cpp -o Problem2.exe -lgdi32 -mwindows

Run the generated ".exe" files on Windows.

Repository Contents

- "Problem1.cpp" – Circle rasterization program.
- "Problem2.cpp" – Best-fit circle program.
