#include <windows.h>
#include <dxgi1_4.h>
#include <d3dkmthk.h>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
using Query = NTSTATUS(APIENTRY*)(const D3DKMT_QUERYSTATISTICS*);
int wmain(int argc, wchar_t **argv) {
    if (argc != 3) return 2;
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | SYNCHRONIZE, FALSE, wcstoul(argv[1],nullptr,10));
    if (!process) return 3;
    IDXGIFactory1 *factory=nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return 4;
    DXGI_ADAPTER_DESC1 desc={}; bool found=false;
    for (UINT i=0;;++i) {
        IDXGIAdapter1 *adapter=nullptr;
        if (factory->EnumAdapters1(i,&adapter)!=S_OK) break;
        HRESULT hr=adapter->GetDesc1(&desc); adapter->Release();
        if (SUCCEEDED(hr) && desc.VendorId==0x10de && wcsstr(desc.Description,L"5080")) { found=true;break; }
    }
    factory->Release();
    if (!found) return 5;
    HMODULE mod=LoadLibraryW(L"gdi32.dll");
    auto query=mod ? reinterpret_cast<Query>(GetProcAddress(mod,"D3DKMTQueryStatistics")) : nullptr;
    if (!query) return 6;
    FILE *out=nullptr;
    if (_wfopen_s(&out,argv[2],L"w") || !out) return 7;
    fprintf(out,"utc,local_status,local_budget_bytes,local_usage_bytes,nonlocal_status,nonlocal_budget_bytes,nonlocal_usage_bytes,adapter_status,process_evicted_bytes\n");
    while (WaitForSingleObject(process,0)==WAIT_TIMEOUT) {
        SYSTEMTIME t;GetSystemTime(&t);
        fprintf(out,"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
        for (int group=0;group<2;++group) {
            D3DKMT_QUERYSTATISTICS q={};q.AdapterLuid=desc.AdapterLuid;q.hProcess=process;
            q.Type=D3DKMT_QUERYSTATISTICS_PROCESS_SEGMENT_GROUP;
            q.QueryProcessSegmentGroup=static_cast<D3DKMT_MEMORY_SEGMENT_GROUP>(group);
            auto code=query(&q);fprintf(out,",%ld",code);
            if (code>=0) {auto &v=q.QueryResult.ProcessSegmentGroupInformation;fprintf(out,",%llu,%llu",v.Budget,v.Usage);}
            else fprintf(out,",,");
        }
        D3DKMT_QUERYSTATISTICS q={};q.AdapterLuid=desc.AdapterLuid;q.hProcess=process;q.Type=D3DKMT_QUERYSTATISTICS_PROCESS_ADAPTER;
        auto code=query(&q);fprintf(out,",%ld,",code);
        if (code>=0) fprintf(out,"%llu",q.QueryResult.ProcessAdapterInformation.CommitmentData.TotalBytesEvictedFromProcess);
        fputc('\n',out);fflush(out);
        if (WaitForSingleObject(process,1000)!=WAIT_TIMEOUT) break;
    }
    fclose(out);CloseHandle(process);FreeLibrary(mod);return 0;
}
