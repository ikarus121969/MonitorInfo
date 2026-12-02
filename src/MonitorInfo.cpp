#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <setupapi.h>
#include <shellscalingapi.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <utility>
#include <iomanip>
#include <locale>
#include <map>
#include <mutex>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <cstdint>

// Rainmeter's native plugin ABI. Resolve its exported functions at runtime,
// avoiding a dependency on architecture-specific SDK import libraries.
using ReadString = LPCWSTR (WINAPI*)(void*, LPCWSTR, LPCWSTR, BOOL);
using ReadFormula = double (WINAPI*)(void*, LPCWSTR, double);
#define EXPORT extern "C" __declspec(dllexport)
#include "Core.hpp"
static std::vector<unsigned char> readEdid(const S& path) {
    // GUID_DEVINTERFACE_MONITOR, from Windows SDK.
    const GUID guid={0xe6f07b5f,0xee97,0x4a90,{0xb0,0x76,0x33,0xf5,0x7b,0xf4,0xea,0xa7}};
    HDEVINFO set=SetupDiGetClassDevsW(&guid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
    if(set==INVALID_HANDLE_VALUE)return {};
    std::vector<unsigned char> result;
    for(DWORD j=0;;j++) {
        SP_DEVICE_INTERFACE_DATA iface{}; iface.cbSize=sizeof(iface);
        if(!SetupDiEnumDeviceInterfaces(set,nullptr,&guid,j,&iface))break;
        DWORD bytes=0; SetupDiGetDeviceInterfaceDetailW(set,&iface,nullptr,0,&bytes,nullptr);
        if(!bytes)continue;
        std::vector<unsigned char> buffer(bytes);
        auto detail=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buffer.data()); detail->cbSize=sizeof(*detail);
        SP_DEVINFO_DATA dev{}; dev.cbSize=sizeof(dev);
        if(!SetupDiGetDeviceInterfaceDetailW(set,&iface,detail,bytes,nullptr,&dev))continue;
        if(_wcsicmp(detail->DevicePath,path.c_str())!=0)continue;
        HKEY key=SetupDiOpenDevRegKey(set,&dev,DICS_FLAG_GLOBAL,0,DIREG_DEV,KEY_READ);
        if(key==INVALID_HANDLE_VALUE)break;
        DWORD size=0,type=0;
        if(RegQueryValueExW(key,L"EDID",nullptr,&type,nullptr,&size)==ERROR_SUCCESS&&type==REG_BINARY&&size>=128&&size<=65536){
            result.resize(size); if(RegQueryValueExW(key,L"EDID",nullptr,&type,result.data(),&size)!=ERROR_SUCCESS)result.clear(); else result.resize(size);
        }
        RegCloseKey(key);break;
    }
    SetupDiDestroyDeviceInfoList(set);return result;
}
struct Monitor { Info info; S source,path; bool primary=false; int x=0,y=0; };
struct Desktop { S name; RECT work{}; bool primary=false; HMONITOR handle=nullptr; };
static BOOL CALLBACK enumMon(HMONITOR h,HDC,LPRECT,LPARAM ctx){MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);if(GetMonitorInfoW(h,reinterpret_cast<MONITORINFO*>(&mi))){auto& v=*reinterpret_cast<std::vector<Desktop>*>(ctx);v.push_back({mi.szDevice,mi.rcWork,(mi.dwFlags&MONITORINFOF_PRIMARY)!=0,h});}return TRUE;}
template<class T> static bool getInfo(T& v,DISPLAYCONFIG_DEVICE_INFO_TYPE type,LUID adapter,UINT32 id){v.header.type=type;v.header.size=sizeof(v);v.header.adapterId=adapter;v.header.id=id;return DisplayConfigGetDeviceInfo(&v.header)==ERROR_SUCCESS;}
// ABI-compatible with DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO (Windows 10).
struct AdvancedColor { DISPLAYCONFIG_DEVICE_INFO_HEADER header; UINT32 flags; UINT32 encoding; UINT32 bits; };
static std::vector<Monitor> collect(){
    std::vector<Desktop> desktops;EnumDisplayMonitors(nullptr,nullptr,enumMon,reinterpret_cast<LPARAM>(&desktops));
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;std::vector<DISPLAYCONFIG_MODE_INFO> modes;LONG status=ERROR_GEN_FAILURE;
    for(int attempt=0;attempt<4;attempt++){UINT32 np=0,nm=0;status=GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&np,&nm);if(status!=ERROR_SUCCESS)break;paths.resize(np);modes.resize(nm);status=QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&np,paths.data(),&nm,modes.data(),nullptr);if(status==ERROR_INSUFFICIENT_BUFFER)continue;if(status==ERROR_SUCCESS){paths.resize(np);modes.resize(nm);}break;}
    if(status!=ERROR_SUCCESS)return {};
    std::vector<Monitor> out;
    for(const auto& p:paths){Monitor mon;auto& i=mon.info;auto& t=p.targetInfo;auto& s=p.sourceInfo;
        DISPLAYCONFIG_SOURCE_DEVICE_NAME sn{};if(getInfo(sn,DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,s.adapterId,s.id))mon.source=sn.viewGdiDeviceName;
        DISPLAYCONFIG_TARGET_DEVICE_NAME tn{};if(getInfo(tn,DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,t.adapterId,t.id)){mon.path=tn.monitorDevicePath;str(i,L"Name",tn.monitorFriendlyDeviceName);str(i,L"DevicePath",mon.path);}
        uint32_t conn=static_cast<uint32_t>(t.outputTechnology);bool in=internal(conn),virt=conn==17;str(i,L"ConnectionType",connection(conn),conn==0xffffffffu?-1.0:double(conn));num(i,L"ConnectionTypeID",conn==0xffffffffu?-1.0:double(conn));if(conn!=0xffffffffu){num(i,L"IsInternal",in);num(i,L"IsVirtual",virt);}num(i,L"IsActive",1);
        auto ed=parseEdid(readEdid(mon.path),i);unsigned w=0,h=0,nw=0,nh=0;
        if(s.modeInfoIdx<modes.size()&&modes[s.modeInfoIdx].infoType==DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE){auto& sm=modes[s.modeInfoIdx].sourceMode;w=sm.width;h=sm.height;mon.x=sm.position.x;mon.y=sm.position.y;num(i,L"PositionX",mon.x);num(i,L"PositionY",mon.y);}
        if(w&&h){str(i,L"Resolution",res(w,h));num(i,L"ResolutionWidth",w);num(i,L"ResolutionHeight",h);str(i,L"Orientation",w>=h?L"Landscape":L"Portrait");}
        DISPLAYCONFIG_TARGET_PREFERRED_MODE pm{};if(ed.displayIdNative){nw=ed.nativeW;nh=ed.nativeH;}else if(getInfo(pm,DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_PREFERRED_MODE,t.adapterId,t.id)){nw=pm.width;nh=pm.height;}else{nw=ed.nativeW;nh=ed.nativeH;}
        if(nw&&nh){str(i,L"NativeResolution",res(nw,nh));num(i,L"NativeResolutionWidth",nw);num(i,L"NativeResolutionHeight",nh);}
        if(t.refreshRate.Denominator&&t.refreshRate.Numerator)num(i,L"RefreshRate",double(t.refreshRate.Numerator)/t.refreshRate.Denominator);
        if(t.rotation>=1&&t.rotation<=4)num(i,L"Rotation",(int(t.rotation)-1)*90);
        if(ed.w>0&&ed.h>0){double diag=std::hypot(ed.w,ed.h);num(i,L"PhysicalWidth",ed.w);num(i,L"PhysicalHeight",ed.h);num(i,L"DiagonalCM",diag);num(i,L"DiagonalInch",diag/2.54);if(nw&&nh)num(i,L"PPI",std::hypot(double(nw),double(nh))/(diag/2.54));}
        // EnumDisplaySettings lists modes for the source, so in cloned setups
        // this is the maximum offered at the current desktop resolution.
        if(!mon.source.empty()&&w&&h){DWORD maxHz=0;for(DWORD j=0;;j++){DEVMODEW dm{};dm.dmSize=sizeof(dm);if(!EnumDisplaySettingsW(mon.source.c_str(),j,&dm))break;if(dm.dmPelsWidth==w&&dm.dmPelsHeight==h&&dm.dmDisplayFrequency>1)maxHz=std::max(maxHz,dm.dmDisplayFrequency);}if(maxHz)num(i,L"MaxRefreshRate",maxHz);}
        AdvancedColor ac{};bool hasAdvancedColor=getInfo(ac,static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(9),t.adapterId,t.id);if(hasAdvancedColor){if(ac.bits)num(i,L"ColorDepth",ac.bits); // flags are advanced-color flags, not necessarily HDR (e.g. WCG SDR).
            // HDR is distinguished with the newer Advanced Color Info 2 below.
        }
        // DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2, Windows 11 SDK (type 15).
        struct Color2{DISPLAYCONFIG_DEVICE_INFO_HEADER header;UINT32 flags,encoding,bits,mode;}; Color2 c2{};
        if(getInfo(c2,static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(15),t.adapterId,t.id)){if(c2.bits)num(i,L"ColorDepth",c2.bits);num(i,L"HDRSupported",(c2.flags&16)!=0);num(i,L"HDREnabled",c2.mode==2);}else if(ed.hdrKnown){num(i,L"HDRSupported",ed.hdr);if(!ed.hdr || (hasAdvancedColor && !(ac.flags&2)))num(i,L"HDREnabled",0);}
        for(auto& d:desktops)if(_wcsicmp(d.name.c_str(),mon.source.c_str())==0){mon.primary=d.primary;num(i,L"IsPrimary",d.primary);num(i,L"WorkAreaWidth",d.work.right-d.work.left);num(i,L"WorkAreaHeight",d.work.bottom-d.work.top);
            // GetDpiForMonitor is process-awareness dependent; do not change Rainmeter's awareness.
            HMODULE lib=LoadLibraryW(L"Shcore.dll");if(lib){using Fn=HRESULT(WINAPI*)(HMONITOR,MONITOR_DPI_TYPE,UINT*,UINT*);auto fn=reinterpret_cast<Fn>(GetProcAddress(lib,"GetDpiForMonitor"));UINT dx=0,dy=0;if(fn&&SUCCEEDED(fn(d.handle,MDT_EFFECTIVE_DPI,&dx,&dy))&&dx)num(i,L"Scaling",dx*100.0/96.0);FreeLibrary(lib);}break;}
        classify(i,w,h,in,virt,ed.television,ed.projector,nw,nh);out.push_back(std::move(mon));
    }
    // Primary first, then stable source/target path ordering. Cloned outputs are separate targets.
    std::sort(out.begin(),out.end(),[](const Monitor&a,const Monitor&b){if(a.primary!=b.primary)return a.primary>b.primary;if(a.source!=b.source)return a.source<b.source;return a.path<b.path;});return out;
}
static std::mutex cacheMutex;static std::vector<Monitor> cache;static std::chrono::steady_clock::time_point last{};
static Value lookup(int index,const S& key){std::lock_guard<std::mutex> lock(cacheMutex);auto now=std::chrono::steady_clock::now();if(last.time_since_epoch().count()==0||now-last>=std::chrono::milliseconds(750)){cache=collect();last=std::chrono::steady_clock::now();}if(key==L"monitorcount")return {double(cache.size()),L"",true};const Monitor* m=nullptr;if(index==0){for(auto& x:cache)if(x.primary){m=&x;break;}}else if(index>0&&size_t(index)<=cache.size())m=&cache[index-1];if(!m){if(key==L"displaytype")return {0,L"Unknown Display",false};if(key==L"displaytypeid")return {0,L"",true};return {}; }auto it=m->info.find(key);return it==m->info.end()?Value{}:it->second;}
struct Measure{int monitor=1,decimals=2;S key=L"displaytype",text=L"Unknown Display";bool numeric=false;};
static HMODULE api(){return GetModuleHandleW(L"Rainmeter.dll");}
EXPORT void Initialize(void** data,void*){*data=new Measure;}
EXPORT void Reload(void* data,void* rm,double*){auto& m=*static_cast<Measure*>(data);auto mod=api();if(!mod)return;auto read=reinterpret_cast<ReadString>(GetProcAddress(mod,"RmReadString"));auto formula=reinterpret_cast<ReadFormula>(GetProcAddress(mod,"RmReadFormula"));if(read){auto p=read(rm,L"InfoType",L"DisplayType",TRUE);m.key=lower(p&&*p?p:L"DisplayType");}if(formula){double n=formula(rm,L"Monitor",1),d=formula(rm,L"Decimals",2);m.monitor=std::isfinite(n)&&n>=0&&n<=2147483647?int(n):-1;m.decimals=std::isfinite(d)?int(std::clamp(d,0.0,12.0)):2;}}
static bool numberKey(const S& k){static const wchar_t* keys[]={L"manufactureyear",L"manufactureweek",L"monitorcount",L"physicalwidth",L"physicalheight",L"diagonalcm",L"diagonalinch",L"ppi",L"displaytypeid",L"resolutionwidth",L"resolutionheight",L"nativeresolutionwidth",L"nativeresolutionheight",L"refreshrate",L"maxrefreshrate",L"colordepth",L"hdrsupported",L"hdrenabled",L"rotation",L"scaling",L"connectiontypeid",L"isprimary",L"isinternal",L"isactive",L"isvirtual",L"positionx",L"positiony",L"workareawidth",L"workareaheight"};for(auto p:keys)if(k==p)return true;return false;}
EXPORT double Update(void* data){auto& m=*static_cast<Measure*>(data);try{auto v=lookup(m.monitor,m.key);m.numeric=v.numeric||numberKey(m.key);if(m.numeric){double scale=std::pow(10.0,m.decimals);double n=std::round(v.number*scale)/scale;m.text.clear();return n;}m.text=v.text;return v.number;}catch(...){m.numeric=numberKey(m.key);m.text=L"Unknown";return -1;}}
EXPORT LPCWSTR GetString(void* data){auto& m=*static_cast<Measure*>(data);return m.numeric?nullptr:m.text.c_str();}
EXPORT void Finalize(void* data){delete static_cast<Measure*>(data);}
