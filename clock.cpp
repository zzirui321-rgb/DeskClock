#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <dwmapi.h>
#include <cstring>
#include <d2d1.h>
#include <dwrite_1.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <list>
#define WINRT_LEAN_AND_MEAN
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <bcrypt.h>
#include <ctime>
#include <string>


using Microsoft::WRL::ComPtr;
using std::clamp;
constexpr wchar_t prefs[] = L"Software\\DeskClock";
constexpr wchar_t runKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr UINT trayMsg = WM_APP + 1;
constexpr UINT clickTimer=4,displayTimer=6;
bool manualHide, skipRelease, allDisplays, moving;
constexpr UINT poll = 1, animate = 2;
constexpr int sizes[]={80,100,125}, minutes[]={25,10,5};
constexpr float levels[]={1.f,.80f,.55f};
int lang;
bool chinese() { return lang==1 || (!lang && PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_CHINESE); }
const wchar_t* tr(const wchar_t* zh,const wchar_t* en) { return chinese() ? zh : en; }
const wchar_t* timerName(int i) {
    const wchar_t* names[]={tr(L"专注",L"Focus"),tr(L"提醒",L"Timer"),tr(L"短休",L"Break")};
    return names[i];
}
constexpr UINT weatherTimer=3, resizeMsg=WM_APP+3;
HWND clockWindow;
NOTIFYICONDATAW tray{sizeof(tray)};
UINT trayRestart;
int mode,remaining=-1;
bool weatherOn,seconds,avoid=true;
ULONGLONG deadline,flash;
enum HideMode : DWORD { Never, FullscreenOnly, MaximizedOrFullscreen };
HideMode hideMode=FullscreenOnly;
int weatherCode=-1, temperature;
bool hourly;
DWORD setting(const wchar_t* name, DWORD fallback) {
    DWORD bytes = sizeof(fallback), value;
    return RegGetValueW(HKEY_CURRENT_USER,prefs,name,RRF_RT_REG_DWORD,nullptr,&value,&bytes)
        == ERROR_SUCCESS ? value : fallback;
}
void save(const wchar_t* name, DWORD value) {
    RegSetKeyValueW(HKEY_CURRENT_USER,prefs,name,REG_DWORD,&value,sizeof(value));
}
bool autostart(bool toggle = false) {
    wchar_t path[MAX_PATH+2] = L"\"", existing[MAX_PATH+2]{};
    DWORD len = GetModuleFileNameW(nullptr,path+1,MAX_PATH), bytes = sizeof(existing);
    if (!len || len >= MAX_PATH) return false;
    path[len+1] = L'"';
    bool enabled = RegGetValueW(HKEY_CURRENT_USER,runKey,L"DeskClock",RRF_RT_REG_SZ,
        nullptr,existing,&bytes) == ERROR_SUCCESS && !_wcsicmp(existing,path);
    if (toggle) {
        LSTATUS result = enabled ? RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,L"DeskClock") :
            RegSetKeyValueW(HKEY_CURRENT_USER,runKey,L"DeskClock",REG_SZ,path,(len+3)*sizeof(wchar_t));
        if (result != ERROR_SUCCESS) MessageBoxW(clockWindow,tr(L"无法更新开机自启设置。",L"Could not update the startup setting."),L"DeskClock",MB_OK);
    }
    return enabled;
}

const wchar_t* condition(int code) {
    if (code==0 || code==1) return tr(L"晴",L"Clear");
    if (code==2) return tr(L"多云",L"Cloudy");
    if (code==3) return tr(L"阴",L"Overcast");
    if (code==45 || code==48) return tr(L"雾",L"Fog");
    if (code>=51 && code<=57) return tr(L"细雨",L"Drizzle");
    if (code==61 || code==80) return tr(L"小雨",L"Light rain");
    if (code==63 || code==81) return tr(L"中雨",L"Moderate rain");
    if (code==65 || code==82) return tr(L"大雨",L"Heavy rain");
    if (code==66 || code==67) return tr(L"冻雨",L"Freezing rain");
    if ((code>=71 && code<=77) || code==85 || code==86) return tr(L"雪",L"Snow");
    return code==95 || code==96 || code==99 ? tr(L"雷雨",L"Thunderstorm") : nullptr;
}
using std::wstring;
using std::to_wstring;
namespace json=winrt::Windows::Data::Json;
constexpr wchar_t version[]=L"v1.1.4";
constexpr UINT updateTimer=5;
HANDLE guard;
constexpr wchar_t mutexName[]=L"Local\\LightDeskClock.Singleton";

