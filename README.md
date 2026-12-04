# LBYARCH_FINAL

This project compares two kernels that compute `Z[i] = sqrt((X1[i] - X2[i])² + (Y1[i] - Y2[i])²)`. [main.c](main.c) contains the C kernel and benchmark driver. [asmfunc.asm](asmfunc.asm) uses XMM registers and the scalar double-precision instructions `MOVSD`, `SUBSD`, `MULSD`, `ADDSD`, and `SQRTSD`.

## Group members

- Esleta, Joshua James 

## Build and run

Requires Windows x64, Visual Studio 2022 with **Desktop development with C++** (MSVC v143 and a Windows SDK), and NASM. [NASM downloads](https://www.nasm.us/)

1. Add the folder containing `nasm.exe` to your Windows `PATH` and restart Visual Studio. Run `nasm -v` in a new terminal to confirm it’s available.
2. Open `LBYARCH_FINAL.sln` and select **Release | x64**. Use **Debug | x64** when stepping through the code.
3. Choose **Build > Build Solution**, then press **Ctrl+F5** to open the menu.

- **1. Example and benchmarks** checks the four assignment answers and runs the timed benchmarks.
- **2. Assignment example only** checks the four assignment answers.
- **3. Manual input** asks for the number of rows, then four space-separated values per row in `X1 X2 Y1 Y2` order. For a quick test, enter `1` for the row count and `0 3 0 4` for the row. Both kernels should print `5.000000000`.

From the repository root, use `x64\Release\LBYARCH_FINAL.exe --example-only` or `x64\Release\LBYARCH_FINAL.exe --manual` to open either mode directly.

## Release x64 timings

Measured on Windows 11 with an AMD Ryzen 7 4800H, MSVC 14.44, and NASM 3.02. Each average covers 30 kernel calls, with setup and checks outside the timed interval. The program prints the first ten distances from both kernels and compares every result within a floating-point tolerance.

| Requested `n` | Actual `n` | C average (ms) | x86-64 average (ms) | x86-64 vs. C |
| --- | --- | ---: | ---: | --- |
| 2²⁰ | 2²⁰ (1,048,576) | 2.172303 | 2.775210 | PASS |
| 2²⁴ | 2²⁴ (16,777,216) | 49.201107 | 63.661097 | PASS |
| 2³⁰ | 2²⁶ (67,108,864) | 216.116643 | 268.032847 | PASS |

The 2³⁰ case requires 48 GiB for the six arrays. The largest size that fit the available memory budget was 2²⁶ (3 GiB). C took 19–23% less time in this run. The Release disassembly shows that MSVC used `SQRTPD` to process two distances at a time, which helps explain the difference.

## Screenshots and video

- [C and x86-64 known-answer checks](evidence/example-c-and-x86-64.jpg)
- [Results and correctness check at 2²⁶](evidence/benchmark-2-pow-26.jpg)
- _Add the screenshot of the first LMS specification at `evidence/first-project-specification.png`._ The first specification applies to every attempt.
- _Add the 5–10 minute video link or links._ Show both source files, Release x64 compilation, and both kernels running.

## Submission

Verify that the instructor can open the GitHub repository and video. One group member submits the GitHub link, and the other gets the partner-grade assignment. Submit the peer evaluation as well.
