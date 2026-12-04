# LBYARCH_FINAL

Esleta, Joshua James

This project compares C and x86-64 assembly kernels that compute the Euclidean distance between pairs of 2D points.

## Run

Install Visual Studio 2022 with **Desktop development with C++** and add NASM to `PATH`. Open `LBYARCH_FINAL.sln`, select **Release | x64**, then press **Ctrl+F5**. Choose **1** to run the example and benchmarks.

## Results

Both kernels passed the [assignment example](evidence/example-output.png) and matched at every benchmark size. The assembly kernel was faster in all three runs below. Each time is an average of 30 calls.

| Input size and screenshot | C (ms) | x86-64 (ms) |
| --- | ---: | ---: |
| [2^20](evidence/2%5E20-output.png) | 4.536200 | 2.833660 |
| [2^24](evidence/2%5E24-output.png) | 99.528233 | 51.440260 |
| [2^26](evidence/2%5E26-output.png) | 557.778223 | 264.820560 |

The `2^30` case required 48 GiB. The largest size that fit was `2^26`.

[Video demo](video-demo.mp4)