struct Apartment {
    explicit Apartment(winrt::apartment_type type=winrt::apartment_type::multi_threaded){ winrt::init_apartment(type); }
    ~Apartment(){ winrt::uninit_apartment(); }
};
struct Internet {
    HINTERNET h;
    ~Internet(){ if(h) WinHttpCloseHandle(h); }
};
std::string get(const wchar_t* host,const wstring& path, DWORD limit=256*1024) {
    const auto agent=wstring(L"DeskClock/")+(version+1);
    Internet s{WinHttpOpen(agent.c_str(),WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if (!s.h) throw 1;
    WinHttpSetTimeouts(s.h,5000,5000,8000,12000);
    Internet conn{WinHttpConnect(s.h,host,INTERNET_DEFAULT_HTTPS_PORT,0)};
    if (!conn.h) throw 1;
    Internet req{WinHttpOpenRequest(conn.h,L"GET",path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    DWORD status=0, bytes=sizeof(status);
    if (!req.h || !WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0) || !WinHttpReceiveResponse(req.h,nullptr) ||
        !WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&bytes,nullptr) || status!=200) throw 1;
    std::string body;
    char buf[16384];
    for (;;) {
        DWORD n=0;
        if (!WinHttpReadData(req.h,buf,sizeof(buf),&n) || body.size()+n>limit) throw 1;
        if (!n) return body;
        body.append(buf,n);
    }
}
json::JsonObject object(const wchar_t* host,const wstring& path) {
    return json::JsonObject::Parse(winrt::to_hstring(get(host,path)));
}
struct Place { int lat=INT_MAX,lon=INT_MAX; wstring name; };
Place location;
bool manual;
ULONGLONG nextFix;
bool valid(double a,double b){return std::abs(a)<=90 && std::abs(b)<=180;}
wstring coords(const Place& p) {
    wchar_t s[64];
    swprintf_s(s,L"%.4f, %.4f",p.lat/10000.,p.lon/10000.);
    return s;
}
void storePlace(const Place& p) {
    location=p;
    save(L"Lat",p.lat); save(L"Lon",p.lon);
    RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"City",REG_SZ,p.name.c_str(),DWORD((p.name.size()+1)*sizeof(wchar_t)));
}
Place decodePlace(const json::JsonObject& obj) {
    auto number=[&](const wchar_t* key) {
        auto val=obj.GetNamedValue(key);
        if (val.ValueType()==json::JsonValueType::Number) return val.GetNumber();
        auto str=val.GetString();
        wchar_t* end;
        double d=wcstod(str.c_str(),&end);
        if (*end || end==str.c_str()) throw 1;
        return d;
    };
    double lat=number(L"latitude"),lon=number(L"longitude");
    if(!valid(lat,lon)) throw 1;
    wstring name;
    for(auto key:{L"name",L"city",L"admin2",L"admin1",L"region",L"country"}) {
        wstring part(obj.GetNamedString(key,L""));
        if(!part.empty() && name.find(part)==wstring::npos) {
            if (!name.empty()) name+=L" · ";
            name+=part;
        }
    }
    return {int(std::lround(lat*10000)),int(std::lround(lon*10000)),name.substr(0,120)};
}
struct Weather {
    Place place;
    bool locate,fixed;
    int temp,code;
} weather;
bool pending;
HANDLE weatherThread;
DWORD WINAPI weatherWorker(void*) {
    try {
        Apartment apartment;
        if(weather.locate) {
            try {weather.place=decodePlace(object(L"get.geojs.io",L"/v1/ip/geo.json"));weather.fixed=true;}
            catch (...) {
                try {weather.place=decodePlace(object(L"ipwho.is",L"/"));weather.fixed=true;}
                catch (...) {}
            }
        }
        const Place& p=weather.place;
        if(!valid(p.lat/10000.,p.lon/10000.)) throw 1;
        wchar_t path[200];
        swprintf_s(path,L"/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code&timezone=auto",
            p.lat/10000.,p.lon/10000.);
        auto obj=object(L"api.open-meteo.com",path).GetNamedObject(L"current");
        double t=obj.GetNamedNumber(L"temperature_2m"), c=obj.GetNamedNumber(L"weather_code");
        if(std::abs(t)<=100 && c>=0 && c<=99 && c==int(c)) {
            weather.temp=int(std::lround(t)); weather.code=int(c);
        }
    } catch (...) {}

    return 0;
}
void requestWeather(bool refresh=false) {
    if(refresh) nextFix=0;
    if(weatherThread){pending=true;return;}
    if(!weatherOn) return;
    weather={location,!manual && GetTickCount64()>=nextFix,false,0,-1};
    weatherThread=CreateThread(nullptr,0,weatherWorker,nullptr,0,nullptr);
}
HWND searchDialog;
HANDLE searchThread;
wstring query;
bool searchChinese,searchOK;
std::vector<Place> results;
void searchPlaces() {
    double a,b;
    wchar_t extra;
    if(swscanf_s(query.c_str(),L" %lf , %lf %c",&a,&b,&extra,1u)==2 && valid(a,b)) {
        results.push_back({int(std::lround(a*10000)),int(std::lround(b*10000)),L""});
        return;
    }
    if(query.find_first_not_of(L"0123456789., -+，")==wstring::npos) return;
    wstring path=L"/v1/search?count=10&language=";
    path+=searchChinese ? L"zh&name=" : L"en&name=";
    for(unsigned char ch:winrt::to_string(query)) {
        wchar_t hex[4]; swprintf_s(hex,L"%%%02X",unsigned(ch));path+=hex;
    }
    auto root=object(L"geocoding-api.open-meteo.com",path);
    if(!root.HasKey(L"results")) return;
    auto list=root.GetNamedArray(L"results");
    for(unsigned i=0;i<list.Size();++i) results.push_back(decodePlace(list.GetObjectAt(i)));
}
DWORD WINAPI searchWorker(void*) {
    bool ok=false;
    try {Apartment apartment;searchPlaces();ok=true;} catch (...) {}
    searchOK=ok;
    return 0;
}
INT_PTR CALLBACK locationProc(HWND d,UINT msg,WPARAM wp,LPARAM) {
    switch(msg) {
    case WM_INITDIALOG:
        searchDialog=d;
        SetWindowTextW(d,tr(L"天气位置",L"Weather location"));
        SetDlgItemTextW(d,100,tr(L"城市、区县或纬度, 经度",L"City, district or latitude, longitude"));
        SetDlgItemTextW(d,102,tr(L"搜索",L"Search"));
        SetDlgItemTextW(d,IDOK,tr(L"使用此位置",L"Use location"));
        SetDlgItemTextW(d,IDCANCEL,tr(L"取消",L"Cancel"));
        SendDlgItemMessageW(d,101,EM_SETLIMITTEXT,80,0);
        EnableWindow(GetDlgItem(d,IDOK),FALSE);
        return TRUE;
    case WM_COMMAND:
        switch(LOWORD(wp)){
        case IDCANCEL: EndDialog(d,0); return TRUE;
        case 101:
            if(HIWORD(wp)==EN_CHANGE){
                SendMessageW(d,DM_SETDEFID,102,0);
                EnableWindow(GetDlgItem(d,IDOK),FALSE);
                SendDlgItemMessageW(d,103,LB_RESETCONTENT,0,0);
            }
            break;
        case 102: {
            if(searchThread) return TRUE;
            wchar_t text[81]{};
            if(!GetDlgItemTextW(d,101,text,_countof(text))) return TRUE;
            query=text; searchChinese=chinese(); results.clear();
            std::replace(query.begin(),query.end(),L'，',L',');
            SendDlgItemMessageW(d,103,LB_RESETCONTENT,0,0);
            EnableWindow(GetDlgItem(d,IDOK),FALSE);
            searchThread=CreateThread(nullptr,0,searchWorker,nullptr,0,nullptr);
            SetDlgItemTextW(d,104,searchThread ? tr(L"搜索中…",L"Searching…") : tr(L"无法搜索",L"Search failed"));
            EnableWindow(GetDlgItem(d,102),!searchThread);
            EnableWindow(GetDlgItem(d,101),!searchThread);
            return TRUE;
        }
        case 103:
            if(HIWORD(wp)!=LBN_DBLCLK) break;
            [[fallthrough]];
        case IDOK: {
            int i=int(SendDlgItemMessageW(d,103,LB_GETCURSEL,0,0));
            if(!searchThread && i>=0 && size_t(i)<results.size()){
                manual=true; save(L"ManualLocation",1); storePlace(results[i]);
                EndDialog(d,1);
            }
            return TRUE;
        }
        }
        break;
    case WM_DESTROY: searchDialog=nullptr; break;
    }
    return FALSE;
}
void showResults(bool ok) {
    if(!searchDialog) return;
    HWND d=searchDialog;
    EnableWindow(GetDlgItem(d,102),TRUE);
    EnableWindow(GetDlgItem(d,101),TRUE);
    if(!ok || results.empty()){
        SetDlgItemTextW(d,104,ok ? tr(L"未找到，请尝试拼音或坐标。",L"No matches. Try coordinates.") :
            tr(L"联网失败，请重试。",L"Connection failed. Try again."));
        return;
    }
    for(const auto& p:results) {
        auto line=p.name+L"   "+coords(p);
        SendDlgItemMessageW(d,103,LB_ADDSTRING,0,LPARAM(line.c_str()));
    }
    SendDlgItemMessageW(d,103,LB_SETCURSEL,0,0);
    SetDlgItemTextW(d,104,tr(L"确认地点后再应用。",L"Check the location before applying."));
    EnableWindow(GetDlgItem(d,IDOK),TRUE);
    SendMessageW(d,DM_SETDEFID,IDOK,0);
    SetFocus(GetDlgItem(d,103));
}
struct Release { wstring tag,digest,notes; DWORD bytes{}; };
Release available,offer;
HANDLE updateThread;
bool autoUpdate=true,installing,notifyUser,updateOK,confirming,swapping,quitting;
wstring staged;
unsigned long long versionNumber(const wstring& s) {
    unsigned long long n=0;
    size_t i=1;
    if(s.empty() || s[0]!=L'v') return 0;
    for(int j=0;j<3;++j){
        if(j && (i>=s.size() || s[i++]!=L'.')) return 0;
        size_t begin=i;
        unsigned part=0;
        while(i<s.size() && s[i]>=L'0' && s[i]<=L'9'){
            part=part*10+s[i++]-L'0';
            if(part>65535) return 0;
        }
        if(begin==i || (i>begin+1 && s[begin]==L'0')) return 0;
        n=n*65536+part;
    }
    return i==s.size()?n:0;
}
wstring package(const wstring& tag){return L"DeskClock-"+tag+L"-win-x64";}
Release inspectRelease(const json::JsonObject& doc) {
    Release r;
    r.tag=doc.GetNamedString(L"tag_name");
    if(!versionNumber(r.tag) || doc.GetNamedBoolean(L"draft") || doc.GetNamedBoolean(L"prerelease")) throw 1;
    if(versionNumber(r.tag)<=versionNumber(version)) return {};
    auto assets=doc.GetNamedArray(L"assets");
    for(unsigned i=0;i<assets.Size();++i){
        auto a=assets.GetObjectAt(i);
        if(a.GetNamedString(L"name")!=package(r.tag)+L".zip") continue;
        r.digest=a.GetNamedString(L"digest");
        double size=a.GetNamedNumber(L"size");
        if(r.digest.size()!=71 || r.digest.substr(0,7)!=L"sha256:" || size<64 || size>8388608) throw 1;
        r.bytes=DWORD(size);
        r.notes=doc.GetNamedString(L"body",L"");
        return r;
    }
    throw 1;
}
wstring exePath(){
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    return n && n<MAX_PATH ? path : L"";
}
bool matchesVersion(const wstring& file,const wstring& tag){
    DWORD size=GetFileVersionInfoSizeW(file.c_str(),nullptr);
    std::vector<BYTE> data(size);
    VS_FIXEDFILEINFO* v=nullptr; UINT len=0;
    return size && GetFileVersionInfoW(file.c_str(),0,size,data.data()) &&
        VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&v),&len) && len>=sizeof(*v) &&
        (ULONGLONG(v->dwFileVersionMS)*65536+HIWORD(v->dwFileVersionLS))==versionNumber(tag);
}
wstring stagePackage(const Release& r,std::string& zip){
    BYTE hash[32];
    if(zip.size()!=r.bytes || zip.size()<30 || BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,
        reinterpret_cast<BYTE*>(zip.data()),r.bytes,hash,32)!=0) throw 1;
    wstring digest=L"sha256:";
    for(BYTE b:hash){wchar_t hex[3];swprintf_s(hex,L"%02x",unsigned(b));digest+=hex;}
    if(digest!=r.digest) throw 1;
    // The release packer stores DeskClock.exe first, uncompressed. No archive paths are extracted.
    auto field=[&](int offset,int count=2){DWORD n=0;memcpy(&n,zip.data()+offset,count);return n;};
    auto name=winrt::to_string(package(r.tag)+L"/DeskClock.exe");
    DWORD size=field(18,4), start=30+field(26)+field(28);
    if(field(0,4)!=0x04034b50 || field(6)!=0 || field(8)!=0 || field(26)!=name.size() ||
        zip.compare(30,name.size(),name) || size!=field(22,4) || size<1024 || start>zip.size() ||
        size>zip.size()-start || zip.compare(start,2,"MZ")) throw 1;
    auto path=exePath();
    if(path.empty()) throw 1;
    path+=L"."+to_wstring(GetCurrentProcessId())+L".new.exe";
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) throw 1;
    DWORD written=0;
    bool ok=WriteFile(f,zip.data()+start,size,&written,nullptr) && written==size && FlushFileBuffers(f);
    CloseHandle(f);
    if(!ok || !matchesVersion(path,r.tag)){ DeleteFileW(path.c_str()); throw 1; }
    return path;
}
bool recoveryFailed=false;
wstring backupPath;
// Track only backups created by this updater. A matching filename alone is not ownership.
struct Backup {
    wchar_t tag[24]{};
    DWORD index{};
    FILE_ID_INFO id{};
    BYTE digest[32]{};
};
bool identifyBackup(HANDLE file,Backup& b){
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(file,&info) || info.nNumberOfLinks!=1 ||
       (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) || info.nFileSizeHigh ||
       !info.nFileSizeLow || info.nFileSizeLow>8388608 ||
       !GetFileInformationByHandleEx(file,FileIdInfo,&b.id,sizeof(b.id))) return false;
    std::vector<BYTE> data(info.nFileSizeLow);
    DWORD read{};
    return ReadFile(file,data.data(),info.nFileSizeLow,&read,nullptr) && read==info.nFileSizeLow &&
        BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,data.data(),read,b.digest,sizeof(b.digest))==0;
}
wstring backupName(const wstring& exe,const Backup& b){
    return exe+L"."+b.tag+L".bak"+(b.index ? L"."+to_wstring(b.index) : L"");
}
void retainBackup(const wstring& exe,Backup& current){
    HANDLE f=CreateFileW(backupPath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE) return;
    bool ok=identifyBackup(f,current);
    CloseHandle(f);
    if(!ok) return;
    Backup old{};
    DWORD bytes=sizeof(old);
    const auto key=L"Backup:"+exe;
    bool known=RegGetValueW(HKEY_CURRENT_USER,prefs,key.c_str(),RRF_RT_REG_BINARY,nullptr,&old,&bytes)==ERROR_SUCCESS;
    if(RegSetKeyValueW(HKEY_CURRENT_USER,prefs,key.c_str(),REG_BINARY,&current,sizeof(current))!=ERROR_SUCCESS ||
       !known || bytes!=sizeof(old) || old.tag[_countof(old.tag)-1] || !versionNumber(old.tag)) return;
    auto path=backupName(exe,old);
    if(path==backupPath) return;
    f=CreateFileW(path.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE) return;
    Backup actual{};
    if(identifyBackup(f,actual) && !memcmp(&old.id,&actual.id,sizeof(old.id)) &&
       !memcmp(old.digest,actual.digest,sizeof(old.digest))){
        FILE_DISPOSITION_INFO remove{TRUE};
        SetFileInformationByHandle(f,FileDispositionInfo,&remove,sizeof(remove));
    }
    CloseHandle(f);
}
bool restoreBackup(const wstring& exe){
    if(MoveFileExW(backupPath.c_str(),exe.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    recoveryFailed=true;
    return false;
}
bool swapVersion(){
    auto exe=exePath();
    if(exe.empty() || staged.empty()) return false;
    Backup current{};
    wcscpy_s(current.tag,version);
    backupPath=backupName(exe,current);
    while(GetFileAttributesW(backupPath.c_str())!=INVALID_FILE_ATTRIBUTES){
        ++current.index;
        backupPath=backupName(exe,current);
    }
    if(GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE ready=CreateEventW(&sa,TRUE,FALSE,nullptr);
    if(!ready) return false;
    bool success=false;
    if(ReplaceFileW(exe.c_str(),staged.c_str(),backupPath.c_str(),0,nullptr,nullptr)){
        CloseHandle(guard);guard=nullptr;
        STARTUPINFOW si{sizeof(si)}; PROCESS_INFORMATION pi{};
        auto cmd=L"\""+exe+L"\" --updated "+to_wstring(ULONG_PTR(ready));
        if(CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,0,nullptr,nullptr,&si,&pi)){
            HANDLE waits[]={pi.hProcess,ready};
            DWORD state=WaitForMultipleObjects(2,waits,FALSE,15000);
            success=state==WAIT_OBJECT_0+1 && WaitForSingleObject(pi.hProcess,500)==WAIT_TIMEOUT;
            if(!success && WaitForSingleObject(pi.hProcess,0)==WAIT_TIMEOUT){
                if(TerminateProcess(pi.hProcess,1)) WaitForSingleObject(pi.hProcess,3000);
            }
            CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
        }
        if(!success){
            guard=CreateMutexW(nullptr,FALSE,mutexName);
            restoreBackup(exe);
        }
    } else if(GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES) restoreBackup(exe);
    CloseHandle(ready);
    // Cleanup is best-effort and must never undo a successful handoff.
    if(success) try { retainBackup(exe,current); } catch(const std::bad_alloc&) {}
    return success;
}
DWORD WINAPI swapWorker(void*){
    updateOK=swapVersion();
    return 0;
}
DWORD WINAPI updateWorker(void*) {
    updateOK=false;
    try {
        Apartment apartment;
        if(installing){
            auto data=get(L"github.com",L"/zzirui321-rgb/DeskClock/releases/download/"+offer.tag+L"/"+package(offer.tag)+L".zip",8388608);
            staged=stagePackage(offer,data);
        } else offer=inspectRelease(object(L"api.github.com",L"/repos/zzirui321-rgb/DeskClock/releases/latest"));
        updateOK=true;
    }catch(...){}
    return 0;
}
void notice(const wchar_t* text){
    MessageBoxW(clockWindow,text,L"DeskClock",MB_OK|MB_ICONINFORMATION|MB_TOPMOST);
}
void startUpdate(bool user,bool install=false){
    if(confirming || quitting) return;
    if(updateThread){notifyUser|=user;return;}
    DWORD now=DWORD(time(nullptr)), last=setting(L"LastCheck",0);
    if(!user && (!autoUpdate || (last<=now && now-last<86400))) return;
    installing=install;notifyUser=user;
    if(install) offer=available;
    updateThread=CreateThread(nullptr,0,updateWorker,nullptr,0,nullptr);
    if(updateThread && !install) save(L"LastCheck",now);
    if(!updateThread && user) notice(tr(L"无法启动更新检查。",L"Could not start update check."));
}
void offerUpdate(){
    if(confirming || updateThread) return;
    if(deadline){notice(tr(L"请在倒计时结束后更新。",L"Finish the countdown before updating."));return;}
    auto notes=available.notes;
    auto i=notes.find(chinese()?L"### 简体中文":L"### English");
    if(i!=wstring::npos){i=notes.find(L'\n',i);if(i!=wstring::npos) notes=notes.substr(i+1);}
    auto end=notes.find(L"\n###");
    if(end!=wstring::npos) notes.resize(end);
    while((i=notes.find(L"**"))!=wstring::npos) notes.erase(i,2);
    auto text=L"DeskClock "+wstring(version)+L" → "+available.tag+L"  ·  "+to_wstring((available.bytes+1023)/1024)+L" KiB\n\n"+
        notes.substr(0,540)+tr(L"\n\n下载、校验并重启时钟？",L"\n\nDownload, verify and restart DeskClock?");
    confirming=true;
    int choice=MessageBoxW(clockWindow,text.c_str(),L"DeskClock",MB_YESNO|MB_DEFBUTTON2|MB_ICONINFORMATION|MB_TOPMOST);
    confirming=false;
    if(choice==IDYES) startUpdate(true,true);
}

bool shouldHide(HWND hwnd) {
    if (hideMode==Never) return false;
    HWND fg=GetForegroundWindow();
    if (!fg || fg==hwnd || fg==GetShellWindow() || IsIconic(fg)) return false;
    HMONITOR clockMon=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
    if (MonitorFromWindow(fg,MONITOR_DEFAULTTONEAREST)!=clockMon) return false;
    wchar_t cls[64]{};
    GetClassNameW(fg,cls,64);
    if (!wcscmp(cls,L"Progman") || !wcscmp(cls,L"WorkerW")) return false;
    if (hideMode==MaximizedOrFullscreen && IsZoomed(fg)) return true;
    QUERY_USER_NOTIFICATION_STATE state{};
    if (SUCCEEDED(SHQueryUserNotificationState(&state)) && (state==QUNS_RUNNING_D3D_FULL_SCREEN || state==QUNS_PRESENTATION_MODE)) return true;
    MONITORINFO mi{sizeof(mi)}; RECT r;
    DWORD style=static_cast<DWORD>(GetWindowLongPtrW(fg,GWL_STYLE));
    if ((style&WS_CAPTION)==WS_CAPTION || (style&WS_THICKFRAME)!=0) return false;
    if (!GetMonitorInfoW(clockMon,&mi)) return false;
    if (FAILED(DwmGetWindowAttribute(fg,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r))) && !GetWindowRect(fg,&r)) return false;
    const RECT& m=mi.rcMonitor;
    return r.left<=m.left && r.top<=m.top && r.right>=m.right && r.bottom>=m.bottom;
}

struct Surface {
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ original{};
    DWORD* pixels{};
    int w{}, h{};
    bool resize(int width,int height) {
        if (!dc) dc=CreateCompatibleDC(nullptr);
        if (!dc) return false;
        if (bitmap && width==w && height==h) return true;
        if (bitmap) { SelectObject(dc,original); DeleteObject(bitmap); }
        BITMAPINFO bi{};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB};
        bitmap = CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        if (!bitmap) return false;
        original = SelectObject(dc,bitmap);
        w=width; h=height;
        return true;
    }
    ~Surface() {
        if (bitmap) { SelectObject(dc,original); DeleteObject(bitmap); }
        DeleteDC(dc);
    }
};
ComPtr<ID2D1Factory> factory;
ComPtr<IDWriteFactory> writeFactory;
ComPtr<IDWriteTypography> tabular;
const wchar_t* family = L"Segoe UI";

