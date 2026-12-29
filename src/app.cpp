#define NOMINMAX
// Windows release: never load a local decoder pack, even after an upgrade.
constexpr bool WindowsOnly = true;
#include <atomic>
#include <map>
#include <functional>
#include <memory>
#include <windows.h>
#include <compressapi.h>
#include <windowsx.h>
#include <wincodec.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <mfplay.h>
#include <mfmediaengine.h>
#include <mfapi.h>
#include <mferror.h>
#include <shlobj.h>
#include <bcrypt.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cmath>
using namespace std;
using S=wstring;
HWND hw,view;
HICON icon,captionIcon;
HFONT normal,large,glyph;

int width=900,height=570,vol=70,drag,score,miss,steps;
bool muted,paused,done,ended,ready,repeat,watch,optimize,quality,loaded,blank,maximized;
double lengthSec,pos,previous,seekPos;
ULONGLONG start,quiet,grace,last,seekAt;
S errorTitle,errorHint;
S path,token,action,settings,title,folder;
vector<S> lines,files,drop;
bool jp,full,bar=true,stats,mirror,privacy,resume,prefer,syncMP4,gpu,wheel,internal,manual,automatic,menuActive,windowOK;
int eco,lastEco,cap,rot,delayMs,idx,anchorX,anchorY,scaleWidth,scaleHeight;
double rate=1,zoom=1,px=.5,py=.5,loopA=-1,loopB=-1,fps=30;
HWND note,subtitle,meter;
HFONT subFont;HBRUSH shade;
RECT previousWnd;
S baseDir,ext,selected,external,bindID;
ULONGLONG hudUntil=0;
wstring Lbl(const wchar_t* ja,const wchar_t* en){return jp?ja:en;}
struct Cue{int a,b;S text;};
vector<Cue> cues;
void Layout();void Redraw();void Interval();void Switch(S);void Paint(HWND);void Activate(S);
S Clock(double t);
void AdjustVideo(RECT& r){if(!full&&cap>0){int w=min((int)r.right,cap),h=min((int)r.bottom,cap);r.left=(r.right-w)/2;r.top=(r.bottom-h)/2;r.right=r.left+w;r.bottom=r.top+h;}}
MFVideoNormalizedRect Crop(){float a=.5f/zoom;px=clamp(px,double(a),1.-a);py=clamp(py,double(a),1.-a);return {(float)px-a,(float)py-a,(float)px+a,(float)py+a};}
UINT generation;

struct Notify:IMFMediaEngineNotify{
 UINT gen=++generation;LONG refs=1;
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,void** pp)override{if(riid==__uuidof(IMFMediaEngineNotify)||riid==IID_IUnknown){*pp=this;AddRef();return S_OK;}*pp=nullptr;return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs);}
 ULONG STDMETHODCALLTYPE Release()override{auto r=InterlockedDecrement(&refs);if(!r)delete this;return r;}
 HRESULT STDMETHODCALLTYPE EventNotify(DWORD event,DWORD_PTR p,DWORD q)override{if(event==MF_MEDIA_ENGINE_EVENT_ERROR)PostMessage(hw,WM_APP+1,gen,0);
 else if(event==MF_MEDIA_ENGINE_EVENT_ENDED)PostMessage(hw,WM_APP+21,gen,0);
 return S_OK;}
};
#include "frames.inc"
struct Modern{
 IMFMediaEngineEx* me=nullptr;
 decltype(&MFShutdown) stopMF=nullptr;
 bool startedMF=false;
 void Clear(){
  frames.reset();
  if(me){me->Shutdown();me->Release();me=nullptr;}
  if(startedMF){stopMF();startedMF=false;}
 }
 HRESULT Open(){
  HRESULT hr=TryOpen();
  if(FAILED(hr))Clear();
  return hr;
 }
 HRESULT TryOpen(){
 // Throttle repeated failures for unchanged local files only. Never persist paths.
 struct Rejected {S file;WIN32_FILE_ATTRIBUTE_DATA info;ULONGLONG until;};
 static Rejected recent[8]{};
 static unsigned slot=0;
 WIN32_FILE_ATTRIBUTE_DATA info{};
 bool local=ext==L".mp4"&&!mirror&&skipDirect!=path&&!PathIsUNCW(path.c_str());
 bool known=local&&GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info);
 if(known)for(auto& r:recent)if(r.file==path){
  if(GetTickCount64()<r.until&&info.nFileSizeHigh==r.info.nFileSizeHigh&&info.nFileSizeLow==r.info.nFileSizeLow&&
     !CompareFileTime(&info.ftLastWriteTime,&r.info.ftLastWriteTime)&&!CompareFileTime(&info.ftCreationTime,&r.info.ftCreationTime))
   return MF_E_UNSUPPORTED_BYTESTREAM_TYPE;
  r.file.clear();
 }
 static auto lib=LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!lib)return E_FAIL;
 auto startMF=(decltype(&MFStartup))GetProcAddress(lib,"MFStartup");
 auto attrsMF=(decltype(&MFCreateAttributes))GetProcAddress(lib,"MFCreateAttributes");
 stopMF=(decltype(&MFShutdown))GetProcAddress(lib,"MFShutdown");
 if(!startMF||!attrsMF||!stopMF||FAILED(startMF(MF_VERSION,MFSTARTUP_FULL)))return E_FAIL;
 startedMF=true;
 IMFMediaEngineClassFactory* factory=nullptr;IMFAttributes* attrs=nullptr;
 HRESULT hr=CoCreateInstance(CLSID_MFMediaEngineClassFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
 if(FAILED(hr))return hr;
 hr=attrsMF(&attrs,3);if(FAILED(hr)){factory->Release();return hr;}
 auto notify=new Notify();attrs->SetUnknown(MF_MEDIA_ENGINE_CALLBACK,notify);notify->Release();
 if(local){auto trial=make_unique<DirectFrames>();if(trial->Open(lib,attrsMF))frames=std::move(trial);
  // Avoid starting a second resolver for an unrecognized byte stream.
  else if(trial->sourceStatus==MF_E_UNSUPPORTED_BYTESTREAM_TYPE){
   if(known)recent[slot++%8]={path,info,GetTickCount64()+30000};
   attrs->Release();factory->Release();return trial->sourceStatus;
  }
 }
 if(!frames)attrs->SetUINT64(MF_MEDIA_ENGINE_PLAYBACK_HWND,(UINT64)view);
 IMFMediaEngine* base=nullptr;hr=factory->CreateInstance(frames?MF_MEDIA_ENGINE_AUDIOONLY:0,attrs,&base);attrs->Release();factory->Release();
 if(FAILED(hr))return hr;hr=base->QueryInterface(IID_PPV_ARGS(&me));base->Release();if(FAILED(hr))return hr;
 BSTR url=SysAllocString(path.c_str());if(!url)return E_OUTOFMEMORY;hr=me->SetSource(url);SysFreeString(url);return hr;
 }
 void SetVolume(float v){me->SetVolume(v);}
 HRESULT Play(){return me->Play();}
 void Pause(){me->Pause();}
 HRESULT GetPosition(REFGUID,PROPVARIANT* v){v->hVal.QuadPart=(LONGLONG)(me->GetCurrentTime()*1e7);return S_OK;}
 HRESULT SetPosition(REFGUID,PROPVARIANT* v){return me->SetCurrentTime(v->hVal.QuadPart/1e7);}
 void UpdateVideo(){if(frames){if(!frames->Draw())PostMessage(hw,WM_APP+1,generation,0);return;}RECT r;GetClientRect(view,&r);MFARGB black={0,0,0,255};AdjustVideo(r);auto crop=Crop();me->UpdateVideoStream(zoom==1?nullptr:&crop,&r,&black);}
 HRESULT GetNativeVideoSize(SIZE* a,SIZE*){UpdateVideo();return me->GetNativeVideoSize((DWORD*)&a->cx,(DWORD*)&a->cy);}
 HRESULT GetDuration(REFGUID,PROPVARIANT* v){auto t=me->GetDuration();if(!isfinite(t))return E_FAIL;v->hVal.QuadPart=(LONGLONG)(t*1e7);return S_OK;}
 HRESULT GetState(MFP_MEDIAPLAYER_STATE* state){*state=!me->GetReadyState()?MFP_MEDIAPLAYER_STATE_EMPTY:me->IsEnded()?MFP_MEDIAPLAYER_STATE_STOPPED:MFP_MEDIAPLAYER_STATE_PLAYING;return S_OK;}
 void Shutdown(){KillTimer(hw,9);Clear();}
} modern,*player;

int Read(S key,int def){
 for(auto& s:lines)if(s.find(key+L"=")==0)return _wtoi(s.c_str()+key.size()+1);
 return def;
}
void Put(S key,int v){
 for(auto& s:lines)if(s.find(key+L"=")==0){s=key+L"="+to_wstring(v);return;}
 lines.push_back(key+L"="+to_wstring(v));
}
bool InitPrefs(){
 wchar_t dir[MAX_PATH];
 if(FAILED(SHGetFolderPath(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,dir)))return false;
 folder=S(dir)+L"\\Neo Axis Systems\\NASVIdeo";
 settings=folder+L"\\player.ini";
 FILE* f=_wfopen(settings.c_str(),L"rt, ccs=UTF-8");
 if(f){
 wchar_t buf[4096];while(fgetws(buf,4096,f)){buf[wcscspn(buf,L"\r\n")]=0;if(*buf)lines.emplace_back(buf);if(lines.size()>1000){fclose(f);return false;}}fclose(f);
 }else if(GetFileAttributes(settings.c_str())!=INVALID_FILE_ATTRIBUTES)return false;
 eco=Read(L"eco",0);if(eco!=1&&eco!=15&&eco!=10&&eco!=5)eco=0;
 lastEco=Read(L"lastEco",1);if(lastEco!=15&&lastEco!=10&&lastEco!=5)lastEco=1;
 stats=Read(L"stats",0);gpu=Read(L"gpu",0);syncMP4=Read(L"smoothMp4",0);prefer=Read(L"codec",0);wheel=Read(L"wheel",0);cap=Read(L"cap",0);if(cap!=320&&cap!=480&&cap!=640)cap=0;
 rate=clamp(Read(L"speed",100),50,200)*.01;privacy=Read(L"privacy",0);resume=Read(L"resume",1);
 width=max(790,min(GetSystemMetrics(0),Read(L"width",900)));height=max(340,min(GetSystemMetrics(1)-48,Read(L"height",570)));
 vol=clamp(Read(L"volume",70),0,100);muted=Read(L"mute",0);repeat=Read(L"repeat",0);
 watch=Read(L"watch",1);optimize=Read(L"optimize",1);quality=Read(L"quality",1);
 return true;
}
bool Prepare(S file){
 token.clear();
 wchar_t name[32768];auto cnt=GetFullPathName(file.c_str(),32768,name,nullptr);if(!cnt||cnt>=32768)return false;
 path=name;title=path.substr(path.find_last_of(L"\\/")+1);
 ext=PathFindExtensionW(path.c_str());CharLowerBuffW(ext.data(),ext.size());
 WIN32_FILE_ATTRIBUTE_DATA fi;if(!GetFileAttributesEx(name,GetFileExInfoStandard,&fi))return false;
 if(!privacy){
 S upper=path;LCMapStringEx(LOCALE_NAME_INVARIANT,LCMAP_UPPERCASE,path.c_str(),path.size(),upper.data(),upper.size(),nullptr,nullptr,0);
 auto ts=fi.ftLastWriteTime;
 S raw=upper+L"\n"+to_wstring(((ULONGLONG)fi.nFileSizeHigh<<32)+fi.nFileSizeLow)+L"\n"+to_wstring(((ULONGLONG)ts.dwHighDateTime<<32)+ts.dwLowDateTime+504911232000000000ULL);
 string utf(raw.size()*4,0);int bytes=WideCharToMultiByte(CP_UTF8,0,raw.data(),raw.size(),utf.data(),utf.size(),nullptr,nullptr);
 BCRYPT_ALG_HANDLE a;BYTE hash[32];
 if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,0))return false;
 auto err=BCryptHash(a,nullptr,0,(BYTE*)utf.data(),bytes,hash,32);BCryptCloseAlgorithmProvider(a,0);if(err)return false;
 for(auto b:hash){wchar_t t[3];swprintf(t,3,L"%02X",b);token+=t;}token+=L":";

 }
 return true;
}
void Save(){
 if(!windowOK)return;
 Put(L"stats",stats);if(!WindowsOnly){Put(L"eco",eco);Put(L"lastEco",lastEco);Put(L"gpu",gpu);Put(L"codec",prefer);Put(L"smoothMp4",syncMP4);}Put(L"speed",lround(rate*100));Put(L"cap",cap);Put(L"wheel",wheel);
 Put(L"watch",watch);if(!WindowsOnly)Put(L"optimize",optimize);Put(L"quality",quality);Put(L"privacy",privacy);Put(L"resume",resume);
 Put(L"volume",vol);Put(L"mute",muted);Put(L"repeat",repeat);
 if(!full&&!IsZoomed(hw)&&!IsIconic(hw)){Put(L"width",width);Put(L"height",height);}
 if(ready&&resume&&!privacy&&token.size()){
 lines.erase(remove_if(lines.begin(),lines.end(),[](const S&s){return s.find(L"position="+token)==0;}),lines.end());
 if(!ended&&pos>=.5&&pos<lengthSec-.35)lines.insert(lines.begin(),L"position="+token+to_wstring((long long)(pos*1000)));
 int count=0;lines.erase(remove_if(lines.begin(),lines.end(),[&](const S&s){return s.find(L"position=")==0&&++count>100;}),lines.end());
 }
 SHCreateDirectoryEx(nullptr,folder.c_str(),nullptr);
 S tmp=settings+L"."+to_wstring(GetCurrentProcessId())+L".tmp";FILE* f=_wfopen(tmp.c_str(),L"wt, ccs=UTF-8");if(!f)return;
 for(auto&s:lines)fwprintf(f,L"%ls\n",s.c_str());
 bool good=!ferror(f);if(!fclose(f)&&good)MoveFileEx(tmp.c_str(),settings.c_str(),MOVEFILE_REPLACE_EXISTING);
}


