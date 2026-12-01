# Windows measurement tools

Build from an x64 Visual Studio Developer Command Prompt with the Windows SDK installed. The CPU and native-clock readers consume an existing DXGI ETW trace. The memory sampler observes a live process on the RTX 5080. Supply the numeric process ID as the second reader argument or the first sampler argument.

```bat
mkdir build
cd build
cl /nologo /O2 /W4 ../tools/present-cpu.c advapi32.lib
cl /nologo /O2 /W4 ../tools/read-present-qpc.c advapi32.lib
cl /nologo /O2 /EHsc /MT /DUNICODE /D_UNICODE ../tools/memory-budget.cpp dxgi.lib
present-cpu.exe capture.etl 1234 converted.csv
read-present-qpc.exe capture.etl 1234 native.csv
python ../tools/verify_presents.py converted.csv native.csv
memory-budget.exe 1234 memory.csv
```

Replace `1234` with the PID that owned the events during collection. Both ETW readers target the 64-bit DXGI Present start and stop payloads seen during these runs. Before using an output for timing, verify clock type 1, a positive performance-counter frequency, successful decoding and zero lost buffers and events. A trace can start or stop inside a call. The Python comparator checks common fields in event order and counts completed, successful, non-test calls separately for each swap chain. It deliberately compares payloads across the two clocks. Event counts alone do not validate the association between a frame and an application marker.

The native-clock reader requests `PROCESS_TRACE_MODE_RAW_TIMESTAMP`. It permits application call brackets and ETW events on a QPC trace to be compared in ticks. The lab observed a changing wall-clock offset, which made projecting already converted FILETIME timestamps back onto QPC unreliable. The CPU reader retains FILETIME and adds the logical processor for migration analysis. The memory sampler writes local and nonlocal budget and usage plus cumulative process eviction bytes once per second. It selects the first NVIDIA adapter whose description contains 5080. Check status columns before interpreting memory samples.

The three source files are the versions used in experiments 07, 10A and 03, respectively (CPU reader, native-clock reader and memory sampler). The small Python comparator and repository regression tests were added for this publication.