bool initType() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(writeFactory.GetAddressOf())))) return false;
    ComPtr<IDWriteFontCollection> fonts;
    UINT32 index; BOOL found;
    if (SUCCEEDED(writeFactory->GetSystemFontCollection(&fonts)) &&
        SUCCEEDED(fonts->FindFamilyName(L"Segoe UI Variable Display",&index,&found)) && found)
        family=L"Segoe UI Variable Display";
    if (FAILED(writeFactory->CreateTypography(&tabular))) return false;
    return SUCCEEDED(tabular->AddFontFeature({DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES,1}));
}

struct Run {
    ComPtr<IDWriteTextLayout> layout;
    float width{};
    bool make(const wchar_t* text,IDWriteTextFormat* format,float tracking) {
        UINT32 n=static_cast<UINT32>(wcslen(text));
        if (FAILED(writeFactory->CreateTextLayout(text,n,format,640,100,&layout))) return false;
        DWRITE_TEXT_RANGE all{0,n};
        ComPtr<IDWriteTextLayout1> modern;
        if (SUCCEEDED(layout.As(&modern))) modern->SetCharacterSpacing(0,tracking,0,all);
        layout->SetTypography(tabular.Get(),all);
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        width=metrics.widthIncludingTrailingWhitespace;
        return true;
    }
};