#include <mfreadwrite.h>
struct Preview{
 IMFSourceReader* rd=nullptr;bool started=false;
 decltype(&MFShutdown) shut=nullptr;unsigned w=0,h=0;int stride=0;bool visible=false;
 vector<BYTE> rgb;
 void Free(){if(rd)rd->Release();rd=nullptr;if(started)shut();started=false;KillTimer(hw,7);}
 void Clear(){Free();visible=false;vector<BYTE>().swap(rgb);}
 bool Init(){
 static auto mf=LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 static auto rw=LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!mf||!rw)return false;
 auto create=(decltype(&MFCreateSourceReaderFromURL))GetProcAddress(rw,"MFCreateSourceReaderFromURL");
 auto start=(decltype(&MFStartup))GetProcAddress(mf,"MFStartup");
 auto attrs=(decltype(&MFCreateAttributes))GetProcAddress(mf,"MFCreateAttributes");
 auto type=(decltype(&MFCreateMediaType))GetProcAddress(mf,"MFCreateMediaType");
 shut=(decltype(&MFShutdown))GetProcAddress(mf,"MFShutdown");
 if(!create||!start||!attrs||!type||!shut||FAILED(start(MF_VERSION,0)))return false;started=true;
 IMFAttributes* a=nullptr;if(FAILED(attrs(&a,1)))return false;
 a->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,TRUE);
 HRESULT hr=create(path.c_str(),a,&rd);a->Release();if(FAILED(hr))return false;
 const DWORD stream=MF_SOURCE_READER_FIRST_VIDEO_STREAM;
 rd->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE);rd->SetStreamSelection(stream,TRUE);
 IMFMediaType* mt=nullptr;if(FAILED(type(&mt)))return false;
 mt->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);mt->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32);
 hr=rd->SetCurrentMediaType(stream,nullptr,mt);mt->Release();if(FAILED(hr))return false;
 if(FAILED(rd->GetCurrentMediaType(stream,&mt)))return false;
 UINT64 dims=0;mt->GetUINT64(MF_MT_FRAME_SIZE,&dims);w=dims>>32;h=(UINT)dims;
 UINT32 pitch=w*4;mt->GetUINT32(MF_MT_DEFAULT_STRIDE,&pitch);stride=int(pitch);mt->Release();
 return w&&h&&w<=3840&&h<=2160&&abs((long long)stride)>=w*4&&abs((long long)stride)<=32768;
 }
 bool Read(double sec){
 if(!rd&&!Init()){Free();return false;}
 SetTimer(hw,7,1200,nullptr);
 PROPVARIANT at={};at.vt=VT_I8;auto target=llround(sec*1e7);at.hVal.QuadPart=max(0LL,target-llround(1.25e7/fps));
 if(FAILED(rd->SetCurrentPosition(GUID_NULL,at)))return false;
 auto until=GetTickCount64()+450;
 for(int i=0;i<220&&GetTickCount64()<until;i++){
 IMFSample* f=nullptr;DWORD flags=0;LONGLONG t=0;
 if(FAILED(rd->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM,0,nullptr,&flags,&t,&f)))return false;
 if(!f){if(flags&MF_SOURCE_READERF_ENDOFSTREAM)return false;continue;}
 if(t+llround(5e6/fps)<target){f->Release();continue;}
 IMFMediaBuffer* mem=nullptr;auto hr=f->ConvertToContiguousBuffer(&mem);f->Release();if(FAILED(hr))return false;
 BYTE* buf=nullptr;DWORD n=0;bool ok=false;
 if(SUCCEEDED(mem->Lock(&buf,nullptr,&n))){
 if(n>=abs(stride)*h){rgb.resize(w*h*4);for(UINT y=0;y<h;y++)memcpy(rgb.data()+w*4*y,buf+abs(stride)*(stride<0?h-1-y:y),w*4);ok=true;}
 mem->Unlock();}
 mem->Release();return ok;
 }
 return false;
 }
} preview;



