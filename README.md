# Golden-Fork

Golden-Fork is iGoldenNinja's Windows graphics measurement project. It publishes the tools and evidence used to investigate native frame pacing, GPU memory pressure and intermittent rendering defects on an RTX 5080.

The December 1 collection contains **460 measured windows across 11 experiments**. The accepted profile improved the warmed outdoor comparison from **10.52 to 12.15 FPS**, with P99 frame time falling from **517.87 to 403.73 ms**. A lighter interior window reached **34.32 FPS**. These are averages for different windows. A single FPS figure would conceal the outdoor stalls.

- [Experiment decisions and test conditions](results/2026-12-01.md)
- [Native timing data](results/native-windows.csv) · [Source file receipts](results/source-receipts.csv) · [Clock validation](results/trace-checks.csv)
- [Windows measurement tools and usage](tools/README.md)

Run the regression and data checks from the repository root with Python 3.

```sh
python -m unittest discover -s tests -v
```

The C and C++ probes come from the team's local measurement runs. The published source reads Windows telemetry through the Windows SDK. The Python checks reproduce the event-pairing and data checks independently of the application being measured.