struct Fade {
    float from{},to{};
    ULONGLONG start{};
    float value(ULONGLONG now) const {
        float t=std::min(1.f,float(now-start)/240);
        return from+(to-from)*t*t*(3-2*t);
    }
    void aim(HWND hwnd,float next,ULONGLONG now) {
        if (next==to) return;
        from=value(now); to=next; start=now;
        SetTimer(hwnd,animate,16,nullptr);
    }
    bool active(ULONGLONG now) const { return now-start<240 && from!=to; }
};

struct Clock {
HWND hwnd{};
HMONITOR activeScreen{};
UINT dpi=96;
int percent=100,level{},stamp=-1,captionWidth{},wheelDelta{},previousHour=-1;
bool hidden{},placed{},dark{},hovered{};
ULONGLONG chime{},minuteFade{},lastFullscreen{},scaling{},lastSample{};
float scale=1,scaleFrom{};
POINT scaleCenter{},layoutAnchor{};
Surface frame,sample;
ComPtr<ID2D1DCRenderTarget> target;
std::vector<BYTE> glyph,halo,panelFill,panelEdge,oldGlyph,oldHalo;
Fade theme,opacity{1,1},tint[3];
int canvasWidth() const { return std::max(seconds ? 210 : 184,captionWidth); }

// Sliding box filters use a constant number of operations per pixel at every DPI.
void blurAxis(const std::vector<BYTE>& src,std::vector<BYTE>& dst,int radius,bool vertical) {
    int stride=vertical ? frame.w : 1, length=vertical ? frame.h : frame.w;
    int lines=vertical ? frame.w : frame.h;
    for (int line=0;line<lines;++line) {
        int base=vertical ? line : line*frame.w, sum=0;
        for (int i=0;i<=radius && i<length;++i) sum+=src[base+i*stride];
        for (int i=0;i<length;++i) {
            dst[base+i*stride]=static_cast<BYTE>(sum/(2*radius+1));
            if (i>=radius) sum-=src[base+(i-radius)*stride];
            if (i+radius+1<length) sum+=src[base+(i+radius+1)*stride];
        }
    }
}

void weatherIcon(float x,float y,ID2D1SolidColorBrush* pen) {
    target->SetTransform(D2D1::Matrix3x2F::Translation(x,y));
    auto line=[&](float a,float b,float c,float d) { target->DrawLine({a,b},{c,d},pen,1.2f); };
    if (weatherCode<=1) {
        target->DrawEllipse({{10,10},4,4},pen,1.3f);
        for (int i=0;i<8;++i) {
            float a=i*.78539816f, u=std::cos(a),v=std::sin(a);
            line(10+6*u,10+6*v,10+9*u,10+9*v);
        }
    } else {
        bool wet=weatherCode>3;
        target->SetTransform(D2D1::Matrix3x2F::Translation(x,y+(wet ? -2.f : 1.f)));
        if (weatherCode==2) { line(15,1,14,3); line(19,4,16,5); line(10,0,10,2); }
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if (SUCCEEDED(factory->CreatePathGeometry(&path)) && SUCCEEDED(path->Open(&sink))) {
            sink->BeginFigure({5,15},D2D1_FIGURE_BEGIN_FILLED);
            sink->AddBezier({{0,15},{0,8},{5,8}});
            sink->AddBezier({{6,1},{15,2},{15,8}});
            sink->AddBezier({{20,8},{20,15},{15,15}});
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            if (SUCCEEDED(sink->Close())) {
                target->DrawGeometry(path.Get(),pen,1.3f);
            }
        }
        if (weatherCode==45 || weatherCode==48) { line(3,18,17,18); line(6,21,14,21); }
        else if (weatherCode>=95) { line(11,16,8,19); line(8,19,12,19); line(12,19,9,22); }
        else if ((weatherCode>=71 && weatherCode<=77) || weatherCode>=85) {
            for (float i:{6.f,10.f,14.f}) target->FillEllipse({{i,19},1,1},pen);
        } else if (wet) {
            int count=weatherCode==65 || weatherCode==67 || weatherCode==82 ? 3 :
                      weatherCode==63 || weatherCode==81 ? 2 : 1;
            float penAlpha=pen->GetOpacity();
            pen->SetOpacity(penAlpha*(.52f+.16f*count));
            for (int i=0;i<count;++i) {
                float start=10.5f+4.5f*(i-.5f*(count-1));
                line(start,17,start-1.3f,19.5f+.7f*count);
            }
            pen->SetOpacity(penAlpha);
        }
    }
    target->SetTransform(D2D1::Matrix3x2F::Identity());
}

bool rasterize(const SYSTEMTIME& t) {
    RECT bounds{0,0,frame.w,frame.h};
    if (!target) {
        auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        if (FAILED(factory->CreateDCRenderTarget(&props,&target))) return false;
    }
    if (FAILED(target->BindDC(frame.dc,&bounds))) return false;
    target->SetDpi(dpi*scale,dpi*scale);
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<IDWriteTextFormat> large, dateFormat, secondsFormat;
    auto format=[&](float height,DWRITE_FONT_WEIGHT weight,IDWriteTextFormat** out) {
        return writeFactory->CreateTextFormat(family,nullptr,weight,DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,height,tr(L"zh-CN",L"en-US"),out);
    };
    if (FAILED(target->CreateSolidColorBrush(D2D1::ColorF(1,1,1),&brush)) ||
        FAILED(format(48,DWRITE_FONT_WEIGHT_SEMI_LIGHT,&large)) ||
        (seconds && FAILED(format(26.4f,DWRITE_FONT_WEIGHT_NORMAL,&secondsFormat))) ||
        FAILED(format(moving ? 12.f : 16.f,DWRITE_FONT_WEIGHT_NORMAL,&dateFormat))) return false;
    wchar_t hour[4], minute[4], second[4], date[96], title[144];
    swprintf_s(hour,L"%02u",t.wHour); swprintf_s(minute,L"%02u",t.wMinute);
    swprintf_s(second,L"%02u",t.wSecond);
    bool showWeather=weatherOn && weatherCode>=0 && !moving && !deadline && !flash;
    wchar_t degrees[12]{}, detail[32]{};
    if (moving) wcscpy_s(date,tr(L"拖动 · 滚轮缩放 · 松手锁定",L"Drag · Scroll to resize"));
    else if (deadline || flash) swprintf_s(date,L"%s %02d:%02d",timerName(mode),remaining/60,remaining%60);
    else if (chinese()) swprintf_s(date,L"%u月%u日  周%c",t.wMonth,t.wDay,L"日一二三四五六"[t.wDayOfWeek]);
    else GetDateFormatEx(L"en-US",0,&t,L"ddd, MMM d",date,_countof(date),nullptr);
    if (showWeather) {
        swprintf_s(degrees,L"%d°",temperature);
        swprintf_s(detail,L" · %s %s",condition(weatherCode),degrees);
    }
    swprintf_s(title,L"%s:%s%s%s  %s%s",hour,minute,seconds?L":":L"",seconds?second:L"",date,detail);
    Run hours,mins,secs,calendar,temperatureRun;
    if (!hours.make(hour,large.Get(),-.95f) || !mins.make(minute,large.Get(),-.95f) ||
        !calendar.make(date,dateFormat.Get(),moving ? 0.f : .4f) ||
        (seconds && !secs.make(second,secondsFormat.Get(),-.3f)) ||
        (showWeather && !temperatureRun.make(degrees,dateFormat.Get(),.15f))) return false;
    float row=calendar.width+(showWeather ? 44+temperatureRun.width : 0);
    int oldWidth=canvasWidth();
    if (!moving) captionWidth=int(std::ceil(row))+32;
    if (canvasWidth()!=oldWidth) PostMessageW(hwnd,resizeMsg,0,0);
    target->BeginDraw();
    target->Clear(D2D1::ColorF(0,0,0,0));
    auto draw=[&](Run& run,float x,float y) {
        target->DrawTextLayout({x,y},run.layout.Get(),brush.Get());
    };
    float x=(canvasWidth()-hours.width-12-mins.width-(seconds ? 7+secs.width : 0))/2;
    draw(hours,x,9);
    x+=hours.width;
    brush->SetOpacity(.82f);
    for (float y:{36.f,52.f}) target->FillEllipse({{x+6,y},1.7f,1.7f},brush.Get());
    brush->SetOpacity(1);
    draw(mins,x+12,9);
    if (seconds) draw(secs,x+19+mins.width,32.4f);
    x=(canvasWidth()-row)/2;
    draw(calendar,x,moving ? 70.f : 71.f);
    if (showWeather) {
        x+=calendar.width;
        brush->SetOpacity(.42f);
        target->DrawLine({x+10,75},{x+10,89},brush.Get(),1);
        brush->SetOpacity(1);
        weatherIcon(x+19,70.5f,brush.Get());
        draw(temperatureRun,x+44,71);
    }
    if (FAILED(target->EndDraw())) { target.Reset(); return false; }
    GdiFlush();
    for (size_t i=0;i<glyph.size();++i) glyph[i]=static_cast<BYTE>(frame.pixels[i]>>24);
    int radius=std::max(1,int(std::lround(4*dpi/96.f)));
    std::vector<BYTE> temp(glyph.size());
    blurAxis(glyph,temp,radius,false);
    blurAxis(temp,halo,radius,true);
    blurAxis(halo,temp,radius,false);
    blurAxis(temp,halo,radius,true);
    BYTE peak=*std::max_element(halo.begin(),halo.end());
    if (peak) for (auto& v:halo) v=static_cast<BYTE>(255*v/peak);
    SetWindowTextW(hwnd,title);
    return true;
}

void present(ULONGLONG now) {
    float mix=theme.value(now), visibility=opacity.value(now);
    if (chime) {
        float phase=std::min(1.f,float(now-chime)/1500);
        visibility*=.83f+.17f*std::cos(phase*12.56637f);
        if (phase>=1) chime=0;
    }
    float rgb[3];
    bool coloring=false;
    for (int i=0;i<3;++i) {
        rgb[i]=clamp(245.f-221.f*mix+tint[i].value(now),12.f,253.f);
        coloring|=tint[i].active(now);
    }
    if (flash) {
        float phase=std::min(1.f,float(now-flash)/2000);
        visibility*=.78f+.22f*std::cos(phase*18.849556f);
    }
    int cutoff=int(66*dpi*scale/96);
    float blendIn=std::min(1.f,float(now-minuteFade)/160);
    if (blendIn>=1) minuteFade=0;
    for (int y=0;y<frame.h;++y) {
        float inkOpacity=y<cutoff ? .90f-.04f*mix : .72f-.06f*mix;
        for (int x=0;x<frame.w;++x) {
            int i=y*frame.w+x;
            float ink=glyph[i], glow=halo[i];
            if (minuteFade && y<cutoff) {
                ink+=(oldGlyph[i]-ink)*(1-blendIn);
                glow+=(oldHalo[i]-glow)*(1-blendIn);
            }
            float a=ink/255.f*inkOpacity;
            float shadow=glow/255.f*(.36f+.06f*mix)*(1-a);
            float glass=moving ? (.10f*panelFill[i]+.24f*panelEdge[i])/255.f*(1-a-shadow) : 0;
            auto channel=[&](float tone) {
                return DWORD(std::lround(a*tone+255*(shadow*mix+glass*(1-mix))));
            };
            DWORD alpha=DWORD(std::lround(255*(a+shadow+glass)));
            frame.pixels[i]=(alpha<<24)|(channel(rgb[0])<<16)|(channel(rgb[1])<<8)|channel(rgb[2]);
        }
    }
    SIZE size{frame.w,frame.h}; POINT src{};
    BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(std::lround(255*visibility)),AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd,nullptr,nullptr,&size,frame.dc,&src,0,&blend,ULW_ALPHA);
    if (!scaling && !flash && !chime && !minuteFade && !coloring && !theme.active(now) && !opacity.active(now)) KillTimer(hwnd,animate);
}