using V=void*;
struct Track{int id;char* name;Track* next;};
struct Builtin {
 HMODULE dll=nullptr;V ctx=nullptr,mp=nullptr;
 using fmt=unsigned(*)(V*,char*,unsigned*,unsigned*,unsigned*,unsigned*);
 using lockfn=V(*)(V,V*);
 using present=void(*)(V,V);
#define API(ret,s,...) ret(*s)(__VA_ARGS__) = nullptr;
 API(V,newInst,int,const char**) API(void,release,V) API(V,media_new_path,V,const char*) API(void,media_release,V)
 API(V,media_player_new_from_media,V) API(void,media_player_release,V) API(int,media_player_play,V) API(void,media_player_stop,V) API(void,media_player_next_frame,V)
 API(void,media_player_set_pause,V,int) API(int,media_player_get_state,V) API(float,media_player_get_fps,V)
 API(long long,media_player_get_time,V) API(long long,media_player_get_length,V) API(void,media_player_set_time,V,long long)
 API(int,media_player_set_rate,V,float) API(int,audio_set_volume,V,int) API(int,audio_set_delay,V,long long) API(Track*,audio_get_track_description,V)
 API(int,audio_get_track,V) API(int,audio_set_track,V,int) API(void,track_description_list_release,Track*)
 API(void,video_set_callbacks,V,lockfn,V,present,V) API(void,video_set_format_callbacks,V,fmt,V)
 API(int,video_get_size,V,unsigned,unsigned*,unsigned*)
#undef API
 bool Setup(){
 if(WindowsOnly)return false;
 if(dll)return newInst!=nullptr;
 dll=LoadLibraryExW((baseDir+L"codecs\\libvlc.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!dll)return false;
#define F(x) x=(decltype(x))GetProcAddress(dll,"libvlc_" #x);if(!x)return false;
 F(release) F(media_new_path) F(media_release) F(media_player_new_from_media) F(media_player_release) F(media_player_play) F(media_player_stop) F(media_player_next_frame)
 F(media_player_set_pause) F(media_player_get_state) F(media_player_get_fps) F(media_player_get_time) F(media_player_get_length)
 F(media_player_set_time) F(media_player_set_rate) F(audio_set_volume) F(audio_set_delay) F(audio_get_track_description) F(audio_get_track) F(audio_set_track)
 F(track_description_list_release) F(video_set_callbacks) F(video_set_format_callbacks) F(video_get_size)
#undef F
 newInst=(decltype(newInst))GetProcAddress(dll,"libvlc_new");return newInst!=nullptr;
 }
 SRWLOCK gate=SRWLOCK_INIT;
 unsigned w=0,h=0,sw=0,sh=0,pitch=0,limit=1280;
 BYTE* raw=nullptr;BYTE* copy=nullptr;
 atomic<int> maxFPS{0},skips{0};atomic<bool> waiting{false},stepping{false};
 ULONGLONG prev=0;
 // While paused the vmem output can repeat the same image. Only keep
 // pictures explicitly requested by the user, never the playback stream.
 vector<vector<BYTE>> trail;
 // Lossless, independent frames. A full-sized entry is always raw.
 vector<BYTE> selectedPicture;
 ULONGLONG lastForward=0;
 int burst=0;
 vector<BYTE> Pack(size_t bytes){
  COMPRESSOR_HANDLE enc=nullptr;
  if(CreateCompressor(COMPRESS_ALGORITHM_XPRESS,nullptr,&enc)){
   unique_ptr<BYTE[]> tmp(new BYTE[bytes]);
   SIZE_T n=0;
   bool ok=Compress(enc,copy,bytes,tmp.get(),bytes,&n);
   CloseCompressor(enc);
   if(ok&&n&&n<bytes)return vector<BYTE>(tmp.get(),tmp.get()+n);
  }
  return vector<BYTE>(copy,copy+bytes);
 }
 bool Expand(int depth,vector<BYTE>& dst){
  auto& entry=trail[trail.size()-depth];
  size_t bytes=size_t(pitch)*h;
  if(entry.size()==bytes){dst=entry;return true;}
  DECOMPRESSOR_HANDLE dec=nullptr;
  if(!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS,nullptr,&dec))return false;
  dst.resize(bytes);SIZE_T n=0;
  bool ok=Decompress(dec,entry.data(),entry.size(),dst.data(),bytes,&n);
  CloseDecompressor(dec);return ok&&n==bytes;
 }
 // Only a pre-cued resume showed a repeatable sound lead in the
 // vmem path. Limit the compensation to half a frame and 16.7 ms.
 bool compensated=false;
 void ClearDelay(){
  if(compensated&&mp)audio_set_delay(mp,0);
  compensated=false;
 }
 int behind=0,cueBehind=0;bool lead=false;
 bool manualFrame=false;
 // Pre-roll can repeat its lead picture when the paused video output wakes.
 // Keep that one picture only across the transition, never during playback.
 vector<BYTE> leadPicture;
 int rejectRepeats=0;
 bool retryAllowed=false;
 double resumeTarget=0;
 bool Retry(unsigned id){
  AcquireSRWLockExclusive(&gate);
  if(ticket!=id||align!=Resume){ReleaseSRWLockExclusive(&gate);return false;}
  different=false;deadline=GetTickCount64()+1250;
  double t=max(0.,resumeTarget-.42);
  ReleaseSRWLockExclusive(&gate);
  media_player_set_time(mp,llround(t*1000));return true;
 }
 int deferred=0;
 unsigned ticket=0;
 bool Finish(unsigned id){AcquireSRWLockShared(&gate);bool current=ticket==id;ReleaseSRWLockShared(&gate);return current;}
 bool Defer(int dir){
  AcquireSRWLockExclusive(&gate);
  bool busy=(align==Cue&&!((dir<0&&behind<(int)trail.size())||(dir>0&&behind)))||align==Previous||align==Following||align==TakeNext;
  if(busy)deferred=clamp(deferred+dir,-120,120);
  ReleaseSRWLockExclusive(&gate);
  return busy;
 }
 int Pending(){
  AcquireSRWLockExclusive(&gate);
  int d=deferred;deferred=0;
  ReleaseSRWLockExclusive(&gate);return d;
 }
 enum Align {Idle, Resume, Previous, Following, TakeNext, Hold, Cue, Cued};
 Align align=Idle;
 vector<BYTE> prior;
 bool different=false;
 ULONGLONG deadline=0;
 atomic<ULONGLONG> first{0};
 const BYTE* picture() const {return behind?selectedPicture.data():copy;}
 void ResetLocked(){
  rejectRepeats=0;retryAllowed=false;vector<BYTE>().swap(leadPicture);
  ++ticket;deferred=0;align=Idle;behind=0;manualFrame=false;different=false;
  trail.clear();vector<BYTE>().swap(prior);vector<BYTE>().swap(selectedPicture);burst=0;lastForward=0;
 }
 void Reset(){AcquireSRWLockExclusive(&gate);ResetLocked();ReleaseSRWLockExclusive(&gate);}
 // The frame time is latched by the video callback. The input clock can
 // be several tenths behind, while sampling at click time adds UI latency.
 double PausePosition(double input){
  auto origin=first.load();
  if(!origin||rate!=1||seekAt||maxFPS.load())return input;
  AcquireSRWLockShared(&gate);
  auto shownAt=prev;
  ReleaseSRWLockShared(&gate);
  if(shownAt<origin)return input;
  double t=(shownAt-origin)*.001;
  return fabs(t-input)<.8 ? min(t,lengthSec) : input;
 }
 // Some AVI demuxers deliver the first picture after a coarser seek.
 double leadTime(double seconds) const {
  if(ext==L".avi")return max(seconds,.34);
  if(fps>=20&&fps<=30)return max(seconds,3.6/fps);
  return seconds;
 }
 bool StepPicture(int dir,double target){
  bool advance=false,replay=false;
  AcquireSRWLockExclusive(&gate);
  if(!copy||!w){ReleaseSRWLockExclusive(&gate);return false;}
  if(align!=Idle&&align!=Hold&&align!=Cue&&align!=Cued){ReleaseSRWLockExclusive(&gate);return false;}
  size_t bytes=size_t(pitch)*h;
  // Stepping inside the cached trail does not invalidate the pre-cued decoder.
  if(align!=Cued)vector<BYTE>().swap(leadPicture);
  rejectRepeats=0;
  manualFrame=true;
  auto now=GetTickCount64();
  burst=dir>0?(lastForward&&now-lastForward<190?burst+1:1):0;
  lastForward=dir>0?now:0;
  if(dir<0&&behind<(int)trail.size())++behind;
  else if(dir>0&&behind)--behind;
  else if(dir>0&&align!=Hold&&!(align==Cued&&(cueBehind||lead))){
   align=Idle;++ticket;if(trail.size()==4){
    rotate(trail.begin(),trail.begin()+1,trail.end());
    trail.back()=Pack(bytes);
   }else trail.push_back(Pack(bytes));advance=true;
  }else{
   if(behind)memcpy(copy,picture(),bytes);
   trail.clear();behind=0;different=false;prior.clear();
   ++ticket;align=dir<0?Previous:Following;deadline=GetTickCount64()+1100;replay=true;
  }
  if(behind&&!Expand(behind,selectedPicture)){
   ResetLocked();ReleaseSRWLockExclusive(&gate);return false;
  }
  if(!behind)vector<BYTE>().swap(selectedPicture);
  ReleaseSRWLockExclusive(&gate);
  if(advance)media_player_next_frame(mp);
  else if(replay){
   media_player_set_pause(mp,0);
   media_player_set_time(mp,llround(max(0.,target-leadTime(.16))*1000));
  }else InvalidateRect(view,nullptr,false);
  return true;
 }
 // Re-align the muted decoder while paused. The user can still browse the
 // history, whose newest picture stays in copy throughout the seek.
 void PrepareResume(double target,bool latest){
  AcquireSRWLockExclusive(&gate);
  int index=latest?0:behind;
  if(latest)target+=behind/fps;
  if(!manualFrame||!copy||target<.25||lengthSec-target<.55||
     (align==Cued&&cueBehind==index)||(latest&&align!=Idle)||
     (align!=Idle&&align!=Cued&&align!=Hold)){
   ReleaseSRWLockExclusive(&gate);return;
  }
  // Leave one decoded picture of runway. Some VLC outputs discard
  // the first pending picture when restarting their presentation clock.
  cueBehind=index;lead=index<(int)trail.size();
  int anchor=index+int(lead);
  if(anchor&&!Expand(anchor,prior)){prior.clear();ReleaseSRWLockExclusive(&gate);return;}
  ++ticket;align=Cue;different=false;deadline=GetTickCount64()+950;
  ReleaseSRWLockExclusive(&gate);
  if(rate==1&&fps>=1)compensated=audio_set_delay(mp,llround(min(16667.,500000./fps)))==0;
  media_player_set_pause(mp,0);
  media_player_set_time(mp,llround(max(0.,target-leadTime(.15))*1000));
 }
 bool Rejoin(double target){
  AcquireSRWLockExclusive(&gate);
  if((align==Cue||align==Cued)&&behind==cueBehind&&behind){
   memcpy(copy,picture(),size_t(pitch)*h);behind=cueBehind=0;
  }
  if(align==Cued&&!behind&&!cueBehind){first=0;
   auto stale=std::move(leadPicture);
   ResetLocked();
   if(stale.size()==size_t(pitch)*h&&memcmp(stale.data(),copy,stale.size())){
    leadPicture.swap(stale);rejectRepeats=2;
   }
   ReleaseSRWLockExclusive(&gate);

   return false;
  }
  if(align==Cue&&!behind&&!cueBehind){lead=false;
   align=Resume;resumeTarget=target;retryAllowed=true;manualFrame=false;trail.clear();vector<BYTE>().swap(prior);vector<BYTE>().swap(selectedPicture);ReleaseSRWLockExclusive(&gate);return true;
  }
  if(!manualFrame||!copy){ReleaseSRWLockExclusive(&gate);return false;}
  if(behind)memcpy(copy,picture(),size_t(pitch)*h);
  double preroll=burst>=3&&rate==1&&fps>=24&&GetTickCount64()-lastForward<260 ? .12 : .15;
  ResetLocked();align=Resume;resumeTarget=target;retryAllowed=true;deadline=GetTickCount64()+950;
  ReleaseSRWLockExclusive(&gate);
  media_player_set_pause(mp,0);media_player_set_time(mp,llround(max(0.,target-leadTime(preroll))*1000));
  return true;
 }

 static unsigned Format(V* user,char* chroma,unsigned* x,unsigned* y,unsigned* pitches,unsigned* rows){
 auto& b=*(Builtin*)*user;
 if(!*x||!*y||*x>32768||*y>32768)return 0;
 AcquireSRWLockExclusive(&b.gate);
 b.ResetLocked();b.sw=*x;b.sh=*y;double ratio=min(1.,double(b.limit)/max(*x,*y));
 b.w=*x=max(2L,lround(*x*ratio));b.h=*y=max(2L,lround(*y*ratio));*pitches=b.pitch=(*x*4+31)&~31u;*rows=(*y+31)&~31u;
 memcpy(chroma,"RV32",4);int n=b.pitch * (*rows);
 _aligned_free(b.raw);_aligned_free(b.copy);b.raw=(BYTE*)_aligned_malloc(n,32);b.copy=(BYTE*)_aligned_malloc(n,32);
 bool ok=b.raw&&b.copy;if(ok)memset(b.copy,0,n);ReleaseSRWLockExclusive(&b.gate);return ok?1:0;
 }
 static V Lock(V p,V* planes){return *planes=((Builtin*)p)->raw;}
 static void Show(V p,V data){
 auto& b=*(Builtin*)p;auto now=GetTickCount64();int cap=b.maxFPS;
 if(!b.stepping&&(IsIconic(hw)||(cap&&now+3<b.prev+1000/cap)))return;
 // A paint may be reading the previous image. Preserve the incoming frame.
 AcquireSRWLockExclusive(&b.gate);
 if(!b.first)b.first=now;
 if(b.rejectRepeats&&data==b.raw&&data){
  bool stale=!memcmp(data,b.leadPicture.data(),b.leadPicture.size());
  if(!stale||!--b.rejectRepeats){b.rejectRepeats=0;vector<BYTE>().swap(b.leadPicture);}
  if(stale){ReleaseSRWLockExclusive(&b.gate);return;}
 }
 if(b.align==Hold||b.align==Cued){ReleaseSRWLockExclusive(&b.gate);return;}
 if(b.align!=Idle&&data==b.raw&&data&&b.copy){
  size_t bytes=size_t(b.pitch)*b.h;
  const int anchor=b.cueBehind+int(b.lead);
  const BYTE* ref=(b.align==Cue&&anchor)?b.prior.data():b.copy;
  bool match=true;
  for(unsigned y=0;y<b.h&&match;y+=3)
   match=!memcmp(b.raw+y*b.pitch,ref+y*b.pitch,b.w*4);
  if(b.align==TakeNext&&!match){
   memcpy(b.copy,b.raw,bytes);b.align=Hold;PostMessage(hw,WM_APP+12,1,b.ticket);
   ReleaseSRWLockExclusive(&b.gate);return;
  }
  if(!match){
   b.different=true;
   if(b.align==Previous)b.prior.assign(b.raw,b.raw+bytes);
  }
  if((match&&b.different)||now>=b.deadline){
   if(b.align==Following&&now<b.deadline){b.align=TakeNext;ReleaseSRWLockExclusive(&b.gate);return;}
   if(b.align==Cue){
    if(match&&b.different&&b.lead)b.leadPicture=std::move(b.prior);
    vector<BYTE>().swap(b.prior);b.align=match&&b.different?Cued:Hold;
    PostMessage(hw,WM_APP+12,1,b.ticket);
    ReleaseSRWLockExclusive(&b.gate);return;
   }
   if(b.align==Resume&&b.retryAllowed&&!match&&now>=b.deadline){
    b.retryAllowed=false;b.deadline=now+1250;
    if(PostMessage(hw,WM_APP+13,0,b.ticket)){ReleaseSRWLockExclusive(&b.gate);return;}
   }
   bool back=b.align!=Resume;
   if(back&&!b.prior.empty()){b.selectedPicture=b.prior;b.trail.push_back(std::move(b.prior));b.behind=1;}
   b.align=back?Hold:Idle;
   PostMessage(hw,WM_APP+12,back,b.ticket);
  }
  ReleaseSRWLockExclusive(&b.gate);return;
 }

if(data&&data==b.raw&&b.copy){std::swap(b.copy,b.raw);b.prev=now;}
 ReleaseSRWLockExclusive(&b.gate);
 if(!b.waiting.exchange(true))PostMessage(hw,WM_APP+2,0,0);else ++b.skips;
 }
 bool Open(){
 if(!Setup())return false;
 limit=eco==5?320:eco==10?480:eco>0?640:1280;
 maxFPS=eco==1?15:eco;compensated=false;first=0;prev=0;waiting=false;stepping=false;skips=0;
 // Shorten the decoded queue only on fixed local drives.
 const bool local=path.size()>2 && path[1]==L':' && GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED;
 const char* opts[]={"--no-plugins-cache","--no-media-library","--no-video-title-show","--no-osd","--no-spu","--no-sub-autodetect-file","--avcodec-threads=2",gpu?"--avcodec-hw=any":"--avcodec-hw=none","--drop-late-frames","--skip-frames","--quiet","--no-stats","--file-caching=60"};
 ctx=newInst(int(sizeof(opts)/sizeof(*opts))-(local?0:1),opts);if(!ctx)return false;
 string name(path.size()*4+1,0);WideCharToMultiByte(CP_UTF8,0,path.c_str(),-1,name.data(),name.size(),nullptr,nullptr);
 V media=media_new_path(ctx,name.c_str());if(!media)return false;
 mp=media_player_new_from_media(media);media_release(media);if(!mp)return false;
 video_set_callbacks(mp,Lock,nullptr,Show,this);video_set_format_callbacks(mp,Format,nullptr);
 audio_set_volume(mp,0);return media_player_play(mp)==0;
 }
 void Close(){
 if(mp){media_player_stop(mp);media_player_release(mp);mp=nullptr;}
 if(ctx){release(ctx);ctx=nullptr;}
 Reset();_aligned_free(raw);_aligned_free(copy);raw=copy=nullptr;w=h=0;
 }
} vl;
int rendered=0;
void DrawBuilt(HDC dc){
 if(!vl.mp)return;
 unsigned vw=0,vh=0;vl.video_get_size(vl.mp,0,&vw,&vh);
 RECT r;GetClientRect(view,&r);AdjustVideo(r);
 AcquireSRWLockShared(&vl.gate);
 if(vl.copy||preview.visible){
 int w=vl.w,h=vl.h;
 if(vw&&vw<=vl.sw&&vl.sw-vw<64)w=lround(w*double(vw)/vl.sw);
 if(vh&&vh<=vl.sh&&vl.sh-vh<64)h=lround(h*double(vh)/vl.sh);
 if(preview.visible){w=preview.w;h=preview.h;}BITMAPINFO bi={};auto& b=bi.bmiHeader;b.biSize=sizeof(b);b.biWidth=preview.visible?w:vl.pitch/4;b.biHeight=preview.visible?-h:-int(vl.h);b.biPlanes=1;b.biBitCount=32;
 auto c=Crop();double ratio=min(double(r.right-r.left)/(rot%2?h:w),double(r.bottom-r.top)/(rot%2?w:h));
 int a=max(1L,lround(w*ratio)),d=max(1L,lround(h*ratio));
 int saved=SaveDC(dc);SetGraphicsMode(dc,GM_ADVANCED);float co=rot==0?1:rot==2?-1:0,si=rot==1?1:rot==3?-1:0,m=mirror?-1:1;
 XFORM xf={co*m,si,-si*m,co,(r.left+r.right)*.5f,(r.top+r.bottom)*.5f};SetWorldTransform(dc,&xf);
 SetStretchBltMode(dc,COLORONCOLOR);StretchDIBits(dc,-a/2,-d/2,a,d,int(c.left*w),int(c.top*h),max(1,int(w/zoom)),max(1,int(h/zoom)),preview.visible?preview.rgb.data():vl.picture(),&bi,DIB_RGB_COLORS,SRCCOPY);RestoreDC(dc,saved);
 }
 ReleaseSRWLockShared(&vl.gate);
}
LRESULT CALLBACK VideoProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
 if(internal&&msg==WM_PAINT){PAINTSTRUCT p;auto d=BeginPaint(h,&p);if(p.fErase)FillRect(d,&p.rcPaint,(HBRUSH)GetStockObject(BLACK_BRUSH));DrawBuilt(d);EndPaint(h,&p);return 0;}
 if(internal&&msg==WM_ERASEBKGND){RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));return 1;}
 return DefSubclassProc(h,msg,w,l);
}



