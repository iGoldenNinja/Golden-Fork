#define UNICODE
#define _UNICODE
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static ULONG wanted;
static FILE *out;
static const GUID dxgi = {0xca11c036, 0x0102, 0x4a2d, {0xa6,0xad,0xf0,0x3c,0xfe,0xd5,0xd3,0xc9}};
static void WINAPI visit(EVENT_RECORD *e) {
    if (e->EventHeader.ProcessId != wanted || memcmp(&e->EventHeader.ProviderId,&dxgi,sizeof(dxgi))) return;
    unsigned id=e->EventHeader.EventDescriptor.Id;
    unsigned cpu=(e->EventHeader.Flags & EVENT_HEADER_FLAG_PROCESSOR_INDEX) ? e->BufferContext.ProcessorIndex : e->BufferContext.ProcessorNumber;
    if (id!=178 && id!=179) return;
    uint64_t chain=0; uint32_t value=0;
    if(id==178 && e->UserDataLength>=16) {
        memcpy(&chain,e->UserData,8); memcpy(&value,(char*)e->UserData+12,4);
    } else if(id==179 && e->UserDataLength>=4) {
        memcpy(&value,e->UserData,4);
    } else return;
    fprintf(out,"%lld,%lu,%u,%llu,%u,%u\n",e->EventHeader.TimeStamp.QuadPart,e->EventHeader.ThreadId,id,(unsigned long long)chain,value,cpu);
}
int wmain(int argc,wchar_t **argv) {
    if(argc!=4) return 2;
    wanted=wcstoul(argv[2],0,10);
    if(_wfopen_s(&out,argv[3],L"wb")||!out) return 3;
    fputs("filetime_100ns,thread_id,event,chain,flags_or_hresult,processor\n",out);
    EVENT_TRACE_LOGFILEW file={0};file.LogFileName=argv[1];file.ProcessTraceMode=PROCESS_TRACE_MODE_EVENT_RECORD;file.EventRecordCallback=visit;
    TRACEHANDLE trace=OpenTraceW(&file);
    if(trace==INVALID_PROCESSTRACE_HANDLE){fprintf(stderr,"OpenTrace %lu\n",GetLastError());return 4;}
    ULONG rc=ProcessTrace(&trace,1,0,0);CloseTrace(trace);fclose(out);
    printf("ProcessTrace status %lu; buffers lost %lu; events lost %lu\n",rc,file.LogfileHeader.BuffersLost,file.EventsLost);
    return rc==ERROR_SUCCESS?0:5;
}
