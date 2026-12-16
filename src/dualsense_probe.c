/* VI DualSense Audio - experimental prototype 0.0.14. In-process experimental patches.
   Minimal Win64 declarations so it can also build without a Windows SDK. */
typedef unsigned char U8; typedef unsigned short U16; typedef unsigned int U32;
typedef int I32; typedef unsigned long long U64; typedef long long I64;
typedef void *P; typedef U16 W; typedef const W *CW; typedef I32 HR;
#define API __declspec(dllimport)
#define OK(x) ((x)>=0)
#define BAD ((P)(I64)-1)
#define NULL ((P)0)
#define LOAD(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
#define STORE(p,x) __atomic_store_n((p),(x),__ATOMIC_RELEASE)
#define ADD(p,x) __atomic_fetch_add((p),(x),__ATOMIC_RELAXED)
#include "sync_math.h"
typedef struct {U32 a; U16 b,c; U8 d[8];} GUID;
API P CreateFileW(CW,U32,U32,P,U32,U32,P);
API I32 WriteFile(P,const void*,U32,U32*,P);
API I32 CloseHandle(P); API U32 GetLastError(void);
API P GetStdHandle(U32); API U32 GetModuleFileNameW(P,W*,U32); API I32 DisableThreadLibraryCalls(P);
API P CreateThread(P,U64,U32(*)(P),P,U32,U32*); API void Sleep(U32);
API P GetCurrentProcess(void); API I32 ReadProcessMemory(P,const void*,P,U64,U64*);
API I32 GetModuleHandleExW(U32,CW,P*); API void ExitProcess(U32);
API I32 WideCharToMultiByte(U32,U32,CW,I32,char*,I32,const char*,I32*);
API U64 GetTickCount64(void);
API U32 GetPrivateProfileIntW(CW,CW,I32,CW);
API U32 GetPrivateProfileStringW(CW,CW,CW,W*,U32,CW);
API I32 WritePrivateProfileStringW(CW,CW,CW,CW);
API P CreateEventW(P,I32,I32,CW); API U32 WaitForSingleObject(P,U32);
API P AvSetMmThreadCharacteristicsW(CW,U32*); API I32 AvRevertMmThreadCharacteristics(P);
typedef struct {P base,allocation; U32 allocationProtect; U16 partition; U16 pad; U64 size; U32 state,protect,type,pad2;} MBI;
API U64 VirtualQuery(const void*,MBI*,U64);
API HR CoInitializeEx(P,U32); API void CoUninitialize(void);
API HR CoCreateInstance(const GUID*,P,U32,const GUID*,P*); API void CoTaskMemFree(P); API HR PropVariantClear(P);
API void HidD_GetHidGuid(GUID*); API U8 HidD_GetAttributes(P,P);
API U8 HidD_GetPreparsedData(P,P*); API U8 HidD_FreePreparsedData(P); API I32 HidP_GetCaps(P,P);
API U8 HidD_SetOutputReport(P,P,U32);
API P SetupDiGetClassDevsW(const GUID*,CW,P,U32); API I32 SetupDiEnumDeviceInterfaces(P,P,const GUID*,U32,P);
API I32 SetupDiGetDeviceInterfaceDetailW(P,P,P,U32,U32*,P); API I32 SetupDiDestroyDeviceInfoList(P);
static P logfile=BAD, self, console; static W path[1024];
static U32 gain_percent=200, hardware_volume=180;
static U32 prebuffer_ms=40, render_target_ms=40, legacy_buffering=0;
/* OutputMode: 0 controller, 1 both, 2 main speakers. */
U32 output_mode=0, route_on=0;
U32 tv_sent=0, tv_suppressed=0;
U32 police_scanner=1, radio_seen=0, radio_redirected=0;
static U32 radio_installed=0, lookup6=0, lookup2=0;
U64 radio_return=0;
static U32 clarity=0, compression=0, config_ready=0;
static U32 hotkey=122, hotkey_ctrl=0;
static U32 adaptive_sync=0, connection_profile=0, sync_permille=1000, live_queue_ms=0;
#include "survey_labels.h"
static U32 survey_state,survey_phase,survey_remaining,survey_cmd,survey_available;
static U32 survey_mode,survey_run_mode,survey_tag=1,survey_current_tag;
static U32 trace_type=0, rec_request=0, rec_state=0, rec_result=0;
/* rec_state: 0 idle, 1 recording, 2 saving. A result is published after all I/O. */
static W ini_path[1024];
#define DEVICE_MAX 8u
/* Slots never move or get reused during a process lifetime. IDs are immutable after publication. */
static struct {W id[512]; char name[256]; U32 named;} devices[DEVICE_MAX];
static U32 device_count, current_candidates, device_choice, device_active, reconnect_gen, auto_retry=1, marker, marker_seen;
static int weq(CW a,CW b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static U32 device_slot(CW id,CW name){
 U32 n=0;while(n<511&&id[n])n++;if(id[n])return 0;
 U32 count=LOAD(&device_count),i=0;for(;i<count;i++)if(weq(devices[i].id,id))break;
 if(i==count){if(i>=DEVICE_MAX)return 0;for(U32 j=0;j<=n;j++)devices[i].id[j]=id[j];}
 if(name&&!LOAD(&devices[i].named)&&WideCharToMultiByte(65001,0,name,-1,devices[i].name,256,NULL,NULL))STORE(&devices[i].named,1);
 if(i==count)STORE(&device_count,count+1);return i+1;
}

static void zero(void *p,U64 n){volatile U8 *x=p;while(n--)*x++=0;}
static U32 slen(const char*s){U32 n=0;while(s[n])n++;return n;}
/* Periodic stats are buffered so that MMCSS thread makes one write, not dozens. */
static char log_batch[8192];static U32 log_batch_len;static int log_batch_on;
static void logstr(const char*s){U32 n,len=slen(s);if(log_batch_on&&len<=sizeof(log_batch)-log_batch_len){for(U32 i=0;i<len;i++)log_batch[log_batch_len++]=s[i];return;}if(logfile!=BAD)WriteFile(logfile,s,len,&n,NULL);if(console&&console!=BAD)WriteFile(console,s,len,&n,NULL);}
static void flush_batch(void){U32 n;log_batch_on=0;if(log_batch_len){if(logfile!=BAD)WriteFile(logfile,log_batch,log_batch_len,&n,NULL);if(console&&console!=BAD)WriteFile(console,log_batch,log_batch_len,&n,NULL);log_batch_len=0;}}
static void logline(const char*s){logstr(s);logstr("\r\n");}
static void hex(U64 v){char b[19]; const char *d="0123456789ABCDEF";b[0]='0';b[1]='x';for(int i=0;i<16;i++)b[2+i]=d[(v>>(60-4*i))&15];b[18]=0;logstr(b);}
static void number(const char*s,U64 n){logstr(s);hex(n);logline("");}
static void logwide(CW s){char b[1024];if(WideCharToMultiByte(65001,0,s,-1,b,1024,NULL,NULL))logline(b);}
static int contains(CW s,CW needle){for(U32 i=0;s[i];i++){U32 j=0;while(needle[j]&&s[i+j]){W a=s[i+j],b=needle[j];if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a!=b)break;j++;}if(!needle[j])return 1;}return 0;}
static int startlog(int external){U32 n=GetModuleFileNameW(self,path,1024);if(!n||n>=1000)return 0;while(n&&path[n-1]!='\\'&&path[n-1]!='/')n--;CW name=external?L"VI-DualSense-USB-Test.log":L"VI-DualSenseAudio.log";while(*name)path[n++]=*name++;path[n]=0;logfile=CreateFileW(path,0x40000000,3,NULL,2,0x80,NULL);return logfile!=BAD;}
/* Read configuration from the DLL directory, not the current working directory. */
static U32 config_int(CW key,I32 def,I32 max,CW ini){I32 n=(I32)GetPrivateProfileIntW(L"Audio",key,def,ini);if(n<0)n=0;if(n>max)n=max;return (U32)n;}
static void load_config(void){
 W *ini=ini_path;U32 n=GetModuleFileNameW(self,ini,1024);if(!n||n>=1000)return;
 while(n&&ini[n-1]!='\\'&&ini[n-1]!='/')n--;
 CW name=L"VI-DualSenseAudio.ini";while(*name)ini[n++]=*name++;ini[n]=0;
 W saved[512];U32 len=GetPrivateProfileStringW(L"Audio",L"EndpointId",L"",saved,512,ini);
 if(len&&len<511)device_choice=device_slot(saved,NULL);
 auto_retry=config_int(L"AutoReconnect",1,1,ini);
 adaptive_sync=config_int(L"AdaptiveSync",0,1,ini);
 connection_profile=config_int(L"ConnectionProfile",0,2,ini);
 trace_type=config_int(L"TraceType",0,2,ini);
 gain_percent=config_int(L"GainPercent",200,800,ini);
 hardware_volume=config_int(L"HardwareVolume",180,255,ini);
 prebuffer_ms=config_int(L"PrebufferMs",40,150,ini);if(prebuffer_ms<10)prebuffer_ms=10;
 render_target_ms=config_int(L"RenderTargetMs",40,150,ini);if(render_target_ms<15)render_target_ms=15;
 legacy_buffering=config_int(L"LegacyBuffering",0,1,ini);
 if(legacy_buffering){prebuffer_ms=80;render_target_ms=100;}
 U32 legacy=config_int(L"Enabled",1,1,ini)?config_int(L"DuplicateToMain",0,1,ini):2;
 output_mode=config_int(L"OutputMode",legacy,2,ini);
 clarity=config_int(L"VoiceClarity",0,1,ini);
 compression=config_int(L"Compression",0,1,ini);
 police_scanner=config_int(L"PoliceScanner",1,1,ini);
 hotkey=GetPrivateProfileIntW(L"Overlay",L"Hotkey",122,ini);if(hotkey<0x70||hotkey>0x87)hotkey=122;
 hotkey_ctrl=GetPrivateProfileIntW(L"Overlay",L"RequireCtrl",0,ini)!=0;
 __atomic_store_n(&config_ready,1,__ATOMIC_RELEASE);
}
static const GUID CLSID_ENUM={0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID IID_ENUM={0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID IID_CLIENT={0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID IID_RENDER={0xf294acfc,0x3146,0x4483,{0xa7,0xbf,0xad,0xdc,0xa7,0xc2,0x60,0xe2}};
static const struct {GUID fmt;U32 id;} FRIENDLY={{0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0}},14};
#pragma pack(push,1)
typedef struct {U16 tag,channels;U32 rate,avg;U16 align,bits,extra;} WF;
#pragma pack(pop)
typedef struct {U16 vt,r1,r2,r3; union{P p;U64 q[2];} u;} PV;
#define M(o,i,T) ((T)((*(P**)(o))[i]))
static void release(P o){if(o)M(o,2,U32(*)(P))(o);}
/* Select exactly one active 4-channel DualSense render endpoint. */
static P select_client(U32 choice,U32* active){P en=NULL,list=NULL,selected=NULL;U32 n=0,found=0,candidates=0;*active=0;HR h=CoCreateInstance(&CLSID_ENUM,NULL,23,&IID_ENUM,&en);number("CoCreateInstance=",(U32)h);if(!OK(h))return NULL;
h=M(en,3,HR(*)(P,I32,U32,P*))(en,0,1,&list);if(!OK(h))goto done;
h=M(list,3,HR(*)(P,U32*))(list,&n);if(!OK(h))goto done;number("Active render endpoints=",n);
for(U32 i=0;i<n;i++){P dev=NULL,store=NULL,client=NULL;PV pv;zero(&pv,sizeof(pv));WF *f=NULL;
if(!OK(M(list,4,HR(*)(P,U32,P*))(list,i,&dev)))continue;
if(OK(M(dev,4,HR(*)(P,U32,P*))(dev,0,&store))&&OK(M(store,5,HR(*)(P,const void*,PV*))(store,&FRIENDLY,&pv))&&pv.vt==31&&pv.u.p){
CW name=pv.u.p;logwide(name);
if(contains(name,L"DualSense")||contains(name,L"Wireless Controller")){
h=M(dev,3,HR(*)(P,const GUID*,U32,P,P*))(dev,&IID_CLIENT,23,NULL,&client);number("  Activate=",(U32)h);
if(OK(h)&&OK(M(client,8,HR(*)(P,WF**))(client,&f))&&f){number("  channels=",f->channels);number("  rate=",f->rate);number("  bits=",f->bits);number("  format tag=",f->tag);
if(f->channels==4&&f->rate==48000){candidates++;CW id=NULL;
 if(OK(M(dev,5,HR(*)(P,CW*))(dev,&id))&&id){U32 slot=device_slot(id,name);number("  Device slot=",slot);if(slot&&(!choice||choice==slot)){found++;if(!selected){selected=client;client=NULL;*active=slot;}}}if(id)CoTaskMemFree((P)id);}}}
}
if(f)CoTaskMemFree(f);release(client);PropVariantClear(&pv);release(store);release(dev);
}
done:STORE(&current_candidates,candidates);release(list);release(en);if(found!=1){number("Matching endpoints (need exactly one)=",found);release(selected);*active=0;return NULL;}return selected;}
/* Optional USB/virtual-USB HID audio path selection. */
typedef struct {U32 size;GUID cls;U32 flags;U64 reserved;} DI;
typedef struct {U32 size;U16 vendor,product,version;U16 pad;} ATTR;
typedef struct {U16 usage,page,inLen,outLen,featureLen;U16 rest[27];} CAPS;
static P find_hid(U16* len){GUID g;HidD_GetHidGuid(&g);P info=SetupDiGetClassDevsW(&g,NULL,NULL,0x12);if(info==BAD)return BAD;P selected=BAD;U32 count=0;
for(U32 i=0;i<256;i++){DI di;zero(&di,sizeof(di));di.size=sizeof(di);if(!SetupDiEnumDeviceInterfaces(info,NULL,&g,i,&di))break;
union{U64 align;U8 bytes[2048];} detail;zero(&detail,sizeof(detail));*(U32*)detail.bytes=8;U32 required=0;
if(!SetupDiGetDeviceInterfaceDetailW(info,&di,detail.bytes,sizeof(detail.bytes),&required,NULL))continue;
CW name=(CW)(detail.bytes+4);if(!contains(name,L"vid_054c")||(!contains(name,L"pid_0ce6")&&!contains(name,L"pid_0df2")))continue;
P h=CreateFileW(name,0x40000000,3,NULL,3,0,NULL);if(h==BAD){number("HID open error=",GetLastError());continue;}ATTR a;zero(&a,sizeof(a));a.size=sizeof(a);P pre=NULL;CAPS caps;zero(&caps,sizeof(caps));
if(HidD_GetAttributes(h,&a)&&a.vendor==0x054c&&(a.product==0x0ce6||a.product==0x0df2)&&HidD_GetPreparsedData(h,&pre)){I32 rc=HidP_GetCaps(pre,&caps);HidD_FreePreparsedData(pre);number("  HID input bytes=",caps.inLen);number("  HID output bytes=",caps.outLen);if(rc==0x00110000&&caps.page==1&&caps.usage==5&&caps.inLen==64&&(caps.outLen==48||caps.outLen==63||caps.outLen==64)){count++;if(selected==BAD){selected=h;h=BAD;*len=caps.outLen;}}}
if(h!=BAD)CloseHandle(h);
}SetupDiDestroyDeviceInfoList(info);if(count!=1){number("Matching USB HID devices (need one)=",count);if(selected!=BAD)CloseHandle(selected);return BAD;}return selected;}
static int route(P h,U16 len,int on){U8 r[64];zero(r,sizeof(r));r[0]=2;r[1]=on?0xa0:0x80;r[6]=(U8)hardware_volume;r[8]=on?0x30:0;U8 ok=HidD_SetOutputReport(h,r,len);number(on?"HID speaker route=":"HID restore headphone route=",ok);if(!ok)number("HID error=",GetLastError());return ok;}
/* Read-only signature verification for known route-6 and mixer sites. */
typedef struct {U32 rva,n;U8 bytes[17];const char* name;} SITE;
static const SITE sites[]={
{0x1d2dd9d,5,{0xe8,0x2e,0x52,0xf8,0x03},"group maker call"},
{0x4de69cf,5,{0xbf,2,0,0,0},"route fallback"},
{0x4de6ab3,5,{0xe8,0x98,7,0,0},"group lookup call"},
{0x4de6bc0,6,{0x0f,0x84,0xf6,3,0,0},"selector 6"},
{0x4de7800,8,{0x48,0x83,0xec,0x48,0x83,0xf9,0xff,0x74},"mono send"},
{0x4de7060,8,{0x83,0xf9,0xff,0x74,0x3d,0xc4,0xe2,0x79},"TV send"},
{0x4e59960,17,{0x56,0x57,0x53,0x48,0x81,0xec,0xa0,0,0,0,0x48,0x8b,0xb1,0xb0,7,0,0},"mixer output"}};
static int readmem(U64 addr,void* out,U64 n){U64 got=0;return ReadProcessMemory(GetCurrentProcess(),(P)addr,out,n,&got)&&got==n;}
static int matches(U64 b,const SITE*s){U8 buf[17];if(!readmem(b+s->rva,buf,s->n))return 0;for(U32 i=0;i<s->n;i++)if(buf[i]!=s->bytes[i])return 0;return 1;}
static U64 locate(void){if(matches(0x140000000ULL,&sites[4])&&matches(0x140000000ULL,&sites[5]))return 0x140000000ULL;
U64 p=0x10000,last=0;MBI m;while(p<0x7fffffff0000ULL&&VirtualQuery((P)p,&m,sizeof(m))==sizeof(m)){U64 b=(U64)m.allocation;if(b&&b!=last&&m.state==0x1000&&(m.type==0x1000000||m.type==0x40000||m.type==0x20000)){last=b;if(matches(b,&sites[4])&&matches(b,&sites[5]))return b;}U64 next=(U64)m.base+m.size;if(next<=p)break;p=next;}return 0;}

/* Experimental independent DLL adaptation of the route-6 approach described in
   DualSense PS5 Parity (Chris346logo and contributors), GPL-3.0.
   https://github.com/Chris346logo/dualsense-ps5-parity
   This version adds its own shared WASAPI stream and chains the existing mixer hook.
   It is intended for offline testing only, on the verified Xbox title build. */
API P VirtualAlloc(P,U64,U32,U32);
API I32 VirtualFree(P,U64,U32);
API I32 VirtualProtect(P,U64,U32,U32*);
API I32 FlushInstructionCache(P,const void*,U64);
API P CreateToolhelp32Snapshot(U32,U32);
typedef struct {U32 size,usage,tid,pid;I32 base,delta;U32 flags;} TE;
API I32 Thread32First(P,TE*); API I32 Thread32Next(P,TE*);
API U32 GetCurrentProcessId(void); API U32 GetCurrentThreadId(void);
API P OpenThread(U32,I32,U32); API U32 SuspendThread(P); API U32 ResumeThread(P);
API I32 GetThreadContext(P,P);
#define RING_N 65536u
#define EDGE_FADE 48u /* 1ms at 48 kHz */
#define MAX_BACKLOG 48000u /* 1s safety limit */
#define TRIM_TARGET 12000u /* 250ms after an overload */
static U64 title_base, pad_group, pad_manager, stock_step;
static U32 wr, rd;
static float ring[RING_N];
static U32 frames_seen, samples_queued, samples_dropped, samples_played, nonzero_samples;
static U32 output_peak_bits, limited_samples;
static U32 peak_bits, requested, silent_out, underrun, trim_count, queue_peak, wake_events, wake_timeouts, max_wake_gap;
static U32 rebuffer_count, quick_restarts, empty_padding, max_padding, min_padding=0xffffffffu;
static U32 live_trim, live_underrun, live_dropped;
/* ABI for the separate VISE UI. State is shared with the audio worker atomically. */
__declspec(dllexport) U32 VI_DS_Get(U32 id){
 if(id==0)return LOAD(&config_ready);
 if(!LOAD(&config_ready))return 0;
 switch(id){case 1:return LOAD(&output_mode)!=2;case 2:return LOAD(&gain_percent);case 3:return LOAD(&clarity);case 4:return LOAD(&compression);case 5:return LOAD(&route_on);case 6:return LOAD(&hotkey);case 7:return LOAD(&hotkey_ctrl);case 8:return LOAD(&hardware_volume);case 9:return LOAD(&output_mode)==1;case 10:return LOAD(&output_mode);case 11:return LOAD(&police_scanner);case 12:return LOAD(&radio_installed);case 13:return LOAD(&device_choice);case 14:return LOAD(&device_count);case 15:return LOAD(&device_active);case 16:return LOAD(&auto_retry);case 17:{U32 p=LOAD(&prebuffer_ms),r=LOAD(&render_target_ms);if(LOAD(&legacy_buffering))return 3;if(p==20&&r==20)return 0;if(p==40&&r==40)return 1;if(p==60&&r==60)return 2;return 4;}case 18:return LOAD(&marker);case 20:return LOAD(&adaptive_sync);case 21:return LOAD(&live_queue_ms);case 22:return LOAD(&sync_permille);case 23:return LOAD(&live_trim);case 24:return LOAD(&connection_profile);case 25:return LOAD(&trace_type);case 26:return LOAD(&rec_state);case 27:return LOAD(&rec_result);case 28:return LOAD(&live_underrun);case 29:return LOAD(&live_dropped);case 30:return LOAD(&survey_state);case 31:return LOAD(&survey_phase);case 32:return LOAD(&survey_remaining);case 33:return LOAD(&survey_available);case 34:{U32 t=LOAD(&survey_state);return t>=1&&t<=3?LOAD(&survey_run_mode):LOAD(&survey_mode);}case 35:return LOAD(&survey_tag);case 36:return LOAD(&survey_current_tag);default:return 0;}
}
__declspec(dllexport) U32 VI_DS_Set(U32 id,U32 value){
 if(!LOAD(&config_ready))return 0;
 if(id==30){if(!LOAD(&survey_available)||value<1||value>3)return 0;STORE(&survey_cmd,value);return 1;}
 U32 test=LOAD(&survey_state);
 if(id==34){if(value>2||(test>=1&&test<=3))return 0;STORE(&survey_mode,value);return 1;}
 if(id==35){if(value<1||value>=SURVEY_TAG_COUNT||test==1||test==3||(test==2&&LOAD(&survey_run_mode)!=2))return 0;STORE(&survey_tag,value);return 1;}
 if(test>=1&&test<=3&&id!=18)return 0;
 switch(id){case 1:STORE(&output_mode,value?(LOAD(&output_mode)==1?1u:0u):2u);break;case 2:STORE(&gain_percent,value>800?800:value);break;case 3:STORE(&clarity,value!=0);break;case 4:STORE(&compression,value!=0);break;case 9:if(LOAD(&output_mode)!=2)STORE(&output_mode,value?1u:0u);break;case 10:if(value>2)return 0;STORE(&output_mode,value);break;case 11:STORE(&police_scanner,value!=0);break;case 13:if(value>LOAD(&device_count))return 0;STORE(&device_choice,value);ADD(&reconnect_gen,1);break;case 16:STORE(&auto_retry,value!=0);break;case 17:if(value>3)return 0;STORE(&connection_profile,0);STORE(&prebuffer_ms,value==3?80:20+20*value);STORE(&render_target_ms,value==3?100:20+20*value);STORE(&legacy_buffering,value==3);ADD(&reconnect_gen,1);break;case 18:ADD(&marker,1);break;case 19:ADD(&reconnect_gen,1);break;
 case 20:STORE(&adaptive_sync,value!=0);break;
 case 24:if(value>2)return 0;STORE(&connection_profile,value);if(value){STORE(&prebuffer_ms,value==1?40:80);STORE(&render_target_ms,value==1?40:100);STORE(&legacy_buffering,value==2);ADD(&reconnect_gen,1);}break;
 case 25:if(value>2||LOAD(&rec_state))return 0;STORE(&trace_type,value);break;
 case 26:if(LOAD(&rec_state)==2||!LOAD(&route_on))return 0;ADD(&rec_request,1);break;
 default:return 0;}return 1;
}
static int save_value(CW key,U32 value){W b[12];U32 n=11;b[n]=0;do{b[--n]=(W)(L'0'+value%10);value/=10;}while(value);return WritePrivateProfileStringW(L"Audio",key,b+n,ini_path)!=0;}
__declspec(dllexport) U32 VI_DS_Save(void){if(!LOAD(&config_ready))return 0;int ok=1;U32 mode=LOAD(&output_mode);ok&=save_value(L"OutputMode",mode);ok&=save_value(L"Enabled",mode!=2);ok&=save_value(L"GainPercent",LOAD(&gain_percent));ok&=save_value(L"VoiceClarity",LOAD(&clarity));ok&=save_value(L"Compression",LOAD(&compression));ok&=save_value(L"DuplicateToMain",mode==1);ok&=save_value(L"PoliceScanner",LOAD(&police_scanner));ok&=save_value(L"PrebufferMs",LOAD(&prebuffer_ms));ok&=save_value(L"RenderTargetMs",LOAD(&render_target_ms));ok&=save_value(L"LegacyBuffering",LOAD(&legacy_buffering));ok&=save_value(L"AutoReconnect",LOAD(&auto_retry));ok&=save_value(L"AdaptiveSync",LOAD(&adaptive_sync));ok&=save_value(L"ConnectionProfile",LOAD(&connection_profile));ok&=save_value(L"TraceType",LOAD(&trace_type));U32 d=LOAD(&device_choice);ok&=WritePrivateProfileStringW(L"Audio",L"EndpointId",d&&d<=LOAD(&device_count)?devices[d-1].id:L"",ini_path)!=0;return ok;}
__declspec(dllexport) const char* VI_DS_DeviceName(U32 slot){if(!slot||slot>LOAD(&device_count)||!LOAD(&devices[slot-1].named))return "";return devices[slot-1].name;}

/* Global symbols used by the assembly bridge. */
I32 speaker_group_id=-1, tv_group_id=-1;
U64 send_fn, pan_fn, case_fn;
static int equal(const U8*a,const U8*b,U32 n){for(U32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static void copybytes(void*d,const void*s,U32 n){volatile U8 *o=d;const U8 *in=s;for(U32 i=0;i<n;i++)o[i]=in[i];}
static void put32(U8*p,U32 v){for(int i=0;i<4;i++)p[i]=(U8)(v>>(i*8));}
static void put64(U8*p,U64 v){for(int i=0;i<8;i++)p[i]=(U8)(v>>(i*8));}
static U64 get64(const U8*p){U64 v=0;for(int i=0;i<8;i++)v|=(U64)p[i]<<(8*i);return v;}
static int rel32(U64 from,U64 to,U8*p){I64 d=(I64)to-(I64)from;if(d< -2147483648LL||d>2147483647LL)return 0;put32(p,(U32)d);return 1;}
static void absjmp(U8*p,U64 dst){p[0]=0xff;p[1]=0x25;put32(p+2,0);put64(p+6,dst);}
static U64 manager_now(void){U64 v=0;readmem(title_base+0xa924088,&v,8);return v;}

/* Runs on the original audio initialization thread, before PadHaptics is made. */
static void make_pad(void){
 U64 b=title_base,m=manager_now(),g=0,storage=0;U32 count=0,cap=0,reg=0;
 if(m&&readmem(m+0x10,&cap,4)&&readmem(m+0x14,&count,4)&&readmem(m+0x12d0,&reg,4)&&cap>=count&&cap-count>=2&&cap<4096&&reg<=16){
  typedef U64(*Make)(U64,const char*,U32,U8,U8,I32);typedef void(*Reg)(U64,U64);
  g=((Make)(b+0x180e380))(m,"Pad",1,1,0,-1);
  U32 updated=0;
  if(g&&readmem(m+0x18,&storage,8)&&storage&&g>=storage&&(g-storage)%0x820==0&&readmem(m+0x14,&updated,4)&&(g-storage)/0x820<updated&&updated<=cap){
   ((Reg)(b+0x58fbaa0))(m,g);
   STORE(&pad_manager,m);STORE(&pad_group,g);STORE(&speaker_group_id,(I32)((g-storage)/0x820));
  }
 }
 ((void(*)(void))(b+0x5cb2fd0))();
}
/* Bounded opt-in capture. No allocation, logging or file I/O in game hooks. */
#define CAP_FRAMES (30u*48000u)
#define TRACE_SLOTS 128u
static short capture_raw[CAP_FRAMES],capture_out[CAP_FRAMES];
static U32 raw_count,out_count,rec_writers,rec_seen,rec_type,trace_overflow;
static U64 capture_tick;
typedef struct{U64 key,engine;U32 sel,group,flag,count;} TraceEntry;
static TraceEntry trace_entries[TRACE_SLOTS];
static short sample16(float x){if(x>1)x=1;if(x< -1)x=-1;return (short)(x*32767.0f);}
static int rec_enter(void){
 if(LOAD(&rec_state)!=1)return 0;
 __atomic_add_fetch(&rec_writers,1,__ATOMIC_ACQ_REL);
 if(LOAD(&rec_state)==1)return 1;
 __atomic_sub_fetch(&rec_writers,1,__ATOMIC_RELEASE);return 0;
}
static void rec_leave(void){__atomic_sub_fetch(&rec_writers,1,__ATOMIC_RELEASE);}
static void trace_lookup(U64 engine,U32 sel,U8 flag,I32 group){
 if(!rec_enter())return;
 U64 key=engine^((U64)(U32)group*0x9e3779b97f4a7c15ULL)^((U64)sel<<48)^((U64)flag<<56);
 key^=key>>33;key*=0xff51afd7ed558ccdULL;key^=key>>33;if(!key)key=1;
 U32 start=(U32)key&(TRACE_SLOTS-1);int found=0;
 for(U32 i=0;i<8;i++){TraceEntry*e=&trace_entries[(start+i)&(TRACE_SLOTS-1)];U64 old=LOAD(&e->key);
  if(!old){U64 expected=0;if(__atomic_compare_exchange_n(&e->key,&expected,key,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
    e->engine=engine;e->sel=sel;e->group=(U32)group;e->flag=flag;ADD(&e->count,1);found=1;break;}old=expected;}
  if(old==key){ADD(&e->count,1);found=1;break;}}
 if(!found)ADD(&trace_overflow,1);rec_leave();
}
static void capture_path(W* dst,CW suffix){U32 n=0;while(ini_path[n]&&n<1000)n++;while(n&&ini_path[n-1]!='\\'&&ini_path[n-1]!='/')n--;if(n>900)n=0;
 for(U32 j=0;j<n;j++)dst[j]=ini_path[j];CW prefix=L"VI-DS-capture-";while(*prefix)dst[n++]=*prefix++;
 W b[21];U32 k=0;U64 v=capture_tick;do{b[k++]=(W)('0'+v%10);v/=10;}while(v);while(k)dst[n++]=b[--k];while(*suffix)dst[n++]=*suffix++;dst[n]=0;
}
static int write_all(P f,const void* p,U32 n){const U8*b=p;while(n){U32 got=0;if(!WriteFile(f,b,n,&got,NULL)||!got||got>n)return 0;b+=got;n-=got;}return 1;}
static int write_wav(CW suffix,const short* data,U32 count){W dst[1024];capture_path(dst,suffix);P f=CreateFileW(dst,0x40000000,1,NULL,1,0x80,NULL);if(f==BAD)return 0;
 U8 h[44];zero(h,sizeof(h));copybytes(h,"RIFF",4);put32(h+4,36+count*2);copybytes(h+8,"WAVEfmt ",8);put32(h+16,16);h[20]=1;h[22]=1;put32(h+24,48000);put32(h+28,96000);h[32]=2;h[34]=16;copybytes(h+36,"data",4);put32(h+40,count*2);
 int ok=write_all(f,h,44)&&write_all(f,data,count*2);CloseHandle(f);return ok;
}
static int file_str(P f,const char*s){return write_all(f,s,slen(s));}
static int file_num(P f,U64 v,int base){char b[24];U32 n=23;b[n]=0;const char*d="0123456789ABCDEF";do{b[--n]=d[v%base];v/=base;}while(v);return file_str(f,b+n);}
static int write_trace(void){W dst[1024];capture_path(dst,L"-trace.txt");P f=CreateFileW(dst,0x40000000,1,NULL,1,0x80,NULL);if(f==BAD)return 0;
 int ok=file_str(f,"VI DualSense Audio 0.0.14 route observations\r\nType: ")&&file_str(f,rec_type==1?"Phone":rec_type==2?"GPS":"General")&&file_str(f,"\r\nRaw frames: ")&&file_num(f,raw_count,10)&&file_str(f,"\r\nRendered frames: ")&&file_num(f,out_count,10)&&file_str(f,"\r\nUnbucketed lookups: ")&&file_num(f,trace_overflow,10)&&file_str(f,"\r\nEngine pointers are session-local, not sound IDs. Group is the returned index; all selectors observed at existing lookup site.\r\nroute,group_hex,flag,engine_hex,count\r\n");
 for(U32 i=0;i<TRACE_SLOTS&&ok;i++){TraceEntry*e=&trace_entries[i];if(!e->count)continue;ok=file_num(f,e->sel,10)&&file_str(f,",0x")&&file_num(f,e->group,16)&&file_str(f,",")&&file_num(f,e->flag,10)&&file_str(f,",0x")&&file_num(f,e->engine,16)&&file_str(f,",")&&file_num(f,e->count,10)&&file_str(f,"\r\n");}
 CloseHandle(f);return ok;
}
static U32 capture_writer(P ignored){(void)ignored;while(LOAD(&rec_writers))Sleep(1);
 int a=write_wav(L"-raw.wav",capture_raw,raw_count),b=write_wav(L"-out.wav",capture_out,out_count),c=write_trace();STORE(&rec_result,a&&b&&c?1:2);STORE(&rec_state,0);return 0;
}
static void finish_capture(void){if(LOAD(&rec_state)!=1)return;STORE(&rec_state,2);P t=CreateThread(NULL,0,capture_writer,NULL,0,NULL);if(t)CloseHandle(t);else{STORE(&rec_result,2);STORE(&rec_state,0);}}
static void start_capture(U64 now){if(LOAD(&rec_state)||LOAD(&rec_writers)||(LOAD(&survey_state)>=1&&LOAD(&survey_state)<=3))return;raw_count=out_count=trace_overflow=0;rec_type=LOAD(&trace_type);capture_tick=now;zero(trace_entries,sizeof(trace_entries));STORE(&rec_result,0);STORE(&rec_state,1);}
#include "survey.h"
static I32 lookup(U64 engine,U32 sel,U8 flag){
 typedef I32(*Lookup)(U64,U32,U8);Lookup original=(Lookup)(title_base+0x4de7250);
 I32 id=LOAD(&speaker_group_id);
 if(sel==6)ADD(&lookup6,1);else if(sel==2)ADD(&lookup2,1);
 if(sel==6&&id>=0&&LOAD(&route_on)){STORE(&tv_group_id,original(engine,2,flag));trace_lookup(engine,sel,flag,id);if(LOAD(&survey_token))survey_lookup(sel,flag,id);return id;}
 I32 result=original(engine,sel,flag);trace_lookup(engine,sel,flag,result);if(LOAD(&survey_token))survey_lookup(sel,flag,result);return result;
}
/* Entered only on the game's existing selector-6 conditional branch.
   Send to TV only when duplication is enabled or the speaker is disabled/unavailable; then resume the original case. */
void selector_bridge(void);

/* Single producer (game mixer thread), single consumer (our WASAPI worker).
   No waits, allocations or file operations in the mixer hook. */
static U64 mixer_bridge(U64 group){
 if(LOAD(&survey_token))survey_mixer(group);
 if(LOAD(&route_on)&&group==LOAD(&pad_group)&&group){
  U32 ch=*(volatile U32*)(group+0x7d0);float* src=*(float*volatile*)(group+0x670);
  if(ch&&src){
   U32 w=LOAD(&wr),r=LOAD(&rd),nw=0,drop=0,nz=0;U32 maxpeak=LOAD(&peak_bits);ADD(&frames_seen,1);
   int recording=rec_enter();U32 rc=recording?LOAD(&raw_count):0;
   for(U32 i=0;i<256;i++){
    float v=src[i];if(!(v>=-3.4028234e38f&&v<=3.4028234e38f))v=0;
    if(v>1)v=1;if(v< -1)v=-1;
    if(recording&&rc<CAP_FRAMES)capture_raw[rc++]=sample16(v);
    if(v>0.00001f||v< -0.00001f)nz++;
    union{float f;U32 u;} peak;peak.f=v<0?-v:v;if(peak.u>maxpeak)maxpeak=peak.u;
    if(w-r<RING_N){ring[w&(RING_N-1)]=v;w++;nw++;}else drop++;
   }
   if(recording){STORE(&raw_count,rc);rec_leave();}
   STORE(&wr,w);if(w-r>LOAD(&queue_peak))STORE(&queue_peak,w-r);STORE(&peak_bits,maxpeak);ADD(&samples_queued,nw);ADD(&samples_dropped,drop);ADD(&nonzero_samples,nz);
  }
 }
 return ((U64(*)(U64))stock_step)(group);
}

/* Patch transaction. Pause peer threads briefly and verify that no instruction
   pointer sits inside any target range. Abort on mismatches before writing.
   No external processes are opened or modified. */
typedef struct{U64 addr;U32 n;U8 old[17],next[17];U32 prot;} PATCH;
static P peer[1024];static U32 peers,suspended;
static void thaw(void){for(U32 i=suspended;i;i--)ResumeThread(peer[i-1]);for(U32 i=0;i<peers;i++)CloseHandle(peer[i]);peers=suspended=0;}
static int freeze(PATCH*p,U32 n){
 P ss=CreateToolhelp32Snapshot(4,0);if(ss==BAD)return 0;
 U32 own=GetCurrentProcessId(),tid=GetCurrentThreadId();TE e;zero(&e,sizeof(e));e.size=sizeof(e);int ok=Thread32First(ss,&e);
 if(!ok){CloseHandle(ss);return 0;}
 do{if(e.pid==own&&e.tid!=tid){if(peers==1024){ok=0;break;}P h=OpenThread(0x4a,0,e.tid);if(!h){ok=0;break;}peer[peers++]=h;}e.size=sizeof(e);}while(Thread32Next(ss,&e));CloseHandle(ss);
 if(!ok){thaw();return 0;}
 for(U32 i=0;i<peers;i++){if(SuspendThread(peer[i])==0xffffffffu){thaw();return 0;}suspended++;}
 for(U32 i=0;i<peers;i++){
  __declspec(align(16)) U8 ctx[1232];zero(ctx,sizeof(ctx));*(U32*)(ctx+48)=0x100001;
  if(!GetThreadContext(peer[i],ctx)){thaw();return 0;}U64 ip=*(U64*)(ctx+248);
  for(U32 j=0;j<n;j++)if(ip>=p[j].addr&&ip<p[j].addr+p[j].n){thaw();return 0;}
 }
 return 1;
}
static int commit(PATCH*p,U32 n,int require_early){
 if(!freeze(p,n))return 0;
 int ok=1;U32 prepared=0;U8 buf[17];
 U64 m=0;if(require_early&&(!readmem(title_base+0xa924088,&m,8)||m))ok=0;
 for(U32 i=0;ok&&i<n;i++)if(!readmem(p[i].addr,buf,p[i].n)||!equal(buf,p[i].old,p[i].n))ok=0;
 for(U32 i=0;ok&&i<n;i++){if(!VirtualProtect((P)p[i].addr,p[i].n,0x40,&p[i].prot)){ok=0;break;}prepared++;}
 if(ok){for(U32 i=0;i<n;i++)copybytes((P)p[i].addr,p[i].next,p[i].n);for(U32 i=0;i<n;i++)FlushInstructionCache(GetCurrentProcess(),(P)p[i].addr,p[i].n);}
 for(U32 i=prepared;i;i--){U32 tmp;VirtualProtect((P)p[i-1].addr,p[i-1].n,p[i-1].prot,&tmp);}thaw();return ok;
}
static P near_page(U64 center){
 U64 p=center>0x70000000ULL?center-0x70000000ULL:0x10000,end=center+0x70000000ULL;MBI m;
 while(p<end&&VirtualQuery((P)p,&m,sizeof(m))==sizeof(m)){
  U64 next=(U64)m.base+m.size;if(next<=p)break;
  if(m.state==0x10000){U64 a=((U64)m.base+0xffff)&~0xffffULL;if(a<p)a=(p+0xffff)&~0xffffULL;
   if(a+4096<=next&&a<end){P q=VirtualAlloc((P)a,4096,0x3000,4);if(q)return q;}}
  p=next;
 }return NULL;
}
static void initpatch(PATCH*p,const SITE*s){zero(p,sizeof(*p));p->addr=title_base+s->rva;p->n=s->n;copybytes(p->old,s->bytes,s->n);}
static int install_routes(void){
 for(U32 i=0;i<6;i++)if(!matches(title_base,&sites[i])){logline("Route signature mismatch; no patch.");return 0;}
 if(manager_now()){logline("Too late: manager already initialized; no patch.");return 0;}
 U8* page=near_page(title_base+0x4de69cf);if(!page){logline("Cannot allocate near bridge.");return 0;}
 absjmp(page,(U64)&make_pad);absjmp(page+32,(U64)&lookup);absjmp(page+64,(U64)&selector_bridge);
 /* The original instruction sets EDI to 2. Choose 6 only when the speaker
    is ready; preserve all other registers and flags. */
 U8 fallback[]={0x50,0x9c,0x48,0xb8,0,0,0,0,0,0,0,0,0x83,0x38,0,0xbf,2,0,0,0,0x74,5,0xbf,6,0,0,0,0x9d,0x58,0xc3};
 put64(fallback+4,(U64)&route_on);copybytes(page+96,fallback,sizeof(fallback));
 U32 oldprot;if(!VirtualProtect(page,4096,0x20,&oldprot)){VirtualFree(page,0,0x8000);return 0;}FlushInstructionCache(GetCurrentProcess(),page,4096);
 PATCH p[4];for(U32 i=0;i<4;i++)initpatch(p+i,sites+i);
 U64 dest[4]={(U64)page,(U64)page+96,(U64)page+32,(U64)page+64};
 for(U32 i=0;i<4;i++){if(i==3){p[i].next[0]=0x0f;p[i].next[1]=0x84;if(!rel32(p[i].addr+6,dest[i],p[i].next+2))goto fail;}
 else{p[i].next[0]=0xe8;if(!rel32(p[i].addr+5,dest[i],p[i].next+1))goto fail;}}
 send_fn=title_base+0x4de7800;pan_fn=title_base+0x4de7060;case_fn=title_base+0x4de6fbc;
 for(int retry=0;retry<30&&!manager_now();retry++){if(commit(p,4,1)){logline("Route patches installed before audio initialization.");return 1;}Sleep(20);}
fail:VirtualFree(page,0,0x8000);logline("Route transaction aborted; no route patch applied.");return 0;
}
/* Optional frontend scanner start-parameter patch. Adapted from LARP PR #3116
   (haptics.rs, RADIO_GROUP_STORE); never alters positional ScannerPos.
   No restart hook: changes apply at the next scanner sound start. */
void radio_bridge(void);
static int install_radio(void){
 static const SITE site={0xb9a3bd,9,{0x66,0x41,0x89,0x84,0x24,0x82,0x03,0x00,0x00},"ScannerFE store"};
 if(!matches(title_base,&site)){logline("ScannerFE signature mismatch; scanner patch skipped.");return 0;}
 U8*page=near_page(title_base+site.rva);if(!page){logline("ScannerFE near allocation failed.");return 0;}
 absjmp(page,(U64)&radio_bridge);U32 prot;
 if(!VirtualProtect(page,4096,0x20,&prot)){VirtualFree(page,0,0x8000);return 0;}
 FlushInstructionCache(GetCurrentProcess(),page,4096);
 PATCH p;initpatch(&p,&site);p.next[0]=0xe9;for(U32 i=5;i<p.n;i++)p.next[i]=0x90;
 radio_return=p.addr+p.n;
 if(rel32(p.addr+5,(U64)page,p.next+1)){
  for(U32 retry=0;retry<15&&!manager_now();retry++){if(commit(&p,1,1)){STORE(&radio_installed,1);logline("ScannerFE start patch installed.");return 1;}Sleep(20);}
 }
 VirtualFree(page,0,0x8000);logline("ScannerFE patch not installed; stock behavior retained.");return 0;
}
static int chain_mixer(void){
 PATCH p;zero(&p,sizeof(p));p.addr=title_base+sites[6].rva;p.n=14;
 if(!readmem(p.addr,p.old,p.n)||p.old[0]!=0xff||p.old[1]!=0x25||p.old[2]||p.old[3]||p.old[4]||p.old[5])return 0;
 U64 dst=get64(p.old+6);MBI m;W exe[1024];
 if(!dst||VirtualQuery((P)dst,&m,sizeof(m))!=sizeof(m)||m.type!=0x1000000||m.protect!=0x20||!GetModuleFileNameW(m.allocation,exe,1024)||!contains(exe,L"\\vodka.exe"))return 0;
 stock_step=dst;absjmp(p.next,(U64)&mixer_bridge);
 if(!commit(&p,1,0))return 0;
 number("Chained original VODKA mixer destination=",dst);return 1;
}
static void dec(const char*s,U64 n){char b[21];int i=20;b[i]=0;do{b[--i]=(char)('0'+n%10);n/=10;}while(n);logstr(s);logline(b+i);}
/* Unity slope below and at the knee, asymptotic ceiling 0.98. */
static float amplify(float x,float gain,int voice,int comp,float*low){
 *low+=0.12f*(x-*low);
 if(voice)x=0.82f*x+0.65f*(x-*low);
 float v=x*gain,a=v<0?-v:v;
 /* Low-level boost and gentle compression above the knee; limiter stays active. */
 if(comp){a*=1.6f;if(a>0.30f)a=0.30f+0.50f*(a-0.30f);}

 if(a>0.8f){float excess=a-0.8f;a=0.8f+0.18f*excess/(0.18f+excess);limited_samples++;}
 union{float f;U32 u;} peak;peak.f=a;if(peak.u>output_peak_bits)output_peak_bits=peak.u;
 return v<0?-a:a;
}
static void stats(void){
 log_batch_on=1;dec("Active device slot=",LOAD(&device_active));dec("Tick ms=",GetTickCount64());dec("Route 6 lookups=",LOAD(&lookup6));dec("Route 2 lookups=",LOAD(&lookup2));
 dec("Scanner patch installed=",LOAD(&radio_installed));dec("Scanner starts=",LOAD(&radio_seen));dec("Scanner redirected=",LOAD(&radio_redirected));
 dec("OutputMode=",LOAD(&output_mode));dec("TV sends allowed=",LOAD(&tv_sent));dec("TV sends suppressed=",LOAD(&tv_suppressed));
 dec("Mixer blocks=",LOAD(&frames_seen));dec("Nonzero samples=",LOAD(&nonzero_samples));
 dec("Samples queued=",LOAD(&samples_queued));dec("Samples played=",LOAD(&samples_played));dec("Samples dropped=",LOAD(&samples_dropped));
 dec("Queue now=",LOAD(&wr)-LOAD(&rd));dec("Queue peak=",LOAD(&queue_peak));
 dec("Render frames requested=",requested);dec("Silence frames=",silent_out);dec("Active underrun frames=",underrun);dec("Late frames trimmed=",trim_count);
 dec("Event wakes=",wake_events);dec("Timeout wakes=",wake_timeouts);dec("Max wake gap ms=",max_wake_gap);number("Peak float bits=",LOAD(&peak_bits));number("Output peak float bits=",output_peak_bits);dec("Limiter samples=",limited_samples);
 dec("Rebuffer count (includes natural endings)=",rebuffer_count);dec("Quick restarts within 100ms=",quick_restarts);
 dec("Adaptive sync=",LOAD(&adaptive_sync));dec("Sync ratio permille=",LOAD(&sync_permille));dec("Queue ms=",LOAD(&live_queue_ms));dec("Capture state=",LOAD(&rec_state));dec("Capture result=",LOAD(&rec_result));
 dec("Empty WASAPI padding wakes=",empty_padding);dec("Min WASAPI padding frames=",min_padding==0xffffffffu?0:min_padding);dec("Max WASAPI padding frames=",max_padding);
 flush_batch();
}
static int valid_format(WF*f,int*fp,int*pcm){
 *fp=f->tag==3;*pcm=f->tag==1;if(f->tag==0xfffe&&f->extra>=22){U32 sub=*(U32*)((U8*)f+24);*fp=sub==3;*pcm=sub==1;}
 return f->channels==4&&f->rate==48000&&((*fp&&f->bits==32)||(*pcm&&f->bits==16))&&f->align==4*f->bits/8;
}
static void audio_session(U32 generation){
 HR h=CoInitializeEx(NULL,0);if(!OK(h)){number("COM failed=",(U32)h);return;}
 P c=NULL,render=NULL,event=NULL,mmcss=NULL;WF*f=NULL;int started=0,fp=0,pcm=0,event_mode=1;U32 size=0,fill_target=0,active_slot=0;P hid=BAD;U16 hidlen=0;U32 choice=LOAD(&device_choice),legacy=LOAD(&legacy_buffering),pre_ms=LOAD(&prebuffer_ms),target_ms=LOAD(&render_target_ms);
 event=CreateEventW(NULL,0,0,NULL);if(!event)event_mode=0;
 for(;;){
  c=select_client(choice,&active_slot);if(!c){logline("No unique active DualSense endpoint; route remains disabled.");goto done;}
  h=M(c,8,HR(*)(P,WF**))(c,&f);if(!OK(h)||!f)goto done;
  if(!valid_format(f,&fp,&pcm)){logline("Unsupported mix format; route remains disabled.");goto done;}
  h=M(c,3,HR(*)(P,I32,U32,I64,I64,WF*,P))(c,0,event_mode?0x40000:0,(event_mode&&!legacy)?0:1000000,0,f,NULL);number("WASAPI Initialize=",(U32)h);
  if(OK(h)&&event_mode){h=M(c,13,HR(*)(P,P))(c,event);number("WASAPI SetEventHandle=",(U32)h);}
  if(OK(h))break;
  if(!event_mode)goto done;
  logline("Event setup rejected; reopening in timer mode.");CoTaskMemFree(f);f=NULL;release(c);c=NULL;event_mode=0;
 }
 h=M(c,4,HR(*)(P,U32*))(c,&size);if(!OK(h)||!size)goto done;
 I64 dev_period=0,stream_latency=0;
 if(OK(M(c,9,HR(*)(P,I64*,I64*))(c,&dev_period,NULL))&&dev_period>0&&dev_period<10000000)dec("Device period us=",(U64)dev_period/10);
 if(OK(M(c,5,HR(*)(P,I64*))(c,&stream_latency))&&stream_latency>=0)dec("WASAPI stream latency us=",(U64)stream_latency/10);
 fill_target=target_ms*48;
 if(dev_period>0&&dev_period<10000000){U32 min_target=(U32)((dev_period*48000+9999999)/10000000)*2;if(fill_target<min_target)fill_target=min_target;}
 if(fill_target>size||legacy)fill_target=size;
 U32 prebuffer=pre_ms*48;
 dec("WASAPI buffer frames=",size);dec("Render target frames=",fill_target);dec("Ring capacity frames=",RING_N);dec("Prebuffer frames=",prebuffer);dec("Legacy buffering=",legacy);
 logline(event_mode?"WASAPI mode: event driven":"WASAPI mode: timer fallback");
 h=M(c,14,HR(*)(P,const GUID*,P*))(c,&IID_RENDER,&render);if(!OK(h))goto done;
 if(LOAD(&current_candidates)==1)hid=find_hid(&hidlen);if(hid!=BAD){route(hid,hidlen,1);CloseHandle(hid);hid=BAD;}else logline("No unique USB HID; relying on DualSense Client audio forwarding.");
 U32 task=0;mmcss=AvSetMmThreadCharacteristicsW(L"Audio",&task);dec("MMCSS Audio priority=",mmcss!=NULL);
 P buf=NULL;h=M(render,3,HR(*)(P,U32,P*))(render,fill_target,&buf);if(!OK(h))goto done;
 h=M(render,4,HR(*)(P,U32,U32))(render,fill_target,2);if(!OK(h))goto done;
 h=M(c,10,HR(*)(P))(c);number("WASAPI Start=",(U32)h);if(!OK(h))goto done;started=1;
 if(manager_now()!=LOAD(&pad_manager)){logline("Manager changed before start; route remains disabled.");goto done;}
 if(generation!=LOAD(&reconnect_gen))goto done;
 STORE(&rd,LOAD(&wr));STORE(&device_active,active_slot);dec("Selected device slot=",active_slot);STORE(&route_on,1);logline("Route 6 ACTIVE; conditional TV send. Buffered speaker PCM stream running.");
 U64 stamp=GetTickCount64(),last=stamp,pending_since=0,last_starvation=0;int primed=0;float low=0,fade=0,edge=0,ratio=1.0f,phase=0;U32 previous_sync=LOAD(&adaptive_sync),gap=0;
 rec_seen=LOAD(&rec_request);
 for(;;){
  if(event_mode){U32 wait=WaitForSingleObject(event,legacy?25:10);if(wait==0)wake_events++;else if(wait==258)wake_timeouts++;else{number("Wait error=",GetLastError());break;}}
  else Sleep(3);
  U64 now=GetTickCount64();if(now-last>max_wake_gap)max_wake_gap=(U32)(now-last);last=now;
  if(manager_now()!=LOAD(&pad_manager)){logline("Manager changed: route disabled; restart game to reconnect.");break;}
  if(generation!=LOAD(&reconnect_gen)){logline("Reconnect requested by UI.");break;}
  U32 request=LOAD(&rec_request);if(request!=rec_seen){rec_seen=request;if(LOAD(&rec_state)==1){finish_capture();logline("Capture stopped; WAV and trace writer started.");}else if(!LOAD(&rec_state)){start_capture(now);if(LOAD(&rec_state)==1){dec("Capture started tick=",capture_tick);dec("Capture type=",rec_type);}}}
  if(LOAD(&rec_state)==1&&(now-capture_tick>=30000||LOAD(&raw_count)>=CAP_FRAMES||out_count>=CAP_FRAMES)){finish_capture();logline("Capture limit reached; writer started.");}
  U32 mark=LOAD(&marker);if(mark!=marker_seen){marker_seen=mark;dec("User diagnostic marker=",mark);stats();}
  U32 padding=0;h=M(c,6,HR(*)(P,U32*))(c,&padding);if(!OK(h)||padding>size)break;
  if(!padding)empty_padding++;if(padding<min_padding)min_padding=padding;if(padding>max_padding)max_padding=padding;
  U32 n=padding<fill_target?fill_target-padding:0;if(n){buf=NULL;h=M(render,3,HR(*)(P,U32,P*))(render,n,&buf);if(!OK(h)||!buf)break;
   U32 r=LOAD(&rd),w=LOAD(&wr),played=0,produced=0,avail=w-r;
   U32 sync=LOAD(&adaptive_sync);if(sync!=previous_sync){ratio=1;phase=0;gap=0;previous_sync=sync;}
   U32 desired=prebuffer<1920?1920:prebuffer;
   /* The consumer owns rd. Bound excess latency without racing the producer. */
   U32 limit=sync?12000u:MAX_BACKLOG,trim_target=sync?(desired+2880u):TRIM_TARGET;if(trim_target>=limit)trim_target=limit/2;
   if(avail>limit){U32 skip=avail-trim_target;r+=skip;avail-=skip;trim_count+=skip;edge=0;phase=0;}
   if(sync&&primed)ratio=ds_sync_ratio(ratio,avail,desired);else if(!primed||!sync){ratio=1;phase=0;}
   STORE(&sync_permille,(U32)(ratio*1000.0f+0.5f));
   if(!primed){if(avail){if(!pending_since)pending_since=now;if(avail>=prebuffer||now-pending_since>=pre_ms){primed=1;edge=0;if(last_starvation&&now-last_starvation<=100)quick_restarts++;last_starvation=0;}}else pending_since=0;}
   int active=primed;int recording=LOAD(&rec_state)==1;U32 oc=recording?out_count:0;float gain=(float)LOAD(&gain_percent)/100.0f;int voice=LOAD(&clarity),comp=LOAD(&compression);float target=LOAD(&output_mode)!=2?1.0f:0.0f;
   for(U32 i=0;i<n;i++){float v=0;if(primed&&r!=w){U32 left=w-r;float sample=ring[r&(RING_N-1)];U32 advance=1;
     if(sync&&left>1){sample+=(ring[(r+1)&(RING_N-1)]-sample)*phase;advance=ds_sync_advance(&phase,ratio,left);}else phase=0;
     v=amplify(sample,gain,voice,comp,&low);r+=advance;played+=advance;produced++;
     if(edge<1.0f){edge+=1.0f/EDGE_FADE;if(edge>1.0f)edge=1.0f;}
     /* Only taper when the current packet would exhaust the ring; never drop frames. */
     float tail=((float)avail<(float)n*ratio&&left<=EDGE_FADE)?(float)(left-1)/EDGE_FADE:1.0f;
     v*=edge*tail;}
    else {low*=0.88f;if(sync)edge=0;}
    if(fade<target){fade+=0.004f;if(fade>target)fade=target;}else if(fade>target){fade-=0.004f;if(fade<target)fade=target;}v*=fade;
    if(recording&&oc<CAP_FRAMES)capture_out[oc++]=sample16(v);
    if(fp){float*d=(float*)buf+4*i;d[0]=0;d[1]=v;d[2]=0;d[3]=0;}else{short*d=(short*)buf+4*i;d[0]=0;d[1]=(short)(v*32767);d[2]=0;d[3]=0;}}
   if(active&&produced<n){underrun+=n-produced;gap+=n-produced;if(!sync||gap>=960){rebuffer_count++;last_starvation=now;primed=0;pending_since=0;edge=0;phase=0;gap=0;}}else gap=0;
   STORE(&rd,r);ADD(&samples_played,played);requested+=n;silent_out+=n-produced;
   STORE(&live_queue_ms,(LOAD(&wr)-r)/48);STORE(&live_trim,trim_count);STORE(&live_underrun,underrun);STORE(&live_dropped,LOAD(&samples_dropped));
   h=M(render,4,HR(*)(P,U32,U32))(render,n,0);if(!OK(h))break;if(recording)out_count=oc;
  }
  if(now-stamp>=5000){dec("Interval ms=",now-stamp);stats();stamp=now;}
 }
 done:finish_capture();STORE(&live_queue_ms,0);STORE(&sync_permille,1000);STORE(&route_on,0);STORE(&device_active,0);if(started)M(c,11,HR(*)(P))(c);if(mmcss)AvRevertMmThreadCharacteristics(mmcss);if(f)CoTaskMemFree(f);release(render);release(c);if(event)CloseHandle(event);CoUninitialize();number("Audio exit HRESULT=",(U32)h);stats();logline("Speaker route OFF; stock TV and haptics retained.");
}
static U32 worker(P ignored){(void)ignored;P pinned=NULL;if(!GetModuleHandleExW(5,(CW)(U64)&worker,&pinned))return 1;if(!startlog(0))return 1;logline("VI-DualSenseAudio 0.0.14 free survey experimental");load_config();dec("GainPercent=",gain_percent);dec("HardwareVolume requested=",hardware_volume);dec("OutputMode=",output_mode);
 U64 start=GetTickCount64();while(!(title_base=locate())&&GetTickCount64()-start<60000)Sleep(50);
 if(!title_base){logline("Title not found; no modifications.");goto done;}number("Title base=",title_base);
 if(!install_routes())goto done;
 install_radio();
 start=GetTickCount64();while(LOAD(&speaker_group_id)<0&&GetTickCount64()-start<90000)Sleep(50);
 if(LOAD(&speaker_group_id)<0){logline("Pad group not created; route remains disabled.");goto done;}
 number("Pad group index=",(U32)LOAD(&speaker_group_id));number("Pad group address=",LOAD(&pad_group));
 start=GetTickCount64();while(!chain_mixer()){if(GetTickCount64()-start>30000){logline("Stock mixer hook not safely chainable; route remains disabled.");goto done;}Sleep(100);}
 P survey_thread=CreateThread(NULL,0,survey_worker,NULL,0,NULL);if(survey_thread)CloseHandle(survey_thread);else logline("Auto survey worker failed to start.");
 /* Retry only the endpoint; never recreate or repatch the game mixer. */
 for(;;){U32 gen=LOAD(&reconnect_gen);audio_session(gen);
  if(manager_now()!=LOAD(&pad_manager)){logline("Audio manager changed; game restart required.");break;}
  U64 retry=GetTickCount64();while(gen==LOAD(&reconnect_gen)&&(!LOAD(&auto_retry)||GetTickCount64()-retry<3000)){
   if(manager_now()!=LOAD(&pad_manager))goto done;Sleep(100);
  }
 }
 done:CloseHandle(logfile);return 0;}
I32 DllMain(P module,U32 reason,P reserved){(void)reserved;if(reason==1){self=module;DisableThreadLibraryCalls(module);P t=CreateThread(NULL,0,worker,NULL,0,NULL);if(t)CloseHandle(t);}return 1;}
int _fltused=0;