bool rotateOnly=false;long long frameIndex=-1;
bool backPaused=false,changing=false;double backPos=-1;
UINT64 statsAt=0,statCpu=0,adjustAt=0;int stable=0,pressure=0;ULONG lastDrawn=0,lastLost=0,statDraw=0;
S status;int controlsH=126;bool binding=false;
void Redraw(){RECT r={0,height-126,width,height};InvalidateRect(hw,&r,false);}
void Header(){RECT r={0,0,width,41};InvalidateRect(hw,&r,false);}
void Place(HWND o){if(!o||!IsWindow(o))return;RECT r;GetWindowRect(o,&r);POINT p={width/2-(r.right-r.left)/2,int(GetWindowLongPtr(o,GWLP_USERDATA))};ClientToScreen(hw,&p);SetWindowPos(o,nullptr,p.x,p.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);}
void HUD(HWND o,const S& text,int y,int wide,int high){
 if(text.empty()||IsIconic(hw)){ShowWindow(o,SW_HIDE);return;}
 wide=min(wide,width-16);SetWindowLongPtr(o,GWLP_USERDATA,y);SetWindowText(o,text.c_str());POINT p={(width-wide)/2,y};ClientToScreen(hw,&p);SetWindowPos(o,HWND_TOP,p.x,p.y,wide,high,SWP_NOACTIVATE|SWP_SHOWWINDOW);InvalidateRect(o,nullptr,true);
}
void Say(S s){HUD(note,s,full?10:51,min(680,40+int(s.size())*15),28);SetTimer(hw,4,1750,nullptr);}
void ResetWatch(){lastDrawn=lastLost=0;steps=score=miss=0;grace=GetTickCount64()+1850;last=0;stable=pressure=0;}
void Interval(){if(hw)SetTimer(hw,1,!ready?35:loopB>0?65:cues.empty()?250:90,nullptr);}
void Gain(){
 if(!ready)return;int v=paused||muted||quiet?0:vol;
 if(internal)vl.audio_set_volume(vl.mp,v);else player->SetVolume(v*.01f);
}
double Current(){
 if(!ready||paused||quiet||ended)return pos;
 double t=internal?vl.media_player_get_time(vl.mp)*.001:player->me->GetCurrentTime();
 return isfinite(t)&&t>=0?t:pos;
}
void Begin(bool use,bool keep);
void Next(int dir,bool folderOnly);
void SubText();
// A click may arrive after the last frame but before the next monitor tick.
bool WindowsAtEnd(){
 if(!ready||internal||!player||player->me->IsSeeking())return false;
 if(player->me->IsEnded())return true;
 return frames&&frames->eof&&frames->shown>=0&&lengthSec>0&&
        player->me->GetCurrentTime()>=lengthSec-1.0/max(1.,fps);
}
void PauseAtEnd(){
 pos=lengthSec;ended=paused=true;Gain();
 if(!internal){
  KillTimer(hw,9);
  player->Pause();
  // The end callback can beat the last presentation timer.
  if(frames&&!frames->eof)frames->Show(lengthSec,true);
 }
 Redraw();
}
void Seek(double sec,bool loop=false){
 if(!ready)return;
 if(!loop&&!paused&&WindowsAtEnd())PauseAtEnd();
 frameIndex=-1;pos=seekPos=clamp(sec,0.,max(0.,lengthSec-.001));ended=false;
 seekAt=GetTickCount64();
 if(!loop){quiet=seekAt+(internal?150:100);Gain();SetTimer(hw,2,55,nullptr);}
 if(internal){KillTimer(hw,11);vl.ClearDelay();vl.Reset();vl.first=0;vl.stepping=paused;vl.media_player_set_time(vl.mp,llround(pos*1000));preview.visible=false;if(paused)SetTimer(hw,6,55,nullptr);}
 else if(FAILED(player->me->SetCurrentTime(pos))){Switch(L"fallback");return;}
 if(frames&&!frames->Show(pos,true))PostMessage(hw,WM_APP+1,generation,0);
 ResetWatch();SubText();Redraw();
}
void Toggle(){
 if(!ready)return;
 if(!paused&&WindowsAtEnd())PauseAtEnd();
 frameIndex=-1;if(!paused){pos=Current();paused=true;Gain();if(internal){vl.ClearDelay();pos=vl.PausePosition(pos);vl.stepping=true;vl.media_player_set_pause(vl.mp,1);}else player->Pause();if(frames)KillTimer(hw,9);}
 else{
 KillTimer(hw,11);KillTimer(hw,6);preview.Clear();
 if(ended&&internal){Begin(true,false);return;}
 if(ended){Seek(0);if(!ready)return;}
 paused=false;
 if(internal){if(vl.Rejoin(pos)){quiet=GetTickCount64()+1150;SetTimer(hw,2,55,nullptr);}vl.first=0;vl.stepping=false;vl.media_player_set_pause(vl.mp,0);}else if(FAILED(player->Play())){paused=true;Begin(false,true);backPaused=false;return;}
 if(frames){SetTimer(hw,9,frames->wake?45:10,nullptr);frames->Schedule(pos);}Gain();}
 ResetWatch();Redraw();
}
double frameBase=0;
void Step(int dir){
 if(!ready)return;if(!paused)Toggle();if(frames&&frames->shown>=0&&(frameIndex<0||dir>0)){
 pos=frames->shown;
 if(dir>0&&!ended&&frames->pending&&frames->due>pos){
 double t=frames->due;Seek(t);frameIndex=llround(t*fps);return;
 }
 }
 double f=clamp(fps,1.,240.);
 // Keep the decoder and presentation clock on the same timeline. FrameStep
 // can leave queued samples on a running clock during a long pause.
 // Accumulate successive clicks from the requested frame even while seeking.
 long long ix=frameIndex>=0?frameIndex:ended?llround(lengthSec*f)-1:llround(pos*f);
 long long next=clamp(ix+dir,0LL,max(0LL,llround(lengthSec*f)-1));
 if(internal&&paused&&vl.Defer(dir))return;
 if(frameIndex==next)return;
 if(internal&&!ended&&!preview.visible&&!drag&&vl.StepPicture(dir,next/f)){
  KillTimer(hw,6);frameIndex=next;pos=next/f;
  if(dir<0)vl.PrepareResume(pos,true);
  SetTimer(hw,11,520,nullptr);
  SubText();Redraw();return;
 }
 Seek((next+(internal?.1:.12))/f);
 frameIndex=next;
}
S RateText(){wchar_t b[48];swprintf(b,48,L"%.3g×",rate);return b;}
void Speed(double v){
 rate=clamp(v,.5,2.);
 if(ready){if(internal){vl.ClearDelay();vl.media_player_set_rate(vl.mp,rate);}else if(FAILED(player->me->SetPlaybackRate(rate))){rate=player->me->GetPlaybackRate();Say(Lbl(L"この速度には対応していません",L"Speed not supported"));}}
 ResetWatch();Redraw();
}
void CloseEngine(){
 // MFShutdown can dispatch synchronous window messages. Detach before
 // releasing COM objects so a nested playback command cannot reuse them.
 ready=false;
 auto closing=player;player=nullptr;
 ++generation;KillTimer(hw,11);KillTimer(hw,6);preview.Clear();KillTimer(hw,1);KillTimer(hw,2);quiet=0;
 if(closing){closing->SetVolume(0);closing->Shutdown();}
 vl.Close();statsAt=statCpu=statDraw=rendered=0;
}
// Keep failures visible until the next open, without a modal dialog.
void PlaybackError(S reason={},S hint={}){
 CloseEngine();paused=ended=false;lengthSec=pos=0;drag=0;
 if(GetCapture()==hw)ReleaseCapture();
 errorTitle=reason.empty()?Lbl(L"動画を再生できません",L"Cannot play this video"):reason;
 errorHint=hint.empty()?Lbl(L"Windows 非対応の形式か、ファイルが破損している可能性があります。",L"Windows may not support the format, or the file may be damaged."):hint;
 SetWindowText(hw,(errorTitle+L"  —  NASVIdeo").c_str());
 for(auto h:{view,subtitle,meter,note})ShowWindow(h,SW_HIDE);
 InvalidateRect(hw,nullptr,false);
}
void NewSurface(){if(view)DestroyWindow(view);view=CreateWindowEx(0,L"STATIC",L"",0x48000004,0,41,width,height-167,hw,nullptr,GetModuleHandle(nullptr),nullptr);SetWindowSubclass(view,VideoProc,1,0);}
void Begin(bool use,bool keep){
 if(WindowsOnly)use=false;
 if(changing)return;changing=true;
 backPos=keep?Current():-1;backPaused=keep&&paused;
 if(ready)Save();CloseEngine();if(start)NewSurface();
 frameIndex=-1;internal=use;ended=paused=false;start=GetTickCount64();lengthSec=pos=0;seekAt=0;fps=30;
 SetWindowText(hw,(title+L"  —  NASVIdeo"+(internal?L"  [内蔵]":L"")).c_str());
 ShowWindow(view,SW_SHOWNOACTIVATE);Layout();
 bool ok=false;
 if(use)ok=vl.Open();
 else if(SUCCEEDED(modern.Open())){player=&modern;ok=true;}
 if(!WindowsOnly&&!ok&&!use){frames.reset();internal=true;NewSurface();ShowWindow(view,SW_SHOWNOACTIVATE);Layout();ok=vl.Open();}
 changing=false;
 if(!ok){PlaybackError();return;}
 Interval();ResetWatch();Header();Redraw();
}
void Learn(bool);
void Failed(){
 if(frames){skipDirect=path;Begin(false,ready);return;}
 if(!WindowsOnly&&!internal){Begin(true,ready);return;}
 if(automatic){Learn(false);automatic=false;manual=true;Begin(false,ready);return;}
 PlaybackError();
}
void Learn(bool set){
 if(token.empty()||!resume||privacy)return;
 S key=L"winner="+token;
 lines.erase(remove(lines.begin(),lines.end(),key),lines.end());
 if(set){lines.insert(lines.begin(),key);int n=0;lines.erase(remove_if(lines.begin(),lines.end(),[&](const S&s){return s.find(L"winner=")==0&&++n>64;}),lines.end());}
}
void Started(){
 ready=true;ResetWatch();Interval();
 if(!internal){
 if(frames){fps=frames->freq;if(!backPaused){SetTimer(hw,9,frames->wake?45:10,nullptr);frames->Schedule(pos);}}else{
 DWORD n=0;player->me->GetNumberOfStreams(&n);
 for(DWORD i=0;i<n;i++){PROPVARIANT v={};
 if(SUCCEEDED(player->me->GetStreamAttribute(i,MF_MT_FRAME_RATE,&v))&&v.vt==VT_UI8&&v.uhVal.LowPart){double t=double(v.uhVal.HighPart)/v.uhVal.LowPart;if(t>=1&&t<=240)fps=t;}
 PropVariantClear(&v);}
 }if(mirror)player->me->EnableHorizontalMirrorMode(TRUE);
 }else{float f=vl.media_player_get_fps(vl.mp);if(f>=1&&f<=240)fps=f;}
 if(backPos<0&&!token.empty()&&resume&&!privacy)for(auto&s:lines){S prefix=L"position="+token;if(s.find(prefix)==0){double t=_wtoi64(s.c_str()+prefix.size())*.001;if(t>=.5&&t<lengthSec-.35)backPos=t;break;}}
 paused=backPaused;vl.stepping=paused;
 if(backPos>=0){Seek(backPos);if(!ready)return;}
 if(rate!=1)Speed(rate);
 Gain();
 if(internal){if(paused)vl.media_player_set_pause(vl.mp,1);}
 else if(!paused&&FAILED(player->Play())){Failed();return;}
 Layout();Redraw();Header();
}
void UpdateStats(ULONGLONG now){
 if(!stats&&eco!=1)return;
 if(statsAt&&now-statsAt<975)return;
 FILETIME a,b,c,d;GetProcessTimes(GetCurrentProcess(),&a,&b,&c,&d);
 auto ticks=[](FILETIME f){return ((ULONGLONG)f.dwHighDateTime<<32)+f.dwLowDateTime;};
 ULONGLONG cpu=ticks(c)+ticks(d);
 DWORD count=rendered;
 if(frames)count=frames->count;else if(!internal){PROPVARIANT v={};if(SUCCEEDED(player->me->GetStatistics(MF_MEDIA_ENGINE_STATISTIC_FRAMES_RENDERED,&v)))count=v.ulVal;PropVariantClear(&v);}
 if(statsAt){
 double elapsed=now-statsAt,cores=(cpu-statCpu)/10000./elapsed;
 SYSTEM_INFO info;GetSystemInfo(&info);double load=cores*100/max(1UL,info.dwNumberOfProcessors);
 double shown=(count>=statDraw?count-statDraw:0)*1000./elapsed;
 if(eco==1&&internal&&!paused&&!IsIconic(hw)){
 if(cores>.8||load>65||shown<vl.maxFPS*.7){stable=0;if(++pressure>=2){vl.maxFPS=vl.maxFPS>10?10:5;pressure=0;}}
 else{pressure=0;if(++stable>=8){vl.maxFPS=vl.maxFPS<10?10:15;stable=0;}}
 }
 if(stats){wchar_t t[150];swprintf(t,150,L"CPU %.2f%%     %.1f fps    %ls    %ls",load,shown,internal?L"libVLC":L"Windows",paused?L"Ⅱ":score?Lbl(L"確認中",L"Checking").c_str():Lbl(L"安定",L"Stable").c_str());HUD(meter,t,full?47:85,380,25);}
 }
 statsAt=now;statCpu=cpu;statDraw=count;
}
void Monitor(){
 if(!player&&!vl.mp)return;
 auto now=GetTickCount64();int state=internal?vl.media_player_get_state(vl.mp):0;
 if(state==7){Failed();return;}
 if(!ready){
 if(now-start>(internal?15000:4500)){
  if(!frames&&!internal)PlaybackError(Lbl(L"動画の読み込みがタイムアウトしました",L"Loading timed out"),Lbl(L"接続や保存先を確認して、もう一度開いてください。",L"Check the connection and file location, then retry."));
  else Failed();
  return;
 }
 if(internal){if(state!=3&&state!=4)return;lengthSec=vl.media_player_get_length(vl.mp)*.001;}
 else{
 if(!player->me->GetReadyState())return;
 DWORD w,h;if(!frames&&(FAILED(player->me->GetNativeVideoSize(&w,&h))||!w))return;
 lengthSec=player->me->GetDuration();
 }
 if(!isfinite(lengthSec)||lengthSec<=0){lengthSec=0;return;}
 Started();return;}
 UpdateStats(now);
 if(paused||drag==1||changing)return;
 if((internal?state==6:player->me->IsEnded())&&now>seekAt+350){
 if(repeat||loopB>0){if(internal){pos=loopB>0?loopA:0;paused=true;Begin(true,true);backPaused=false;}else{Seek(loopB>0?loopA:0,true);if(ready&&player&&FAILED(player->Play()))Failed();}}
 else if(idx+1<files.size()){ended=true;Next(1,false);}
 else PauseAtEnd();
 return;}
 int old=(int)pos;double curr=Current();
 pos=curr;if(loopB>0&&pos>=loopB){Seek(loopA,true);return;}
 SubText();if((int)pos!=old)Redraw();
 if(watch&&now>grace&&last>0&&!IsIconic(hw)&&loopB<0&&!menuActive&&now-last>=210){
 if(curr-previous<(now-last)*.00042*rate)miss++;
 if(++steps>=4){
 bool trouble=miss>=2;
 if(frames){
 if(lastDrawn){ULONG d=frames->count-lastDrawn,l=frames->lost-lastLost;trouble|=l>=3&&l>.13*(d+l);}
 lastDrawn=frames->count;lastLost=frames->lost;
 }else if(!internal){
 PROPVARIANT a={},b={};
 if(SUCCEEDED(player->me->GetStatistics(MF_MEDIA_ENGINE_STATISTIC_FRAMES_RENDERED,&a))&&SUCCEEDED(player->me->GetStatistics(MF_MEDIA_ENGINE_STATISTIC_FRAMES_DROPPED,&b))&&a.vt==VT_UI4&&b.vt==VT_UI4){
 if(lastDrawn&&a.ulVal>=lastDrawn&&b.ulVal>=lastLost){
 ULONG drawn=a.ulVal-lastDrawn,lost=b.ulVal-lastLost;
 trouble|=lost>=3&&lost>.13*(drawn+lost);}
 lastDrawn=a.ulVal;lastLost=b.ulVal;}
 PropVariantClear(&a);PropVariantClear(&b);
 }else trouble|=vl.skips.exchange(0)>=4;
 score=trouble?score+1:max(0,score-1);steps=miss=0;
 if(!trouble&&!eco&&automatic&&++stable==10&&!vl.maxFPS)Learn(true);
 if(trouble)stable=0;
 if(score>=(quality?3:2)&&now>adjustAt){
 if(optimize&&!eco&&!manual){
 if(!internal){automatic=true;adjustAt=now+9000;Begin(true,true);Say(Lbl(L"カクつき検知　内蔵再生",L"Stutter detected · Built-in"));return;}
 int f=vl.maxFPS?int(vl.maxFPS):int(fps*rate);vl.maxFPS=f>30?30:f>24&&quality?24:f>15?15:f>10?10:5;adjustAt=now+12000;automatic=true;Learn(false);
 }else Say(Lbl(L"カクつき検知",L"Stutter detected"));
 score=0;}
 if(automatic&&internal&&!eco&&vl.maxFPS&&stable>=20){int f=vl.maxFPS;int n=f==5?10:f==10?15:f==15?24:f==24?30:0;vl.maxFPS=n>=fps*rate?0:n;stable=0;}
 }
 }else if(last&&now-last<210)return;
 last=now;previous=curr;
}