void detectTheme(const RECT& r,ULONGLONG now) {
    HDC screen=GetDC(nullptr);
    BOOL ok=BitBlt(sample.dc,0,0,frame.w,frame.h,screen,r.left,r.top,SRCCOPY);
    ReleaseDC(nullptr,screen);
    if (!ok) return;
    GdiFlush();
    int sum=0,count=0,channels[3]{};
    // At most one transparent sample per tile prevents empty margins dominating the vote.
    for (int row=0;row<6;++row) for (int col=0;col<8;++col) {
        int x0=col*frame.w/8, x1=(col+1)*frame.w/8;
        int y0=row*frame.h/6, y1=(row+1)*frame.h/6;
        int n=(x1-x0)*(y1-y0);
        for (int k=0;k<n;k+=3) {
            int offset=(n/2+(x1-x0)/2+k)%n;
            int i=(y0+offset/(x1-x0))*frame.w+x0+offset%(x1-x0);
            if (stamp>=0 && (frame.pixels[i]>>24)>=12) continue;
            DWORD p=sample.pixels[i];
            for (int j=0;j<3;++j) channels[j]+=(p>>(16-j*8))&255;
            sum+=(54*((p>>16)&255)+183*((p>>8)&255)+19*(p&255))/256;
            ++count; break;
        }
    }
    if (count<12) return;
    dark=sum>count*(dark ? 112 : 148);
    if (!lastSample) theme.from=theme.to=dark ? 1.f : 0.f;
    for (int i=0;i<3;++i) {
        float offset=clamp((channels[i]-sum)*.18f/count,-17.f,12.f);
        if (!lastSample) tint[i].from=tint[i].to=offset;
        else if (std::abs(tint[i].to-offset)>2) tint[i].aim(hwnd,offset,now);
    }
    lastSample=now;
    theme.aim(hwnd,dark ? 1.f : 0.f,now);
}