S decode(const string& bytes){
 if(bytes.empty())return L"";int cp=CP_UTF8;
 if(!MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,bytes.data(),bytes.size(),nullptr,0))cp=932;
 S out(bytes.size(),0);int n=MultiByteToWideChar(cp,0,bytes.data(),bytes.size(),out.data(),out.size());out.resize(n);
 if(out.size()&&out[0]==0xfeff)out.erase(0,1);return out;
}
S loadText(S f){
 FILE* file=_wfopen(f.c_str(),L"rb");if(!file)return {};
 fseek(file,0,SEEK_END);long n=ftell(file);rewind(file);
 if(n<=0||n>8*1024*1024){fclose(file);return {};}
 string data(n,0);data.resize(fread(data.data(),1,n,file));fclose(file);
 if(data.size()>2&&data[0]==char(255)&&data[1]==char(254))return S((wchar_t*)(data.data()+2),(data.size()-2)/2);
 return decode(data);
}
S shown;
void SubText(){
 if(cues.empty())return;
 int m=int(pos*1000)-delayMs;
 auto it=upper_bound(cues.begin(),cues.end(),m,[](int m,const Cue& c){return m<c.a;});
 S s;if(it!=cues.begin()&&m<(--it)->b)s=it->text;
 if(shown==s)return;shown=s;int n=1+count(s.begin(),s.end(),L'\n');
 int h=28*min(6,n+int(s.size()*20/max(200,width-100)));
 HUD(subtitle,s,height-(full&&!bar?16:140)-h,min(width-50,40+int(s.size())*21),h);
}
void Subtitle(S f){
 external=f;shown.clear();ShowWindow(subtitle,SW_HIDE);cues.clear();
 auto data=loadText(f);data.erase(remove(data.begin(),data.end(),L'\r'),data.end());data+=L"\n\n";
 for(size_t i=0,j;i<data.size();i=j+1){
 j=data.find(L'\n',i);if(j==S::npos)break;
 S line=data.substr(i,j-i);int a,b,c,d,e,g,h,k;
 if(swscanf(line.c_str(),L"%d:%d:%d%*1[,.]%d --> %d:%d:%d%*1[,.]%d",&a,&b,&c,&d,&e,&g,&h,&k)!=8)continue;
 size_t end=data.find(L"\n\n",j+1);if(end==S::npos)break;
 auto ms=[](int a,int b,int c,int d){return int(clamp(((a*60LL+b)*60+c)*1000+d,0LL,2147483647LL));};
 S t=data.substr(j+1,min(size_t(1600),end-j-1));for(auto tag:{L"<i>",L"</i>",L"<b>",L"</b>"}){size_t p;while((p=t.find(tag))!=S::npos)t.erase(p,wcslen(tag));}
 cues.push_back({ms(a,b,c,d),ms(e,g,h,k),t});j=end+1;
 }
 sort(cues.begin(),cues.end(),[](const Cue&a,const Cue&b){return a.a<b.a;});
 if(ready){Interval();SubText();}Redraw();
}
void Layout(){
 if(!hw||!view||width<=0||height<=0)return;
 int y=full?0:41,h=height-y-(full&&!bar?0:126);
 MoveWindow(view,0,y,width,max(1,h),true);
 if(ready&&player)player->UpdateVideo();if(internal)InvalidateRect(view,nullptr,true);
 Place(meter);Place(note);shown.clear();SubText();InvalidateRect(hw,nullptr,false);
}
void Fullscreen(){
 if(!full){
 maximized=IsZoomed(hw);if(maximized)ShowWindow(hw,SW_RESTORE);GetWindowRect(hw,&previousWnd);
 MONITORINFO inf={sizeof(inf)};GetMonitorInfo(MonitorFromWindow(hw,MONITOR_DEFAULTTONEAREST),&inf);
 RECT r=inf.rcMonitor;full=true;bar=false;SetWindowLongPtr(hw,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);
 SetWindowPos(hw,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
 }else{
 full=false;bar=true;KillTimer(hw,3);SetWindowLongPtr(hw,GWL_STYLE,0x12cf0000);
 RECT r=previousWnd;SetWindowPos(hw,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOZORDER);
 if(maximized)ShowWindow(hw,SW_MAXIMIZE);}
 Layout();
}
void Scale(double factor,int x=-1,int y=-1){
 if(x<0){x=width/2;y=height/2;}
 double old=zoom;zoom=clamp(zoom*factor,1.,8.);
 px+=(x/double(width)-.5)*(1/old-1/zoom);py+=(y/double(height)-.5)*(1/old-1/zoom);Crop();Layout();
}
void LoadIndex(int n){
 if(n<0||n>=files.size())return;
 if(ready){pos=Current();Save();}CloseEngine();
 idx=n;loopA=loopB=-1;rotateOnly=manual=automatic=mirror=false;adjustAt=delayMs=rot=drag=0;zoom=1;px=py=.5;
 token.clear();path.clear();title.clear();Subtitle(L"");
 errorTitle.clear();errorHint.clear();
 if(!Prepare(files[n])){
  PlaybackError(Lbl(L"ファイルを開けません",L"Cannot open file"),Lbl(L"ファイルの場所と読み取り権限を確認してください。",L"Check the file location and read permissions."));return;
 }
 WIN32_FILE_ATTRIBUTE_DATA attr{};
 if(GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&attr)){
  if(attr.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
   PlaybackError(Lbl(L"フォルダーが選択されています",L"Folder selected"),Lbl(L"中の動画ファイルを選んでください。",L"Choose a video file inside the folder."));return;
  }
  if(!attr.nFileSizeHigh&&!attr.nFileSizeLow){
   PlaybackError(Lbl(L"ファイルが空です",L"Empty file"),Lbl(L"コピーやダウンロードが完了しているか確認してください。",L"Check whether the copy or download has finished."));return;
  }
 }
 auto sub=path.substr(0,path.size()-ext.size())+L".srt";
 if(GetFileAttributes(sub.c_str())!=INVALID_FILE_ATTRIBUTES)Subtitle(sub);
 automatic=watch&&optimize&&resume&&token.size()&&find(lines.begin(),lines.end(),L"winner="+token)!=lines.end();
 Begin(automatic||prefer||gpu||eco||(ext==L".mp4"&&syncMP4)||(ext!=L".mp4"&&ext!=L".avi"&&ext!=L".wmv"),false);
}
void Queue(vector<S> paths){
 S sub;vector<S> list;
 for(S f:paths){if(!_wcsicmp(PathFindExtension(f.c_str()),L".srt"))sub=f;else list.push_back(f);}
 if(!list.empty()){files=std::move(list);LoadIndex(0);}
 if(sub.size())Subtitle(sub);
}
void Next(int dir,bool folderOnly){
 if(!folderOnly&&files.size()>1){LoadIndex(idx+dir);return;}
 if(path.empty())return;
 S folder=path.substr(0,path.find_last_of(L"/\\")+1);vector<S> siblings;
 WIN32_FIND_DATA fi;auto h=FindFirstFile((folder+L"*").c_str(),&fi);if(h==INVALID_HANDLE_VALUE)return;
 do{
 if(fi.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
 S x=PathFindExtension(fi.cFileName);CharLowerBuff(x.data(),x.size());
 if(x.size()>1&&S(L"|.mp4|.mkv|.avi|.mov|.mpeg|.mpg|.wmv|.webm|.m4v|.ts|.mts|.m2ts|.flv|.ogv|.ogg|.vob|.h265|.hevc|.3gp|.mxf|.divx|.rmvb|").find(L"|"+x+L"|")!=S::npos)siblings.push_back(folder+fi.cFileName);
 }while(FindNextFile(h,&fi));FindClose(h);
 sort(siblings.begin(),siblings.end(),[](auto&a,auto&b){return StrCmpLogicalW(a.c_str(),b.c_str())<0;});
 for(int i=0;i<siblings.size();i++)if(!_wcsicmp(siblings[i].c_str(),path.c_str())&&i+dir>=0&&i+dir<siblings.size()){
 files={siblings[i+dir]};LoadIndex(0);return;}
 Say(Lbl(L"前後の動画がありません",L"No adjacent video"));
}
void Pick(bool sub){
 vector<wchar_t> buf(65536);OPENFILENAME o={sizeof(o)};o.hwndOwner=hw;o.lpstrFile=buf.data();o.nMaxFile=buf.size();o.Flags=OFN_FILEMUSTEXIST|OFN_EXPLORER|OFN_NOCHANGEDIR|(sub?0:OFN_ALLOWMULTISELECT);
 o.lpstrFilter=sub?L"SRT\0*.srt\0":L"Video\0*.mp4;*.avi;*.mkv;*.webm;*.wmv;*.mov;*.ts;*.m2ts;*.mts;*.flv;*.rmvb;*.mpg;*.mpeg;*.m4v;*.hevc;*.h265;*.ogv;*.ogg;*.vob;*.divx;*.3gp;*.mxf\0All\0*.*\0";
 if(!GetOpenFileName(&o))return;S first=buf.data();auto s=buf.data()+first.size()+1;vector<S> paths;
 if(!*s)paths.push_back(first);else for(;*s;s+=wcslen(s)+1)paths.push_back(first+L"\\"+s);
 Queue(paths);
}
vector<long long> Pins(){
 vector<long long> marks;if(privacy||token.empty())return marks;
 for(auto&s:lines)if(s.find(L"pin="+token)==0)marks.push_back(_wtoi64(s.c_str()+4+token.size()));
 sort(marks.begin(),marks.end());return marks;
}
void Pin(){
 if(!ready||privacy||token.empty()){Say(Lbl(L"履歴オフ中は登録できません",L"Unavailable in private mode"));return;}
 long long t=llround(Current()*1000);for(auto m:Pins())if(abs(m-t)<100){Say(Lbl(L"登録済みです",L"Already saved"));return;}
 if(count_if(lines.begin(),lines.end(),[](S&s){return s.find(L"pin=")==0;})>=200){Say(Lbl(L"登録は200件までです",L"Limit 200"));return;}
 lines.push_back(L"pin="+token+to_wstring(t));Redraw();Save();Say(Lbl(L"登録　",L"Saved  ")+Clock(t*.001));
}
void Mark(){
 double t=Current();if(loopA<0){loopA=t;Say(L"A   "+Clock(t));}
 else if(loopB<0&&t>loopA+.15){loopB=t;Seek(loopA);Say(Clock(loopA)+L" → "+Clock(loopB));}
 else{loopA=loopB=-1;Say(Lbl(L"区間リピート解除",L"A–B cleared"));}
 Interval();Redraw();
}
bool SaveBitmap(HBITMAP bm,LPCWSTR file){
 IWICImagingFactory* f=nullptr;IWICBitmap* src=nullptr;IWICStream* stream=nullptr;IWICBitmapEncoder* enc=nullptr;IWICBitmapFrameEncode* frame=nullptr;
 bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))&&
 SUCCEEDED(f->CreateBitmapFromHBITMAP(bm,nullptr,WICBitmapIgnoreAlpha,&src))&&SUCCEEDED(f->CreateStream(&stream))&&
 SUCCEEDED(stream->InitializeFromFilename(file,GENERIC_WRITE))&&SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc))&&
 SUCCEEDED(enc->Initialize(stream,WICBitmapEncoderNoCache))&&SUCCEEDED(enc->CreateNewFrame(&frame,nullptr))&&SUCCEEDED(frame->Initialize(nullptr))&&
 SUCCEEDED(frame->WriteSource(src,nullptr))&&SUCCEEDED(frame->Commit())&&SUCCEEDED(enc->Commit());
 if(frame)frame->Release();if(enc)enc->Release();if(stream)stream->Release();if(src)src->Release();if(f)f->Release();return ok;
}
void Capture(bool save){
 if(!ready)return;
 RECT r;GetClientRect(view,&r);AdjustVideo(r);int w=r.right-r.left,h=r.bottom-r.top;
 DWORD x=0,y=0;if(frames){x=frames->w;y=frames->h;}else if(player)player->me->GetNativeVideoSize(&x,&y);else{AcquireSRWLockShared(&vl.gate);x=vl.w;y=vl.h;ReleaseSRWLockShared(&vl.gate);}
 if(rot%2)swap(x,y);if(!x||!y||!w||!h)return;
 double ratio=min(double(w)/x,double(h)/y);int a=max(1L,lround(x*ratio)),b=max(1L,lround(y*ratio));
 POINT origin={r.left+(w-a)/2,r.top+(h-b)/2};ClientToScreen(view,&origin);
 HWND layers[]={meter,subtitle,note};bool vis[3];for(int i=0;i<3;i++){vis[i]=IsWindowVisible(layers[i]);ShowWindow(layers[i],SW_HIDE);}
 RedrawWindow(view,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
 HDC dc=GetDC(view),mem=CreateCompatibleDC(dc);auto bm=CreateCompatibleBitmap(dc,a,b);auto orig=SelectObject(mem,bm);
 bool ok=origin.x>=GetSystemMetrics(SM_XVIRTUALSCREEN)&&origin.y>=GetSystemMetrics(SM_YVIRTUALSCREEN);
 for(int yy=0;yy<b&&ok;yy+=6)for(int xx=0;xx<a;xx+=6)if(GetAncestor(WindowFromPoint({origin.x+xx,origin.y+yy}),GA_ROOT)!=hw){ok=false;break;}
 if(ok)ok=BitBlt(mem,0,0,a,b,dc,r.left+(w-a)/2,r.top+(h-b)/2,SRCCOPY);
 SelectObject(mem,orig);DeleteDC(mem);ReleaseDC(view,dc);for(int i=0;i<3;i++)if(vis[i])ShowWindow(layers[i],SW_SHOWNOACTIVATE);
 if(ok&&save){
 wchar_t name[32768]=L"NASVIdeo.png";OPENFILENAME o={sizeof(o)};o.hwndOwner=hw;o.lpstrFile=name;o.nMaxFile=32768;o.lpstrFilter=L"PNG\0*.png\0";o.lpstrDefExt=L"png";o.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR;
 if(!GetSaveFileName(&o)){DeleteObject(bm);return;}ok=SaveBitmap(bm,name);
 }else if(ok){ok=OpenClipboard(hw);if(ok){EmptyClipboard();ok=SetClipboardData(CF_BITMAP,bm)!=nullptr;if(ok)bm=nullptr;CloseClipboard();}}
 if(bm)DeleteObject(bm);Say(ok?Lbl(L"画像を保存しました",L"Frame captured"):Lbl(L"映像全体を表示してください",L"Show the entire video"));
}



struct Command{S id,ja,en,key;};vector<Command> commands={{L"play",L"再生・一時停止",L"Play / pause",L"Space"},
{L"open",L"開く",L"Open",L"O"},
{L"full",L"全画面",L"Full screen",L"F"},
{L"enterFull",L"全画面切替",L"Toggle full screen",L"Enter"},
{L"volumeUp",L"音量を上げる",L"Volume up",L"Up"},
{L"volumeDown",L"音量を下げる",L"Volume down",L"Down"},
{L"mute",L"消音",L"Mute",L"M"},
{L"back",L"コマ戻し",L"Previous frame",L"Shift+Left"},
{L"next",L"コマ送り",L"Next frame",L"Shift+Right"},
{L"minus10",L"10秒戻る",L"Back 10 seconds",L"Left"},
{L"plus10",L"10秒進む",L"Forward 10 seconds",L"Right"},
{L"pin",L"登録",L"Bookmark",L"B"},
{L"pins",L"ブックマーク一覧",L"Bookmarks",L"Ctrl+B"},
{L"audio",L"音声トラック",L"Audio tracks",L"A"},
{L"sub",L"字幕",L"Subtitles",L"S"},
{L"early",L"字幕を早く",L"Earlier subtitles",L"Ctrl+Left"},
{L"late",L"字幕を遅く",L"Later subtitles",L"Ctrl+Right"},
{L"mirror",L"左右反転",L"Mirror",L"H"},
{L"faster",L"速度を上げる",L"Faster",L"Ctrl+Up"},
{L"slower",L"速度を下げる",L"Slower",L"Ctrl+Down"},
{L"prevFile",L"フォルダー内の前へ",L"Previous in folder",L"Ctrl+PageUp"},
{L"nextFile",L"フォルダー内の次へ",L"Next in folder",L"Ctrl+PageDown"},
{L"loop",L"区間リピート",L"A–B loop",L"R"},
{L"prev",L"前の動画",L"Previous video",L"PageUp"},
{L"forward",L"次の動画",L"Next video",L"PageDown"},
{L"list",L"再生リスト",L"Playlist",L"P"},
{L"home",L"先頭へ",L"Restart",L"Home"},
{L"save",L"PNG保存",L"Save PNG",L"Ctrl+S"},
{L"copy",L"コピー",L"Copy",L"Ctrl+C"},
{L"privacy",L"履歴オフ切替",L"Toggle private mode",L"Ctrl+Shift+P"},
{L"tools",L"ツール",L"Tools",L"F4"}};

map<S,S> edits;
S Shortcut(Command c){return edits.count(c.id)?edits[c.id]:c.key;}
void MapKeys(){for(auto& s:lines)if(s.find(L"binding=")==0){auto i=s.find(L':');if(i!=S::npos)edits[s.substr(8,i-8)]=s.substr(i+1);}}
int Menu(vector<S> labels){
 if(labels.empty())return -1;
 HMENU m=CreatePopupMenu();int i=0;
 for(auto s:labels){UINT flags=MF_STRING;if(s.size()&&s[0]==L'✓'){s.erase(0,1);flags|=MF_CHECKED;}if(s.empty())flags=MF_SEPARATOR;
 AppendMenu(m,flags,++i,s.c_str());}
 POINT p;GetCursorPos(&p);RECT r;GetWindowRect(hw,&r);if(!PtInRect(&r,p))p={r.right-160,r.top+40};
 menuActive=true;int q=TrackPopupMenuEx(m,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,p.x,p.y,hw,nullptr);
 menuActive=false;DestroyMenu(m);ResetWatch();return q-1;
}
S ck(bool b){return b?L"✓":L"";}
void Bindings(){
 vector<S> v={Lbl(L"初期設定に戻す",L"Reset to defaults")};for(auto&c:commands)v.push_back((jp?c.ja:c.en)+L"\t"+Shortcut(c));
 int i=Menu(v);if(i<0)return;
 if(!i){edits.clear();lines.erase(remove_if(lines.begin(),lines.end(),[](S&s){return s.find(L"binding=")==0;}),lines.end());Save();return;}
 bindID=commands[i-1].id;binding=true;Say(Lbl(L"新しいキーを押してください　Esc で中止",L"Press a new key · Esc cancels"));KillTimer(hw,4);
}
void Key(int k,bool again){
 if(k==VK_ESCAPE){if(binding){binding=false;ShowWindow(note,SW_HIDE);}else if(full)Fullscreen();return;}
 if(k==VK_APPS){Switch(L"context");return;}
 if(k>=112&&k<=114){if(!again&&!binding)Switch(L"f"+to_wstring(k-111));return;}
 bool ctrl=GetKeyState(17)<0,shift=GetKeyState(16)<0;
 if(ctrl&&(k==187||k==107||k==189||k==109||k==48)){Scale(k==48?0:k==187||k==107?1.25:.8);return;}
 S key=k==VK_RETURN?L"Enter":k==32?L"Space":k==36?L"Home":k==37?L"Left":k==39?L"Right":k==38?L"Up":k==40?L"Down":k==33?L"PageUp":k==34?L"PageDown":k>=115&&k<=123?L"F"+to_wstring(k-111):((k>=65&&k<=90)||(k>=49&&k<=57))?S(1,k):L"";
 if(key.empty())return;
 key=S(ctrl?L"Ctrl+":L"")+(shift?L"Shift+":L"")+key;
 if(binding){
 binding=false;
 for(auto& c:commands)if(c.id!=bindID&&Shortcut(c)==key){Say(Lbl(L"登録済みのキーです",L"Already in use"));return;}
 edits[bindID]=key;S pre=L"binding="+bindID+L":";
 lines.erase(remove_if(lines.begin(),lines.end(),[&](S&s){return s.find(pre)==0;}),lines.end());lines.push_back(pre+key);Say(key);Save();return;}
 for(auto& c:commands)if(Shortcut(c)==key){if(!again||c.key.find(L"Left")!=S::npos||c.key.find(L"Right")!=S::npos||c.key==L"Up"||c.key==L"Down"||c.key==L"Ctrl+Up"||c.key==L"Ctrl+Down")Switch(c.key);return;}
}
void AudioTracks(){
 vector<S> v;vector<int> tags;
 if(internal){
 Track* first=vl.audio_get_track_description(vl.mp);for(auto t=first;t;t=t->next)if(t->id>=0){tags.push_back(t->id);v.push_back(ck(vl.audio_get_track(vl.mp)==t->id)+(t->name?decode(t->name):to_wstring(t->id)));}
 if(first)vl.track_description_list_release(first);
 }else{
 DWORD n=0;player->me->GetNumberOfStreams(&n);
 for(DWORD i=0;i<n;i++){PROPVARIANT p={};BOOL on=FALSE;
 if(SUCCEEDED(player->me->GetStreamAttribute(i,MF_MT_MAJOR_TYPE,&p))&&p.vt==VT_CLSID&&*p.puuid==MFMediaType_Audio){
 player->me->GetStreamSelection(i,&on);tags.push_back(i);v.push_back(ck(on)+Lbl(L"音声 ",L"Audio ")+to_wstring(tags.size()));}
 PropVariantClear(&p);}
 }
 if(v.empty()){Say(Lbl(L"音声トラックなし",L"No audio tracks"));return;}
 int i=Menu(v);if(i<0)return;
 if(internal)vl.audio_set_track(vl.mp,tags[i]);else{for(int t:tags)player->me->SetStreamSelection(t,t==tags[i]);player->me->ApplyStreamSelections();}Gain();
}
void SetMode(int mode){rotateOnly=false;if(mode>0)lastEco=mode;eco=mode;manual=true;automatic=false;
 if(ready)Begin(eco||gpu||prefer||rot||(syncMP4&&ext==L".mp4"),true);Header();}
void ShowStats(){stats=!stats;statsAt=0;if(!stats)ShowWindow(meter,SW_HIDE);else HUD(meter,L"CPU  —    fps  —",85,320,25);}
void AutoMenu(){
 if(WindowsOnly){
  int n=Menu({ck(watch)+Lbl(L"カクつき自動検知",L"Detect stutter"),ck(stats)+Lbl(L"統計表示",L"Statistics"),Lbl(L"対応形式と利用条件",L"Formats and terms")});
  if(n==0)watch=!watch;
  if(n==1)ShowStats();
  if(n==2)Switch(L"f1");
  return;
 }
 int n=Menu({ck(watch)+Lbl(L"カクつき自動検知",L"Detect stutter"),ck(optimize)+Lbl(L"再生方式の自動最適化",L"Automatic optimization"),ck(quality)+Lbl(L"画質維持を優先",L"Prefer quality"),ck(stats)+Lbl(L"判定結果を表示",L"Statistics"),Lbl(L"この動画の自動調整をリセット",L"Reset tuning")});
 if(n==0){watch=!watch;if(!watch)optimize=false;}if(n==1){optimize=!optimize;if(optimize)watch=true;}
 if(n==2)quality=!quality;if(n==3)ShowStats();if(n==4){Learn(false);manual=false;}
 if((n==4||!optimize)&&automatic&&ready){automatic=false;Begin(false,true);}
}
void Eco(){
 if(WindowsOnly){AutoMenu();return;}
 int n=Menu({ck(!eco)+Lbl(L"通常再生",L"Normal"),ck(eco==1)+Lbl(L"自動調整　5～15 fps",L"Adaptive 5–15 fps"),ck(eco==15)+Lbl(L"低負荷　15 fps",L"Light 15 fps"),ck(eco==10)+S(L"VDI　10 fps"),ck(eco==5)+Lbl(L"最小負荷　5 fps",L"Minimum 5 fps"),ck(gpu)+Lbl(L"GPUデコードを試す（内蔵）",L"GPU decoding (built-in)"),ck(stats)+Lbl(L"CPU・表示FPS\tF3",L"Statistics\tF3"),Lbl(L"カクつき検知・自動最適化　›",L"Stutter detection  ›")});
 int modes[]={0,1,15,10,5};if(n>=0&&n<5&&eco!=modes[n])SetMode(modes[n]);
 if(n==5){gpu=!gpu;SetMode(eco);}if(n==6)ShowStats();if(n==7)AutoMenu();
}
void Choices(vector<S> cmds){
 vector<S> v;
 for(auto key:cmds){
 S name=key;
 for(auto&c:commands)if(c.key==key){name=(jp?c.ja:c.en)+L"\t"+Shortcut(c);break;}
 if(key==L"options")name=Lbl(L"設定　›",L"Settings  ›");
 if(key==L"f2")name=Lbl(L"再生情報　›",L"Playback  ›");
 if(key==L"rate")name=Lbl(L"再生速度　",L"Speed  ")+RateText()+L"  ›";
 if(key==L"delay")name=Lbl(L"字幕のタイミング　",L"Subtitle timing  ")+to_wstring(delayMs)+L" ms  ›";
 if(key==L"reset")name=Lbl(L"向きを戻す",L"Reset orientation");
 if(key==L"binding")name=Lbl(L"ショートカットの変更　›",L"Shortcuts  ›");
 if(key==L"Ctrl+plus")name=Lbl(L"拡大",L"Zoom in");
 if(key==L"Ctrl+minus")name=Lbl(L"縮小",L"Zoom out");
 if(key==L"Ctrl+0")name=Lbl(L"倍率を戻す",L"Reset zoom");
 if((key==L"H"&&mirror)||(key==L"Ctrl+Shift+P"&&privacy)||(key==L"F"&&full)||(key==L"R"&&loopA>=0))name=ck(true)+name;
 v.push_back(name);}
 int n=Menu(v);if(n>=0)Switch(cmds[n]);
}
void Options(){
 bool top=GetWindowLongPtr(hw,GWL_EXSTYLE)&WS_EX_TOPMOST;
 int i=Menu({ck(cap==320)+L"320 px",ck(cap==480)+L"480 px",ck(cap==640)+L"640 px",ck(!cap)+Lbl(L"ウィンドウに合わせる",L"Fit window"),L"",Lbl(L"対応形式　F1",L"Supported formats  F1"),ck(top)+Lbl(L"常に手前に表示",L"Always on top"),loopA<0?Lbl(L"区間指定 A",L"Mark A"):loopB<0?Lbl(L"区間指定 B",L"Mark B"):Lbl(L"区間リピート解除",L"Clear loop"),ck(wheel)+Lbl(L"ホイールでコマ移動",L"Wheel frame step"),ck(resume)+Lbl(L"続きから再生",L"Resume playback"),L"",Lbl(L"再生情報　›",L"Playback  ›"),Lbl(L"製品情報・利用条件\tF1",L"About & terms\tF1")});
 int caps[]={320,480,640,0};if(i>=0&&i<4){cap=caps[i];Layout();}
 if(i==5)Switch(L"f1");if(i==6)SetWindowPos(hw,top?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE);
 if(i==7&&ready)Mark();if(i==8)wheel=!wheel;
 if(i==9){if(resume&&MessageBox(hw,Lbl(L"再生位置を消去してオフにしますか？",L"Clear saved playback positions?").c_str(),L"NASVIdeo",MB_YESNO)!=IDYES)return;
 resume=!resume;if(!resume)lines.erase(remove_if(lines.begin(),lines.end(),[](S&s){return s.find(L"position=")==0||s.find(L"winner=")==0;}),lines.end());}
 if(i==11)AutoMenu();if(i==12)Switch(L"f1");
}
void Switch(S k){
 if(WindowsOnly&&(k==L"F5"||k==L"T"||k==L"E")){Say(Lbl(L"この版はWindows再生専用です",L"Windows playback only"));return;}
 if(k==L"fallback"){Failed();return;}
 if(k==L"f1"){S msg=loadText(baseDir+(jp?L"Terms-ja.txt":L"Terms-en.txt"));MessageBox(hw,msg.c_str(),L"NASVIdeo 0.3.0 Open Beta 1",MB_OK);return;}
 if(k==L"O"){Pick(false);return;}
 if(k==L"F4"){Choices({L"B",L"Ctrl+B",L"A",L"delay",L"",L"H",L"reset",L"rate",L"",L"Ctrl+PageUp",L"Ctrl+PageDown",L"binding",L"Ctrl+Shift+P"});return;}
 if(k==L"context"){Choices({L"O",L"Space",L"Home",L"Ctrl+plus",L"Ctrl+minus",L"Ctrl+0",L"Ctrl+C",L"Ctrl+S",L"R",L"S",L"rate",L"P",L"options",L"F",L"f2",L"F4"});return;}
 if(k==L"f2"){Eco();return;}if(k==L"f3"){ShowStats();return;}if(k==L"options"){Options();return;}if(k==L"binding"){Bindings();return;}
 if(k==L"Ctrl+Shift+P"){privacy=!privacy;if(!path.empty())Prepare(path);Header();Redraw();Save();Say(privacy?Lbl(L"履歴オフ",L"Private"):Lbl(L"履歴オン",L"History on"));return;}
 if(k==L"E"){SetMode(eco?0:lastEco);return;}
 if(k==L"F"||k==L"Enter"){Fullscreen();return;}
 if(k==L"Up"||k==L"Down"){
 vol=clamp(vol+(k==L"Up"?5:-5),0,100);muted=false;Gain();Redraw();
 Say(Lbl(L"音量  ",L"Volume  ")+to_wstring(vol)+L"%");return;}
 if(k==L"P"){vector<S> v;for(int j=0;j<files.size();j++)v.push_back(ck(j==idx)+PathFindFileName(files[j].c_str()));if(v.empty()){Pick(false);return;}int n=Menu(v);if(n>=0&&n!=idx)LoadIndex(n);return;}
 if(k==L"PageUp"||k==L"PageDown"||k==L"Ctrl+PageUp"||k==L"Ctrl+PageDown"){Next(k.find(L"Up")!=S::npos?-1:1,k[0]=='C');return;}
 if(!ready){
  if(changing||player){
   if(k==L"Space")backPaused=!backPaused;
   if(k==L"Home"){backPos=0;loopA=loopB=-1;}
  }else if(k==L"Space"&&(path.empty()||!errorTitle.empty()))Pick(false);
  return;
 }
 if(k==L"Space")Toggle();else if(k==L"M"){muted=!muted;Gain();Redraw();}
 else if(k==L"Left"||k==L"Right")Seek((GetTickCount64()-seekAt<450?seekPos:Current())+(k==L"Left"?-10:10));
 else if(k==L"Shift+Left"||k==L"Shift+Right")Step(k==L"Shift+Left"?-1:1);
 else if(k==L"Home"){loopA=loopB=-1;Interval();Seek(0);}
 else if(k==L"Ctrl+plus"||k==L"Ctrl+minus"||k==L"Ctrl+0")Scale(k==L"Ctrl+plus"?1.25:k==L"Ctrl+minus"?.8:0);
 else if(k==L"B")Pin();else if(k==L"R")Mark();
 else if(k==L"Ctrl+B"){
 auto marks=Pins();vector<S> v={Lbl(L"現在位置を登録",L"Add bookmark"),Lbl(L"削除する項目を選択",L"Delete bookmark")};for(auto t:marks)v.push_back(Clock(t*.001)+L"  ·  "+to_wstring(t%1000)+L" ms");
 int i=Menu(v);if(i==0)Pin();else if(i>=2)Seek(.001*marks[i-2]);else if(i==1&&marks.size()){v.erase(v.begin(),v.begin()+2);i=Menu(v);if(i>=0){S s=L"pin="+token+to_wstring(marks[i]);lines.erase(remove(lines.begin(),lines.end(),s),lines.end());Redraw();Save();}}
 }
 else if(k==L"S"){if(cues.empty())Pick(true);else Subtitle(L"");}
 else if(k==L"Ctrl+Left"||k==L"Ctrl+Right"||k==L"delay"){
 int t=k==L"Ctrl+Left"?-100:100;if(k==L"delay"){int i=Menu({L"−1 s",L"−100 ms",L"0",L"+100 ms",L"+1 s"});if(i<0)return;int offsets[]={-1000,-100,-delayMs,100,1000};t=offsets[i];}
 delayMs=clamp(delayMs+t,-60000,60000);Say(to_wstring(delayMs)+L" ms");SubText();}
 else if(k==L"A")AudioTracks();
 else if(k==L"rate"){int i=Menu({L"+0.1×",L"−0.1×",L"0.5×",L"0.75×",L"1×",L"1.25×",L"1.5×",L"2×"});double r[]={rate+.1,rate-.1,.5,.75,1,1.25,1.5,2};if(i>=0)Speed(r[i]);}
 else if(k==L"Ctrl+Up"||k==L"Ctrl+Down")Speed(rate+(k==L"Ctrl+Up"?.1:-.1));
 else if(k==L"Ctrl+C"||k==L"Ctrl+S")Capture(k==L"Ctrl+S");
 else if(k==L"T"||k==L"H"||k==L"reset"){
 if(k==L"reset"){mirror=false;rot=0;}else if(k==L"T")rot=(rot+1)%4;else mirror=!mirror;
 if(WindowsOnly){if(frames)Begin(false,true);else if(FAILED(player->me->EnableHorizontalMirrorMode(mirror))){mirror=!mirror;Say(Lbl(L"左右反転に非対応です",L"Mirror unsupported"));}return;}
 if(!internal&&(rot||frames||FAILED(player->me->EnableHorizontalMirrorMode(mirror)))){rotateOnly=rot!=0;Begin(true,true);}
 else if(rotateOnly&&internal&&!rot){rotateOnly=false;Begin(false,true);}
 else Layout();}
 else if(k==L"F5"){if(eco||gpu||prefer||ext!=L".mp4"){Say(Lbl(L"通常設定でMP4を開いてください",L"Open an MP4 in normal mode"));return;}
 rotateOnly=false;manual=true;automatic=false;Learn(false);syncMP4=!internal;if(!syncMP4)rot=0;Begin(syncMP4,true);}
}













 static void Mouse(int x,int y,bool down){
 if(!down&&drag==0)return;
 if(down&&!full&&y<41){
 if(x>width-47)done=true;
 else if(x>width-89)ShowWindow(hw,IsZoomed(hw)?9:3);
 else if(x>width-131)ShowWindow(hw,6);
 else if(x>width-239)Switch(L"f2");
 else if(x>width-324)Switch(L"F4");
 return;}
 if(!ready){if(down&&(path.empty()||!errorTitle.empty()))Pick(false);return;}
 if(!down&&drag==3){px-=(x-anchorX)/double(width)/zoom;py-=(y-anchorY)/double(height)/zoom;anchorX=x;anchorY=y;Layout();return;}
 if(down&&zoom>1&&y<height-(full&&!bar?0:126)){drag=3;anchorX=x;anchorY=y;SetCapture(hw);return;}
 if(full&&!bar)return;
 int cy=height-55;
 if(down&&abs(y-height+97)<13&&x>=25&&x<=width-150)drag=1;
 if(down&&abs(y-cy)<20&&x>=150&&x<=234)drag=2;
 if(drag!=0){
 if(down)SetCapture(hw);
 if(drag==1){
  // Coalesce drag previews; always apply the last position on release.
  if(down||GetTickCount64()-seekAt>=45)Seek((x-37)*lengthSec/(width-201));
  else{pos=clamp((x-37)*lengthSec/(width-201),0.,lengthSec);Redraw();}
 }
 else{vol=max(0,min(100,(x-155)*100/72));muted=false;Gain();Redraw();}
 return;}
 if(abs(y-cy)>24)return;
 int dx=x-width/2;
 if(x<72)Switch(L"O");else if(x<112)Switch(L"P");else if(x<149){muted=!muted;Gain();Redraw();}
 else if(abs(dx)<=28)Toggle();
 else if(abs(dx)<=75)Switch(dx<0?L"Shift+Left":L"Shift+Right");
 else if(abs(dx)<=119)Switch(dx<0?L"PageUp":L"PageDown");
 else if(x>width-72)Switch(L"F");else if(x>width-108)Switch(L"options");else if(x>width-145)Switch(L"S");else if(x>width-182){repeat=!repeat;Redraw();}
 else if(x>width-225)Switch(L"rate");else if(x>width-263)Switch(L"Ctrl+S");
 }

void Box(HDC d,int x,int y,int w,int h,int col,int radius=0){
 RECT r={x,y,x+w,y+h};SetDCBrushColor(d,col);
 if(radius)RoundRect(d,x,y,x+w,y+h,radius,radius);
 else FillRect(d,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void Text(HDC d,S text,int x,int y,int w,HFONT f,int color=0xf2e6e0){
 SelectObject(d,f);SetTextColor(d,color);RECT r={x-w/2,y-16,x+w/2,y+16};
 DrawText(d,text.c_str(),-1,&r,0x8825);
}
S Clock(double t){wchar_t s[32];swprintf(s,32,L"%02d:%02d",int(t)/60,int(t)%60);return s;}
HFONT caption,winGlyph,brandFont,clockFont,smallClock; HICON emblem;
void Paint(HWND h){
 PAINTSTRUCT ps;HDC d=BeginPaint(h,&ps);SetBkMode(d,TRANSPARENT);SelectObject(d,GetStockObject(NULL_PEN));SelectObject(d,GetStockObject(DC_BRUSH));

 int W=width,H=height,c=W/2,y=H-55,z=H-97;
 if(!IsWindowVisible(view)){Box(d,0,0,width,height,0x1b110e);DrawIconEx(d,c-32,H/2-120,emblem,64,64,0,nullptr,DI_NORMAL);if(!errorTitle.empty()){
  Text(d,errorTitle,c,H/2-25,W-36,large);
  Text(d,errorHint,c,H/2+6,W-32,normal,0xe3cbbb);
  Text(d,Lbl(L"クリックで別の動画を開く　・　F1 で対応形式を確認",L"Click to open another video  ·  F1 for supported formats"),c,H/2+34,W-30,normal,0xff8fb4);
 }else{Text(d,Lbl(L"動画を開く",L"Open video"),width/2,height/2-25,480,large);Text(d,Lbl(L"クリックまたはドラッグ＆ドロップ",L"Click or drop a file here"),width/2,height/2+6,480,normal,0xbba99e);}}
 if(!full&&ps.rcPaint.top<41){Box(d,0,0,W,41,0x281c16);DrawIconEx(d,17,8,captionIcon?captionIcon:icon,24,24,0,nullptr,3);
 Text(d,L"NASVIdeo",96,20,106,brandFont);
 Text(d,title,c-78,20,W-510,normal,0xe3cbbb);
 Text(d,privacy?Lbl(L"履歴オフ",L"Private"):Lbl(L"ツール  F4",L"Tools  F4"),W-280,20,78,normal);
 Box(d,W-233,6,98,29,eco?0x793f51:0x40312a,14);Text(d,eco?(eco==1?Lbl(L"自動",L"Auto"):to_wstring(eco)+L" fps"):Lbl(L"再生情報  F2",L"Playback  F2"),W-184,20,94,normal);
 Text(d,L"\uE921",W-110,20,40,winGlyph);Text(d,IsZoomed(h)?L"\uE923":L"\uE922",W-68,20,40,winGlyph);Text(d,L"\uE8BB",W-26,20,40,winGlyph);
 }if(!full||bar){Box(d,0,H-126,W,126,0x1b110e);Box(d,14,H-118,W-28,104,0x49372f,28);Box(d,15,H-117,W-30,102,0x30221c,27);
 int accent=0xff8fb4;
 int progress=lengthSec>0?(int)min(double(W-201),(W-201)*pos/lengthSec):0;
 Box(d,37,z-2,W-201,4,0x796557);Box(d,37,z-2,progress,4,accent);Box(d,31+progress,z-6,13,13,accent,13);
 S timeLabel=Clock(pos)+L" / "+Clock(lengthSec);if(timeLabel.size()>15)timeLabel=Clock(pos)+L"/"+Clock(lengthSec);Text(d,timeLabel,W-88,z,124,timeLabel.size()>13?smallClock:clockFont,0xe7d9ce);
 Text(d,L"\uE8E5",52,y,36,glyph);Text(d,L"\uE8FD",91,y,36,glyph);Text(d,muted||vol==0?L"\uE74F":L"\uE767",130,y,36,glyph);
 Box(d,155,y-2,72,4,0x796557);Box(d,155,y-2,vol*72/100,4,accent);Box(d,150+vol*72/100,y-5,11,11,accent,11);
 Text(d,L"\uE892",c-96,y,36,glyph);Text(d,L"◀",c-54,y,32,caption);
 Box(d,c-24,y-24,49,49,0xeb497e,49);if(paused||!ready||ended){
 POINT tri[]={{c-6,y-11},{c+11,y},{c-6,y+11}};SetDCBrushColor(d,0xffffff);Polygon(d,tri,3);
 }else{Box(d,c-7,y-9,5,18,0xffffff,3);Box(d,c+2,y-9,5,18,0xffffff,3);}
 Text(d,L"▶",c+54,y,32,caption);Text(d,L"\uE893",c+96,y,36,glyph);
 Text(d,L"\uE722",W-242,y,34,glyph);Text(d,RateText(),W-203,y,46,normal);Text(d,L"\uE8EE",W-163,y,36,glyph,repeat?accent:0xe3cbbb);Text(d,L"\uE7F0",W-126,y,36,glyph);
 Text(d,L"\uE713",W-89,y,36,glyph);Text(d,L"\uE740",W-52,y,36,glyph);

 if(lengthSec>0){auto mark=[&](double v,int col){if(v>=0)Box(d,36+int(clamp(v/lengthSec,0.,1.)*(W-201)),z-8,3,17,col);};for(auto m:Pins())mark(m*.001,0xc0ba9b);mark(loopA,0xb9e379);mark(loopB,0x75acff);}
 }EndPaint(h,&ps);
}
LRESULT CALLBACK LabelProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCHITTEST)return HTTRANSPARENT;
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);FillRect(dc,&r,shade);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,0xffffff);SelectObject(dc,h==subtitle?subFont:normal);
 wchar_t buf[2048];GetWindowText(h,buf,2048);r.left+=5;r.right-=5;DrawText(dc,buf,-1,&r,DT_CENTER|DT_NOPREFIX|(h==subtitle?DT_WORDBREAK:DT_VCENTER|DT_SINGLELINE));EndPaint(h,&ps);return 0;}
 return DefWindowProc(h,m,w,l);}

constexpr wchar_t instanceKey[]=L"Local\\NASVIdeo.Single.3A5F4C91";
constexpr DWORD openTag=0x3A5F4C91;
vector<vector<S>> pendingOpen;

// 0 owns the mutex, 1 forwarded, -1 failed. A closing owner may hand off.
int ClaimPlayer(HANDLE lock){
 if(!lock)return -1;
 S data;
 for(const auto& path:files){
  wchar_t full[32768];
  DWORD len=GetFullPathNameW(path.c_str(),32768,full,nullptr);
  data+=len&&len<32768&&PathIsRelativeW(path.c_str())&&!PathIsURLW(path.c_str())?S(full):path;
  data.push_back(0);
 }
 for(int i=0;i<200;i++){
  DWORD wait=WaitForSingleObject(lock,i?25:0);
  if(wait==WAIT_OBJECT_0||wait==WAIT_ABANDONED)return 0;
  if(wait!=WAIT_TIMEOUT)return -1;
  HWND target=nullptr;
  while((target=FindWindowExW(nullptr,target,L"NASVIdeo.Direct",nullptr))){
   if(!GetPropW(target,instanceKey))continue;
   DWORD pid=0;GetWindowThreadProcessId(target,&pid);
   if(pid)AllowSetForegroundWindow(pid);
   COPYDATASTRUCT cd={openTag,DWORD(data.size()*sizeof(wchar_t)),data.data()};
   DWORD_PTR result=0;
   if(!SendMessageTimeoutW(target,WM_COPYDATA,0,(LPARAM)&cd,SMTO_ABORTIFHUNG|SMTO_BLOCK,3000,&result))return -1;
   if(result)return 1;
   break;
  }
 }
 return -1;
}
LRESULT CALLBACK Handle(HWND h,UINT msg,WPARAM w,LPARAM l){
 int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
 switch(msg){
 case WM_COPYDATA:{
  auto cd=(const COPYDATASTRUCT*)l;
  if(done||!cd||cd->dwData!=openTag||cd->cbData>262144||cd->cbData%sizeof(wchar_t)||
     (cd->cbData&&!cd->lpData)||pendingOpen.size()>=64)return FALSE;
  vector<S> paths;
  auto p=(const wchar_t*)cd->lpData;
  size_t count=cd->cbData/sizeof(wchar_t);
  for(size_t a=0;a<count;){
   size_t b=a;while(b<count&&p[b])++b;
   if(b==count||b==a||b-a>=32768)return FALSE;
   paths.emplace_back(p+a,b-a);a=b+1;
  }
  pendingOpen.push_back(std::move(paths));
  if(!PostMessageW(h,WM_APP+20,0,0)){pendingOpen.pop_back();return FALSE;}
  return TRUE;}
 case WM_APP+20:{
  if(done||pendingOpen.empty())return 0;
  auto paths=std::move(pendingOpen.front());pendingOpen.erase(pendingOpen.begin());
  if(IsIconic(h))ShowWindow(h,SW_RESTORE);
  SetForegroundWindow(h);
  if(!paths.empty())Queue(std::move(paths));
  return 0;}
 case WM_APP+21:
  // Ignore notifications from a previous video or a completed seek.
  if(w==generation&&ready&&!paused&&!changing&&!drag&&player&&
     !player->me->IsSeeking()&&player->me->IsEnded())Monitor();
  return 0;
 case WM_APP+1:if(player&&w==generation)Failed();return 0;
 case WM_APP+13:
 if(internal&&vl.mp&&!paused&&vl.Retry(unsigned(l))){
  quiet=GetTickCount64()+1300;SetTimer(hw,2,55,nullptr);Gain();
 }
 return 0;
 case WM_APP+12:
 if(internal&&vl.mp&&vl.Finish(unsigned(l))){
  if(w&&paused){vl.media_player_set_pause(vl.mp,1);InvalidateRect(view,nullptr,false);int delta=vl.Pending();for(int i=0;i<abs(delta);i++)Step(delta<0?-1:1);}
  if(!w&&!paused){quiet=0;KillTimer(hw,2);Gain();}
 }
 return 0;
 case WM_APP+2:vl.waiting=false;if(internal&&vl.mp&&!IsIconic(hw)){InvalidateRect(view,nullptr,false);UpdateWindow(view);rendered++;}return 0;
 case WM_CTLCOLORSTATIC:if((HWND)l!=view){SetBkColor((HDC)w,0x3c201b);SetTextColor((HDC)w,0xffffff);return (LRESULT)shade;}break;
 case WM_NCCALCSIZE:return 0;
 case WM_NCHITTEST:{
 RECT bounds;GetWindowRect(h,&bounds);x-=bounds.left;y-=bounds.top;
 if(full)return HTCLIENT;
 if(!IsZoomed(h)){
 int edge=x<6?1:x>=width-6?2:0;
 if(y<6)return 12+edge;if(y>=height-6)return 15+edge;if(edge)return 9+edge;
 }
 return y<41&&x<width-324?2:1;}
 case WM_GETMINMAXINFO:{
 auto mi=(MINMAXINFO*)l;mi->ptMinTrackSize={790,340};
 MONITORINFO info={sizeof(info)};if(GetMonitorInfo(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&info)){
 auto r=info.rcWork;mi->ptMaxSize={r.right-r.left,r.bottom-r.top};mi->ptMaxPosition={r.left-info.rcMonitor.left,r.top-info.rcMonitor.top};}return 0;}
 case WM_MOVE:Place(note);Place(meter);Place(subtitle);return 0;
 case WM_SIZE:if(w!=1&&x>0&&y>0){width=x;height=y;
 if(view)Layout();
 InvalidateRect(h,nullptr,false);}return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:Paint(h);return 0;
 case WM_CLOSE:done=true;PostMessage(hw,WM_NULL,0,0);return 0;
 case WM_KEYDOWN:Key(w,l&0x40000000);return 0;
 case WM_LBUTTONDOWN:Mouse(x,y,true);return 0;
 case WM_MOUSEMOVE:if(full){if(!bar&&y>=height-95){bar=true;Layout();}SetTimer(hw,3,1800,nullptr);}Mouse(x,y,false);return 0;
 case WM_LBUTTONUP:case WM_CAPTURECHANGED:
 if(drag){
  int kind=drag;drag=0;
  if(GetCapture()==h)ReleaseCapture();
  if(kind==1&&ready){
   double target=msg==WM_LBUTTONUP?clamp((x-37)*lengthSec/(width-201),0.,max(0.,lengthSec-.001)):pos;
   if(abs(target-seekPos)>.0001)Seek(target);
  }
 }
 return 0;
 case WM_LBUTTONDBLCLK:if(ready&&(full||y>40)&&y<height-(full&&!bar?0:126))Switch(L"F");else Mouse(x,y,true);return 0;
 case WM_RBUTTONUP:Switch(L"context");return 0;
 case WM_MOUSEWHEEL:
 if(GetKeyState(17)<0){POINT pt={x,y};ScreenToClient(hw,&pt);Scale(GET_WHEEL_DELTA_WPARAM(w)>0?1.25:.8,pt.x,pt.y);}else if(wheel)Step(GET_WHEEL_DELTA_WPARAM(w)>0?1:-1);
 else{vol=clamp(vol+(GET_WHEEL_DELTA_WPARAM(w)>0?5:-5),0,100);muted=false;Gain();Redraw();}
 return 0;
 case WM_DROPFILES:{
 HDROP hd=(HDROP)w;UINT n=DragQueryFile(hd,-1,nullptr,0);
 for(UINT i=0;i<n;i++){wchar_t s[32768];if(DragQueryFile(hd,i,s,32768))drop.push_back(s);}
 DragFinish(hd);Queue(drop);drop.clear();return 0;}
 case WM_TIMER:
 if(w==9&&ready&&player&&frames&&!paused&&!done&&!drag&&!IsIconic(hw)&&!player->me->IsSeeking()){
 double t=player->me->GetCurrentTime();
 if(isfinite(t)&&t>=0){
 if(!frames->Show(t+.003))PostMessage(hw,WM_APP+1,generation,0);
 else frames->Schedule(player->me->GetCurrentTime()+.003);
 }
 return 0;
 }
 if(done)return 0;
 if(w==11){
  KillTimer(hw,11);
  if(internal&&vl.mp&&paused&&ready&&!drag&&frameIndex>=0)vl.PrepareResume(pos,false);
 }
 if(w==6){KillTimer(hw,6);if(internal&&paused&&ready&&!drag){preview.visible=preview.Read(pos);InvalidateRect(view,nullptr,false);}}
 if(w==7)preview.Free();
 if(w==4){ShowWindow(note,SW_HIDE);KillTimer(hw,4);}
 if(w==3&&full&&!drag&&!menuActive){bar=false;Layout();KillTimer(hw,3);}
 if(w==1)Monitor();
 if(w==2&&drag==0&&GetTickCount64()>=quiet&&(!player||!player->me->IsSeeking()||GetTickCount64()-seekAt>550)){KillTimer(hw,2);quiet=0;Gain();}
 return 0;
 }
 return DefWindowProc(h,msg,w,l);
}
HFONT Font(int size,LPCWSTR name,int weight=400){return CreateFont(-size,0,0,0,weight,0,0,0,1,0,0,5,0,name);}
bool Run(HINSTANCE inst){
 icon=LoadIcon(inst,MAKEINTRESOURCE(1));WNDCLASS wc={};wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS;wc.lpfnWndProc=Handle;wc.hInstance=inst;wc.hIcon=icon;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"NASVIdeo.Direct";
 if(!RegisterClass(&wc))return false;
 brandFont=Font(19,L"Segoe UI Semibold",600);clockFont=Font(17,L"Consolas");smallClock=Font(14,L"Consolas");normal=Font(15,L"Yu Gothic UI");large=Font(19,L"Yu Gothic UI",600);caption=Font(16,L"Segoe UI",600);
 wchar_t fontPath[MAX_PATH];GetWindowsDirectory(fontPath,MAX_PATH);auto icons=PathFileExistsW((S(fontPath)+L"\\Fonts\\SegoeIcons.ttf").c_str())?L"Segoe Fluent Icons":L"Segoe MDL2 Assets";
 glyph=Font(20,icons);winGlyph=Font(14,icons);
 emblem=(HICON)LoadImageW(inst,MAKEINTRESOURCE(1),IMAGE_ICON,64,64,0);
 captionIcon=(HICON)LoadImageW(inst,MAKEINTRESOURCE(1),IMAGE_ICON,24,24,0);
 hw=CreateWindowEx(WS_EX_ACCEPTFILES,wc.lpszClassName,(title+L"  —  NASVIdeo").c_str(),0x02cf0000,(GetSystemMetrics(0)-width)/2,(GetSystemMetrics(1)-height)/2,width,height,nullptr,nullptr,inst,nullptr);
 if(!hw)return false;
 HICON small=(HICON)LoadImageW(inst,MAKEINTRESOURCE(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);
 if(small)SendMessageW(hw,WM_SETICON,ICON_SMALL,(LPARAM)small);
 SendMessageW(hw,WM_SETICON,ICON_BIG,(LPARAM)icon);
 view=CreateWindowEx(0,L"STATIC",L"",0x48000004,0,41,width,height-167,hw,nullptr,inst,nullptr);
 if(!view)return false;

 SetWindowSubclass(view,VideoProc,1,0);shade=CreateSolidBrush(0x3c201b);subFont=Font(20,L"Yu Gothic UI",600);
 wc.lpfnWndProc=LabelProc;wc.lpszClassName=L"NASVIdeo.HUD";RegisterClass(&wc);auto layer=[&](HFONT f){auto h=CreateWindowEx(WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_LAYERED,L"NASVIdeo.HUD",L"",WS_POPUP|WS_DISABLED,0,0,100,30,hw,nullptr,inst,nullptr);SetLayeredWindowAttributes(h,0,238,LWA_ALPHA);return h;};
 note=layer(normal);meter=layer(normal);subtitle=layer(subFont);
 windowOK=true;ShowWindow(hw,SW_SHOW);MapKeys();
 if(!files.empty())Queue(files);else SetWindowText(hw,L"NASVIdeo");
 SetPropW(hw,instanceKey,(HANDLE)1);
 MSG m;
 while(!done){
 if(frames&&frames->wake&&!paused&&ready&&!IsIconic(hw)&&!drag){
 DWORD ev=MsgWaitForMultipleObjectsEx(1,&frames->wake,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 if(ev==WAIT_OBJECT_0){SendMessage(hw,WM_TIMER,9,0);continue;}
 if(ev!=WAIT_FAILED){if(!PeekMessage(&m,nullptr,0,0,PM_REMOVE))continue;if(m.message==WM_QUIT)break;DispatchMessage(&m);continue;}
 }
 if(GetMessage(&m,nullptr,0,0)<=0)break;DispatchMessage(&m);
 }
 RemovePropW(hw,instanceKey);pos=Current();Save();CloseEngine();DestroyWindow(hw);
 if(small)DestroyIcon(small);
 if(captionIcon)DestroyIcon(captionIcon);
 if(emblem)DestroyIcon(emblem);
 for(auto f:{normal,large,glyph,subFont,caption,winGlyph,brandFont,clockFont,smallClock})DeleteObject(f);DeleteObject(shade);
 return true;
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 SetProcessDPIAware();int n;auto v=CommandLineToArgvW(GetCommandLine(),&n);
 jp=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_JAPANESE;
 for(int i=1;i<n;i++){if(i==1&&(S(v[i])==L"--en"||S(v[i])==L"--ja"))jp=S(v[i])==L"--ja";else files.emplace_back(v[i]);}LocalFree(v);
 wchar_t file[32768];GetModuleFileName(nullptr,file,32768);baseDir=S(file).substr(0,S(file).find_last_of(L"\\/")+1);
 HANDLE lock=CreateMutexW(nullptr,FALSE,instanceKey);
 int claim=ClaimPlayer(lock);
 if(claim){if(lock)CloseHandle(lock);return claim<0?1:0;}
 InitPrefs();
 if(WindowsOnly){eco=0;gpu=prefer=syncMP4=optimize=false;}
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 bool ok=Run(inst);CoUninitialize();ReleaseMutex(lock);CloseHandle(lock);return ok?0:1;
}