void keepOnTop(const RECT& clock) {
    if (!IsWindowVisible(hwnd)) return;
    if (GetWindowLongPtrW(hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST) {
        // Transparent layered windows are skipped by WindowFromPoint.
        HWND above=hwnd;
        for (;;) {
            above=GetWindow(above,GW_HWNDPREV);
            if (!above) return;
            if (GetWindowThreadProcessId(above,nullptr)==GetCurrentThreadId()) continue;
            RECT r, overlap;
            if (!IsWindowVisible(above) || IsIconic(above) || GetWindow(above,GW_OWNER)==clockWindow ||
                !GetWindowRect(above,&r) || !IntersectRect(&overlap,&r,&clock)) continue;
            wchar_t name[40]{};
            GetClassNameW(above,name,_countof(name));
            if (!wcscmp(name,L"#32768") || !wcscmp(name,L"tooltips_class32")) continue;
            DWORD cloaked=0;
            DwmGetWindowAttribute(above,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
            if (!cloaked) break;
        }
    }
    SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,
        SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
}

void tick(bool force=false) {
    if (!placed) return;
    ULONGLONG now=GetTickCount64();
    RECT r; POINT p;
    GetWindowRect(hwnd,&r); GetCursorPos(&p);
    hovered=avoid && !moving && PtInRect(&r,p);
    if (now-lastFullscreen>=600 || force) {
        hidden=manualHide || shouldHide(hwnd);
        if (!hidden && !scaling) keepOnTop(r);
        lastFullscreen=now;
    }
    opacity.aim(hwnd,hidden ? 0.f : hovered ? std::min(levels[level],.18f) : levels[level],now);
    if (!moving && (!lastSample || now-lastSample>=900)) detectTheme(r,now);
    SYSTEMTIME t; GetLocalTime(&t);
    if (hourly && previousHour>=0 && t.wHour!=previousHour && !t.wMinute && t.wSecond<2 &&
        !hidden && !flash && !deadline && !moving) {
        chime=now;
        SetTimer(hwnd,animate,16,nullptr);
    }
    previousHour=t.wHour;
    int key=((t.wDay*24+t.wHour)*60+t.wMinute)*60+(seconds?t.wSecond:0);
    if (!force && !hidden && stamp>=0 && key/60!=stamp/60) {
        oldGlyph=glyph; oldHalo=halo;
        minuteFade=now;
        SetTimer(hwnd,animate,16,nullptr);
    }
    if ((force || key!=stamp) && rasterize(t)) { stamp=key; present(now); }
}

// The glow margin can extend past the screen. The visible move frame cannot.
LONG inset(float dip) { return LONG(std::lround(dip*scale*dpi/96)); }
void fitToScreen(RECT& r) {
    MONITORINFO info{sizeof(info)};
    HMONITOR screen=allDisplays && activeScreen ? activeScreen : MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST);
    if (!GetMonitorInfoW(screen,&info)) return;
    RECT limit=info.rcMonitor;
    InflateRect(&limit,inset(11),inset(10));
    LONG x=clamp(r.left,limit.left,std::max(limit.left,limit.right-(r.right-r.left)));
    LONG y=clamp(r.top,limit.top,std::max(limit.top,limit.bottom-(r.bottom-r.top)));
    OffsetRect(&r,x-r.left,y-r.top);
}

void place(POINT pos,bool keepCenter=false) {
    const POINT requested=pos;
    placed=false;
    minuteFade=0;
    UINT dpiAtLayout=dpi;
    int w=int(std::ceil(canvasWidth()*scale*dpi/96)), h=int(std::ceil(106*scale*dpi/96));
    if (!frame.resize(w,h) || !sample.resize(w,h)) return;
    if (!keepCenter) {
        RECT r{pos.x,pos.y,pos.x+w,pos.y+h};
        fitToScreen(r);
        pos={r.left,r.top};
    }
    size_t n=size_t(w)*h;
    float corner=11.f*scale*dpi/96.f;
    float padX=float(inset(11)), padY=float(inset(10));
    glyph.resize(n); halo.resize(n); panelFill.resize(n); panelEdge.resize(n);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        float dx=std::abs(x+.5f-w*.5f)-w*.5f+corner+padX;
        float dy=std::abs(y+.5f-h*.5f)-h*.5f+corner+padY;
        float distance=corner-std::hypot(std::max(dx,0.f),std::max(dy,0.f))-std::min(std::max(dx,dy),0.f);
        float fill=clamp(distance,0.f,1.f);
        panelFill[y*w+x]=BYTE(255*fill);
        panelEdge[y*w+x]=BYTE(255*(fill-clamp(distance-1,0.f,1.f)));
    }
    SetWindowPos(hwnd,nullptr,pos.x,pos.y,w,h,SWP_NOACTIVATE|SWP_NOZORDER);
    UINT actualDpi=GetDpiForWindow(hwnd);
    if (actualDpi && actualDpi!=dpiAtLayout) {
        dpi=actualDpi;
        place(requested,keepCenter);
        return;
    }
    placed=true;
    tick(true);
}
POINT position() { RECT r; GetWindowRect(hwnd,&r); return {r.left,r.top}; }
POINT home() {
    MONITORINFO mi{sizeof(mi)};
    if(!GetMonitorInfoW(activeScreen,&mi)) SystemParametersInfoW(SPI_GETWORKAREA,0,&mi.rcWork,0);
    RECT work=mi.rcWork;
    return {work.right-16-MulDiv(canvasWidth(),int(dpi*scale),96),work.top+MulDiv(48,dpi,96)};
}
struct ScreenPrefs { LONG x,y; int zoom,opacity; };
bool screenProfile(HMONITOR screen,POINT& pos,bool write) {
    MONITORINFOEXW info{};
    info.cbSize=sizeof(info);
    if (!GetMonitorInfoW(screen,&info)) return false;
    DISPLAY_DEVICEW device{};
    device.cb=sizeof(device);
    bool identified=EnumDisplayDevicesW(info.szDevice,0,&device,EDD_GET_DEVICE_INTERFACE_NAME) && device.DeviceID[0];
    const wchar_t* key=identified ? device.DeviceID : info.szDevice;
    RECT work=info.rcWork;
    ScreenPrefs profile{pos.x-work.left,pos.y-work.top,percent,level};
    DWORD bytes=sizeof(profile);
    if (write) return RegSetKeyValueW(HKEY_CURRENT_USER,prefs,key,REG_BINARY,&profile,bytes)==ERROR_SUCCESS;
    if (RegGetValueW(HKEY_CURRENT_USER,prefs,key,RRF_RT_REG_BINARY,nullptr,&profile,&bytes)!=ERROR_SUCCESS ||
        bytes!=sizeof(profile)) return false;
    percent=clamp(profile.zoom,65,165);
    level=clamp(profile.opacity,0,2);
    pos={work.left+profile.x,work.top+profile.y};
    return true;
}
void rememberPosition() {
    POINT p=position();
    layoutAnchor=p;
    activeScreen=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
    screenProfile(activeScreen,p,true);
    if(hwnd==clockWindow){save(L"X",p.x); save(L"Y",p.y);}
}
void switchScreen(HMONITOR screen,bool dropped=false) {
    MONITORINFO info{sizeof(info)};
    if (!GetMonitorInfoW(screen,&info)) return;
    activeScreen=screen;
    POINT pos=position(), saved{};
    bool known=screenProfile(screen,saved,false);
    scaling=0; scale=percent/100.f;
    lastSample=0;
    if (!dropped) {
        if (known) pos=saved;
        else {
            RECT work=info.rcWork;
            place({work.left,work.top});
            pos={work.right-frame.w-MulDiv(16,dpi,96),work.top+MulDiv(48,dpi,96)};
        }
    }
    pos.x=clamp(pos.x,info.rcMonitor.left-inset(11),info.rcMonitor.right-frame.w/2);
    pos.y=clamp(pos.y,info.rcMonitor.top-inset(10),info.rcMonitor.bottom-frame.h/2);
    place(pos);
    rememberPosition();
}
void setMoving(bool enable) {
    auto style=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
    SetWindowLongPtrW(hwnd,GWL_EXSTYLE,enable ? style&~WS_EX_TRANSPARENT : style|WS_EX_TRANSPARENT);
    tick(true);
}
void stepScale(ULONGLONG now) {
    float t=std::min(1.f,float(now-scaling)/160);
    scale=scaleFrom+(percent/100.f-scaleFrom)*t*t*(3-2*t);
    if (t==1) scaling=0;
    LONG w=LONG(std::ceil(canvasWidth()*scale*dpi/96)), h=LONG(std::ceil(106*scale*dpi/96));
    place({scaleCenter.x-w/2,scaleCenter.y-h/2});
    if (!scaling) rememberPosition();
}
void setScale(int next) {
    next=clamp(next,65,165);
    if (next==percent) return;
    RECT r; GetWindowRect(hwnd,&r);
    if (!scaling) scaleCenter={r.left+(r.right-r.left)/2,r.top+(r.bottom-r.top)/2};
    scaleFrom=scale; percent=next;
    scaling=GetTickCount64(); SetTimer(hwnd,animate,16,nullptr);
}
bool create(POINT pos) {
    DWORD style=WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE;
    hwnd=CreateWindowExW(style|(moving?0:WS_EX_TRANSPARENT),L"LightDeskClock.Local",L"DeskClock",
        WS_POPUP,pos.x,pos.y,inset(184),inset(106),nullptr,nullptr,GetModuleHandleW(nullptr),this);
    if(!hwnd) return false;
    dpi=GetDpiForWindow(hwnd);
    activeScreen=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
    return true;
}
LRESULT dispatch(HWND w,UINT msg,WPARAM wp,LPARAM lp);
};

std::list<Clock> clocks(1);
Clock& primary=clocks.front();
void tick(bool force=false) {
    ULONGLONG now=GetTickCount64();
    if (deadline) {
        int left=deadline>now ? int((deadline-now+999)/1000) : 0;
        force|=left!=remaining; remaining=left;
        if (!left) { deadline=0; flash=now; for(auto& c:clocks) SetTimer(c.hwnd,animate,16,nullptr); }
    }
    if (flash && now-flash>=2000) { flash=0; force=true; }
    for(auto& c:clocks) c.tick(force);
}
void moveMode(bool enable) {
    moving=enable;
    if(enable) manualHide=false;
    for(auto& c:clocks){
        if(enable) ShowWindow(c.hwnd,SW_SHOWNOACTIVATE);
        c.setMoving(enable);
    }
}
std::vector<HMONITOR> monitors() {
    std::vector<HMONITOR> screens;
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM data)->BOOL {
        reinterpret_cast<std::vector<HMONITOR>*>(data)->push_back(m);
        return TRUE;
    },reinterpret_cast<LPARAM>(&screens));
    return screens;
}
void nextMonitor() {
    auto screens=monitors();
    auto it=std::find(screens.begin(),screens.end(),primary.activeScreen);
    if(allDisplays || screens.size()<2 || it==screens.end()) return;
    if(++it==screens.end()) it=screens.begin();
    primary.rememberPosition();
    primary.switchScreen(*it);
}
void removeExtraClocks() {
    while(clocks.size()>1){
        DestroyWindow(clocks.back().hwnd);
        clocks.pop_back();
    }
}
void syncDisplays() {
    auto screens=monitors();
    if(screens.empty()) return;
    removeExtraClocks();
    primary.switchScreen(MonitorFromWindow(clockWindow,MONITOR_DEFAULTTONEAREST));
    if(!allDisplays) return;
    for(auto screen:screens){
        MONITORINFO info{sizeof(info)};
        if(screen==primary.activeScreen || !GetMonitorInfoW(screen,&info)) continue;
        Clock& c=clocks.emplace_back();
        if(!c.create({info.rcWork.left,info.rcWork.top})){clocks.pop_back();continue;}
        c.percent=primary.percent; c.level=primary.level;
        c.switchScreen(screen);
        if(!manualHide) ShowWindow(c.hwnd,SW_SHOWNOACTIVATE);
    }
}
bool finished(HANDLE& job) {
    if(!job || WaitForSingleObject(job,0)!=WAIT_OBJECT_0) return false;
    CloseHandle(job);job=nullptr;return true;
}
void finishJobs(){
    if(quitting){
        finished(weatherThread);finished(searchThread);finished(updateThread);
        if(!weatherThread && !searchThread && !updateThread) DestroyWindow(clockWindow);
        return;
    }
    if(finished(weatherThread)){
        weatherCode=-1;
        if(pending){pending=false;requestWeather();}
        else if(weatherOn){
            if(weather.fixed){storePlace(weather.place);nextFix=GetTickCount64()+21600000;}
            if(condition(weather.code)){weatherCode=weather.code;temperature=weather.temp;}
        }
        tick(true);
    }
    if(finished(searchThread)) showResults(searchOK);
    if(!finished(updateThread)) return;
    if(installing){
        if(swapping && updateOK){DestroyWindow(clockWindow);return;}
        if(!swapping && updateOK && !deadline && !searchDialog){
            swapping=true;
            updateThread=CreateThread(nullptr,0,swapWorker,nullptr,0,nullptr);
            if(updateThread) return;
        }
        swapping=installing=false;
        if(!staged.empty()) {DeleteFileW(staged.c_str());staged.clear();}
        if(recoveryFailed){notice((tr(L"自动恢复失败，请检查备份：",L"Restore failed. Check the backup at ")+backupPath).c_str());return;}
        notice(tr(L"更新未完成，仍在运行原版。请检查网络、目录写入权限或手动下载。",
            L"Update failed. The original is still running. Check connectivity and folder permissions or download manually."));
    }else if(!updateOK){
        if(notifyUser) notice(tr(L"无法获取版本信息，请稍后重试。",L"Update check failed. Try again later."));
    }else{
        available=offer;
        if(notifyUser){
            if(!available.tag.empty()) offerUpdate();
            else notice(tr(L"当前已是最新版本。",L"DeskClock is up to date."));
        }
    }
}

void updateTip() {
    wcscpy_s(tray.szTip,tr(L"DeskClock · 单击隐藏/显示 · 双击移动",
        L"DeskClock · Click to hide/show · Double-click to move"));
}
HMENU submenu(HMENU parent,const wchar_t* label) {
    HMENU sub=CreatePopupMenu();
    AppendMenuW(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),label);
    return sub;
}
void menu() {
    HMENU root=CreatePopupMenu();
    AppendMenuW(root,0,1,moving ? tr(L"锁定位置",L"Lock position") : tr(L"移动时钟",L"Move clock"));
    if (!allDisplays && GetSystemMetrics(SM_CMONITORS)>1) AppendMenuW(root,0,9,tr(L"移到下一块显示器",L"Move to next display"));
    HMENU timer=submenu(root,tr(L"倒计时",L"Countdown"));
    HMENU look=submenu(root,tr(L"外观",L"Appearance"));
    HMENU city=submenu(root,tr(L"天气",L"Weather"));
    HMENU settings=submenu(root,tr(L"设置",L"Settings"));
    HMENU size=submenu(look,tr(L"尺寸",L"Size"));
    HMENU alpha=submenu(look,tr(L"透明度",L"Opacity"));
    const wchar_t* labels[]={tr(L"小 80%",L"Small 80%"),tr(L"中 100%",L"Medium 100%"),tr(L"大 125%",L"Large 125%")};
    const wchar_t* names[]={tr(L"标准 100%",L"Standard 100%"),tr(L"柔和 80%",L"Soft 80%"),tr(L"隐约 55%",L"Subtle 55%")};
    for (int i=0;i<3;++i) {
        AppendMenuW(size,0,10+i,labels[i]);
        AppendMenuW(alpha,0,20+i,names[i]);
        wchar_t label[32];
        swprintf_s(label,tr(L"%s %d 分钟",L"%s %d min"),timerName(i),minutes[i]);
        AppendMenuW(timer,0,30+i,label);
    }
    for (int i=0;i<3;++i) if (primary.percent==sizes[i]) CheckMenuRadioItem(size,10,12,10+i,MF_BYCOMMAND);
    CheckMenuRadioItem(alpha,20,22,20+primary.level,MF_BYCOMMAND);
    AppendMenuW(timer,deadline || flash ? MF_STRING : MF_GRAYED,33,tr(L"停止倒计时",L"Stop countdown"));
    auto option=[](HMENU group,UINT id,const wchar_t* label,bool checked) {
        AppendMenuW(group,checked ? MF_CHECKED : MF_STRING,id,label);
    };
    AppendMenuW(look,MF_SEPARATOR,0,nullptr);
    option(look,2,tr(L"显示秒数",L"Show seconds"),seconds);
    option(city,7,tr(L"显示天气",L"Show weather"),weatherOn);
    AppendMenuW(city,MF_SEPARATOR,0,nullptr);
    option(settings,55,tr(L"在所有显示器上显示",L"Show on all displays"),allDisplays);
    option(settings,3,tr(L"悬停避让",L"Fade on hover"),avoid);
    HMENU hide=submenu(settings,tr(L"自动隐藏",L"Auto-hide"));
    AppendMenuW(hide,0,60,tr(L"关闭",L"Off"));
    AppendMenuW(hide,0,61,tr(L"仅全屏",L"Full screen only"));
    AppendMenuW(hide,0,62,tr(L"最大化或全屏",L"Maximized or full screen"));
    CheckMenuRadioItem(hide,60,62,60+hideMode,MF_BYCOMMAND);
    option(settings,35,tr(L"整点提醒（静音）",L"Hourly reminder (silent)"),hourly);
    wstring label=location.name.empty() ? (valid(location.lat/10000.,location.lon/10000.) ? coords(location) :
        tr(L"尚未定位",L"Unknown location")) : location.name;
    AppendMenuW(city,MF_GRAYED,0,label.c_str());
    AppendMenuW(city,0,50,tr(L"自动定位（IP）",L"Automatic (IP)"));
    AppendMenuW(city,searchThread?MF_GRAYED:0,51,tr(L"手动搜索…",L"Search manually…"));
    CheckMenuRadioItem(city,50,51,manual?51:50,MF_BYCOMMAND);
    AppendMenuW(city,weatherOn && !weatherThread?0:MF_GRAYED,52,weatherThread ?
        tr(L"正在刷新…",L"Refreshing…") : tr(L"立即刷新",L"Refresh now"));
    option(settings,4,tr(L"开机自启",L"Start with Windows"),autostart());
    AppendMenuW(settings,MF_SEPARATOR,0,nullptr);
    HMENU languages=submenu(settings,tr(L"语言",L"Language"));
    AppendMenuW(languages,0,40,tr(L"跟随系统",L"System default"));
    AppendMenuW(languages,0,41,L"简体中文");
    AppendMenuW(languages,0,42,L"English");
    CheckMenuRadioItem(languages,40,42,40+lang,MF_BYCOMMAND);
    option(settings,53,tr(L"每天检查更新",L"Check daily for updates"),autoUpdate);
    AppendMenuW(settings,0,5,tr(L"重置位置",L"Reset position"));
    wstring updateLabel=tr(L"检查更新…",L"Check for updates…");
    if(updateThread) updateLabel=installing ? tr(L"正在更新…",L"Updating…") : tr(L"正在检查…",L"Checking…");
    else if(!available.tag.empty()) updateLabel=tr(L"发现新版本",L"Update available");
    updateLabel+=L"\t";
    updateLabel+=version;
    if(!available.tag.empty()) updateLabel+=L" → "+available.tag;
    AppendMenuW(root,updateThread?MF_GRAYED:0,54,updateLabel.c_str());
    AppendMenuW(root,0,34,tr(L"使用说明",L"How to use"));
    AppendMenuW(root,MF_SEPARATOR,0,nullptr);
    AppendMenuW(root,installing?MF_GRAYED:0,6,tr(L"退出",L"Exit"));
    POINT p; GetCursorPos(&p); SetForegroundWindow(clockWindow);
    UINT id=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,clockWindow,nullptr);
    DestroyMenu(root); PostMessageW(clockWindow,WM_NULL,0,0);
    if (id) SendMessageW(clockWindow,WM_COMMAND,id,0);
}

void command(UINT id) {
    switch (id) {
    case 1: moveMode(!moving); break;
    case 9: nextMonitor(); break;
    case 55:
        allDisplays=!allDisplays; save(L"AllDisplays",allDisplays);
        syncDisplays(); break;
    case 2:
        seconds=!seconds;
        save(L"Seconds",seconds);
        for(auto& c:clocks) c.place(c.position());
        break;
    case 3:
        avoid=!avoid;
        save(L"Avoid",avoid);
        tick();
        break;
    case 4:
        autostart(true);
        break;
    case 5:
        for(auto& c:clocks){c.place(c.home());c.rememberPosition();}
        break;
    case 6:
        SendMessageW(clockWindow,WM_CLOSE,0,0);
        break;
    case 10: case 11: case 12:
        for(auto& c:clocks) c.setScale(sizes[id-10]);
        break;
    case 7:
        weatherOn=!weatherOn; save(L"Weather",weatherOn); weatherCode=-1;
        if (weatherOn) requestWeather();
        tick(true); break;
    case 60: case 61: case 62:
        hideMode=HideMode(id-60); save(L"Fullscreen",hideMode); tick(true); break;
    case 20: case 21: case 22: for(auto& c:clocks){c.level=id-20;c.rememberPosition();} tick(); break;
    case 30: case 31: case 32:
        mode=id-30; deadline=GetTickCount64()+minutes[mode]*60000ULL; flash=0; tick(true); break;
    case 33: deadline=flash=0; tick(true); break;
    case 35: hourly=!hourly; save(L"Hourly",hourly); if (!hourly) for(auto& c:clocks) c.chime=0; break;
    case 40: case 41: case 42:
        lang=int(id)-40; save(L"Lang",lang);
        updateTip(); Shell_NotifyIconW(NIM_MODIFY,&tray);
        tick(true); break;
    case 50:
        if(manual) storePlace({});
        manual=false;save(L"ManualLocation",0);
        weatherCode=-1;requestWeather(true);tick(true);break;
    case 51:
        if(!searchThread && !searchDialog && DialogBoxW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(110),clockWindow,locationProc)==1){
            weatherCode=-1;requestWeather(true);tick(true);
        }
        break;
    case 52:requestWeather(true);break;
    case 53:autoUpdate=!autoUpdate;save(L"AutoUpdate",autoUpdate);if(autoUpdate) startUpdate(false);break;
    case 54:if(!available.tag.empty()) offerUpdate();else startUpdate(true);break;
    case 34:
        MessageBoxW(clockWindow,tr(
            L"单击托盘图标隐藏或显示时钟。右键打开菜单，在「外观」调整尺寸、透明度、秒数和天气。\n\n"
            L"双击托盘图标解锁或锁定。解锁后滚轮缩放（65%–165%），拖动松手即锁定。\n\n"
            L"「设置 → 在所有显示器上显示」可同时显示时钟。解锁后可分别拖动和滚轮缩放，托盘尺寸和透明度作用于所有时钟。\n\n"
            L"「设置 → 自动隐藏」仅作用于同屏前台窗口，可选仅全屏、最大化或全屏，或关闭。\n\n"
            L"整点提醒静音轻闪两次。倒计时结束时轻闪三次。\n\n"
            L"「天气」可按 IP 自动定位或手动搜索。小雨、中雨、大雨分别显示一、二、三道雨线。\n\n"
            L"设置中可关闭每天检查更新。只有确认后才会下载并重启。",
            L"Click the tray icon to hide or show the clock. Right-click for settings and appearance.\n\n"
            L"Double-click to unlock or lock. Scroll to resize (65%–165%). Drag and release to lock.\n\n"
            L"Settings → Show on all displays adds a clock to each screen. Unlock to drag or scroll each one separately. Tray size and opacity apply to all clocks.\n\n"
            L"Settings → Auto-hide applies to the foreground window on the same display. Choose full screen only, maximized or full screen, or off.\n\n"
            L"The clock pulses twice on the hour and three times when a countdown ends. Both are silent.\n\n"
            L"Choose IP lookup or manual search in Weather. One, two or three strokes show light, moderate or heavy rain.\n\n"
            L"Disable daily update checks in Settings. Downloads and restarts require confirmation."),
            tr(L"DeskClock · 使用说明",L"DeskClock · How to use"),MB_OK|MB_ICONINFORMATION|MB_TOPMOST);
        break;
    }
}

void addTrayIcon() {
    if (!Shell_NotifyIconW(NIM_ADD,&tray) || setting(L"SeenGuide",0)) return;
    auto notice=tray;
    notice.uFlags=NIF_INFO;
    notice.dwInfoFlags=NIIF_INFO|NIIF_NOSOUND;
    wcscpy_s(notice.szInfoTitle,tr(L"DeskClock 已就绪",L"DeskClock is ready"));
    wcscpy_s(notice.szInfo,tr(L"单击托盘图标隐藏或显示，右键打开设置。双击解锁后，拖动移动，滚轮缩放。",
        L"Click the tray icon to hide or show. Right-click for settings. Double-click to unlock, then drag or scroll to resize."));
    if (Shell_NotifyIconW(NIM_MODIFY,&notice)) save(L"SeenGuide",1);
}

LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCREATE){
        auto cs=reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto c=reinterpret_cast<Clock*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    return c ? c->dispatch(w,msg,wp,lp) : DefWindowProcW(w,msg,wp,lp);
}
LRESULT Clock::dispatch(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(quitting || swapping){
        if(msg==WM_TIMER && wp==poll) finishJobs();
        if(msg==WM_TIMER || msg==WM_CLOSE || msg==trayMsg || msg==WM_COMMAND) return 0;
    }
    if (w==clockWindow && !quitting && trayRestart && msg==trayRestart) { addTrayIcon(); return 0; }
    switch (msg) {
    case WM_COMMAND: command(LOWORD(wp)); return 0;
    case trayMsg:
        if (lp==WM_RBUTTONUP) { KillTimer(w,clickTimer); menu(); }
        if (lp==WM_LBUTTONDOWN) skipRelease=false;
        if (lp==WM_LBUTTONUP && !skipRelease) SetTimer(w,clickTimer,GetDoubleClickTime(),nullptr);
        if (lp==WM_LBUTTONDBLCLK) {
            KillTimer(w,clickTimer);
            skipRelease=true; // Windows sends one more button-up after a double-click.
            moveMode(!moving);
        }
        return 0;
    case resizeMsg:
        // A weather update can arrive while the clock is unlocked.
        place(moving ? position() : layoutAnchor);
        return 0;
    case WM_MOUSEWHEEL:
        if (moving) {
            wheelDelta+=5*GET_WHEEL_DELTA_WPARAM(wp);
            int steps=wheelDelta/WHEEL_DELTA;
            wheelDelta%=WHEEL_DELTA;
            if (steps) setScale(percent+steps);
        }
        return 0;
    case WM_TIMER:
        if (wp==clickTimer) {
            KillTimer(w,clickTimer);
            manualHide=!manualHide;
            if (moving) moveMode(false);
            for(auto& c:clocks) ShowWindow(c.hwnd,manualHide ? SW_HIDE : SW_SHOWNOACTIVATE);
            ::tick(true);
            return 0;
        }
        if (wp==weatherTimer) { requestWeather(); return 0; }
        if (wp==updateTimer) { SetTimer(w,updateTimer,3600000,nullptr); startUpdate(false); return 0; }
        if (wp==poll) {::tick();finishJobs();}
        else if(wp==displayTimer && !GetCapture()){KillTimer(w,displayTimer);syncDisplays();}
        else if (wp==animate && placed) {
            if (scaling) stepScale(GetTickCount64()); else present(GetTickCount64());
        }
        return 0;
    case WM_TIMECHANGE: tick(true); return 0;
    case WM_DPICHANGED: {
        dpi=HIWORD(wp);
        RECT* r=reinterpret_cast<RECT*>(lp);
        if (placed) place({r->left,r->top},moving);
        return 0;
    }
    case WM_DISPLAYCHANGE:
        if (w==clockWindow) SetTimer(w,displayTimer,250,nullptr);
        return 0;
    case WM_NCHITTEST: return moving ? HTCAPTION : HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ENTERSIZEMOVE: if (scaling) stepScale(scaling+160); return 0;
    case WM_MOVING:
        fitToScreen(*reinterpret_cast<RECT*>(lp));
        return TRUE;
    case WM_EXITSIZEMOVE: {
        layoutAnchor=position();
        moveMode(false);
        HMONITOR screen=MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST);
        if (screen!=activeScreen) switchScreen(screen,true);
        else rememberPosition();
        return 0;
    }
    case WM_CLOSE:
        if(installing || confirming || searchDialog) return 0;
        quitting=true;
        Shell_NotifyIconW(NIM_DELETE,&tray);
        for(auto& c:clocks) ShowWindow(c.hwnd,SW_HIDE);
        finishJobs();return 0;
    case WM_DESTROY:
        if(w!=clockWindow) return 0;
        removeExtraClocks();
        if(!quitting) Shell_NotifyIconW(NIM_DELETE,&tray);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    guard=CreateMutexW(nullptr,FALSE,mutexName);
    if (!guard || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    // Keep WinRT and its cached JSON factory alive between short-lived workers.
    Apartment runtime(winrt::apartment_type::single_threaded);
    lang=int(setting(L"Lang",0));
    if (lang<0 || lang>2) lang=0;
    if (!initType()) return 1;
    manual=setting(L"ManualLocation",0)!=0;
    location.lat=int(setting(L"Lat",INT_MAX));location.lon=int(setting(L"Lon",INT_MAX));
    wchar_t city[128]{};DWORD bytes=sizeof(city);
    if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"City",RRF_RT_REG_SZ,nullptr,city,&bytes)==ERROR_SUCCESS) location.name=city;
    autoUpdate=setting(L"AutoUpdate",1)!=0;
    allDisplays=setting(L"AllDisplays",0)!=0;
    primary.percent=int(clamp(setting(L"Scale",sizes[std::min(2UL,setting(L"Size",1))]),65UL,165UL)); primary.scale=primary.percent/100.f;
    primary.level=int(std::min(2UL,setting(L"Opacity",0)));
    hourly=setting(L"Hourly",1)!=0;
    weatherOn=setting(L"Weather",1)!=0;
    DWORD hide=setting(L"Fullscreen",FullscreenOnly);
    if (hide<=MaximizedOrFullscreen) hideMode=HideMode(hide);
    seconds=setting(L"Seconds",0)!=0; avoid=setting(L"Avoid",1)!=0;
    WNDCLASSW wc{};
    wc.lpfnWndProc=proc; wc.hInstance=instance; wc.lpszClassName=L"LightDeskClock.Local";
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1)); wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    primary.dpi=GetDpiForSystem();
    POINT pos=primary.home(); pos.x=LONG(setting(L"X",pos.x)); pos.y=LONG(setting(L"Y",pos.y));
    if(!primary.create(pos)) return 1;
    clockWindow=primary.hwnd;
    primary.screenProfile(primary.activeScreen,pos,false);
    primary.scale=primary.percent/100.f;
    primary.place(pos);
    if (!primary.placed || primary.stamp<0) return 1;
    primary.rememberPosition();
    if(allDisplays) syncDisplays();
    tray.hWnd=clockWindow; tray.uID=1; tray.uCallbackMessage=trayMsg;
    tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
    tray.hIcon=(HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
    updateTip();
    trayRestart=RegisterWindowMessageW(L"TaskbarCreated"); addTrayIcon();
    ShowWindow(clockWindow,SW_SHOWNOACTIVATE); SetTimer(clockWindow,poll,150,nullptr);
    requestWeather(); SetTimer(clockWindow,weatherTimer,30*60*1000,nullptr);
    SetTimer(clockWindow,updateTimer,15000,nullptr);
    if(!wcsncmp(args,L"--updated ",10)){
        HANDLE ready=reinterpret_cast<HANDLE>(_wcstoui64(args+10,nullptr,10));
        DWORD flags=0;
        if(GetHandleInformation(ready,&flags) && (flags&HANDLE_FLAG_INHERIT)){SetEvent(ready);CloseHandle(ready);}
    }
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if(guard) CloseHandle(guard);
    return 0;
}
