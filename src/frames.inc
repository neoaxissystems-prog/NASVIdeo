#include <wrl/client.h>
#include <d3d11.h>
#include <d3d10.h>
#include <mfreadwrite.h>
using Microsoft::WRL::ComPtr;
// The media engine drives audio and the master clock. Keep just the current
// and next decoded samples outside the hardware decoder's own pool.
struct DirectFrames{
 ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> dc;
 ComPtr<ID3D11VideoDevice> vd;ComPtr<ID3D11VideoContext> vc;
 ComPtr<IMFSourceReader> rd;ComPtr<IDXGISwapChain> chain;
 ComPtr<ID3D11VideoProcessorEnumerator> en;ComPtr<ID3D11VideoProcessor> vp;
 ComPtr<ID3D11VideoProcessorOutputView> out;
 ComPtr<IMFSample> current,pending;
 UINT w=0,h=0,ow=0,oh=0;double freq=30,shown=-1,due=-1;
 // One wake-up per presentation, with a normal window timer for modal loops.
 HANDLE wake=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
 ~DirectFrames(){if(wake)CloseHandle(wake);}
 void Schedule(double t){
 if(!wake)return;
 double delay=pending?(due-t)/rate:.03;
 LARGE_INTEGER interval;interval.QuadPart=-llround(clamp(delay,.002,.08)*10000000.);
 SetWaitableTimer(wake,&interval,0,nullptr,nullptr,FALSE);
 }
 DWORD count=0,lost=0;bool eof=false;
 static constexpr DWORD video=MF_SOURCE_READER_FIRST_VIDEO_STREAM;
 HRESULT sourceStatus=S_OK;
 bool Open(HMODULE lib,decltype(&MFCreateAttributes) attrs){
 static auto rw=LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 static auto dx=LoadLibraryExW(L"d3d11.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!rw||!dx)return false;
 auto create=(decltype(&D3D11CreateDevice))GetProcAddress(dx,"D3D11CreateDevice");
 auto make=(decltype(&MFCreateDXGIDeviceManager))GetProcAddress(lib,"MFCreateDXGIDeviceManager");
 auto reader=(decltype(&MFCreateSourceReaderFromURL))GetProcAddress(rw,"MFCreateSourceReaderFromURL");
 auto type=(decltype(&MFCreateMediaType))GetProcAddress(lib,"MFCreateMediaType");
 if(!create||!make||!reader||!type)return false;
#define OK24(x) if(FAILED(x))return false
 OK24(create(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_PREVENT_INTERNAL_THREADING_OPTIMIZATIONS|D3D11_CREATE_DEVICE_VIDEO_SUPPORT|D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&dc));
 ComPtr<ID3D10Multithread> mt;OK24(dev.As(&mt));mt->SetMultithreadProtected(TRUE);
 OK24(dev.As(&vd));OK24(dc.As(&vc));
 ComPtr<IMFDXGIDeviceManager> mgr;UINT token;OK24(make(&token,&mgr));OK24(mgr->ResetDevice(dev.Get(),token));
 ComPtr<IMFAttributes> a;OK24(attrs(&a,3));OK24(a->SetUnknown(MF_SOURCE_READER_D3D_MANAGER,mgr.Get()));
 OK24(a->SetUINT32(MF_LOW_LATENCY,TRUE));
 sourceStatus=reader(path.c_str(),a.Get(),&rd);
 if(FAILED(sourceStatus))return false;
 ComPtr<IMFMediaType> mtv,au,req;GUID sub;UINT64 n;
 OK24(rd->GetNativeMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,0,&au));
 OK24(rd->GetNativeMediaType(video,0,&mtv));OK24(mtv->GetGUID(MF_MT_SUBTYPE,&sub));if(sub!=MFVideoFormat_H264)return false;
 UINT32 mode=0;if(SUCCEEDED(mtv->GetUINT32(MF_MT_INTERLACE_MODE,&mode))&&mode>=3&&mode<=6)return false;
 if(SUCCEEDED(mtv->GetUINT32(MF_MT_VIDEO_ROTATION,&mode))&&mode)return false;
 if(SUCCEEDED(mtv->GetUINT64(MF_MT_PIXEL_ASPECT_RATIO,&n))&&UINT(n)!=UINT(n>>32))return false;
 OK24(mtv->GetUINT64(MF_MT_FRAME_SIZE,&n));w=n>>32;h=UINT(n);if(!w||!h||w>3840||h>2160)return false;
 OK24(mtv->GetUINT64(MF_MT_FRAME_RATE,&n));freq=double(n>>32)/UINT(n);if(!(freq>=1&&freq<=60))return false;
 OK24(rd->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));OK24(rd->SetStreamSelection(video,TRUE));
 OK24(type(&req));req->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);req->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12);OK24(rd->SetCurrentMediaType(video,nullptr,req.Get()));
 return Show(0,true);
 }
 bool Draw(){
 if(!current)return false;
 RECT r;GetClientRect(view,&r);if(!r.right||!r.bottom)return true;
 ComPtr<IMFMediaBuffer> mb;ComPtr<IMFDXGIBuffer> buf;ComPtr<ID3D11Texture2D> tex;UINT slice;
 OK24(current->GetBufferByIndex(0,&mb));OK24(mb.As(&buf));OK24(buf->GetResource(IID_PPV_ARGS(&tex)));OK24(buf->GetSubresourceIndex(&slice));
 if(ow!=r.right||oh!=r.bottom||!out){
 out.Reset();vp.Reset();en.Reset();ow=r.right;oh=r.bottom;
 if(!chain){
 ComPtr<IDXGIDevice> gd;ComPtr<IDXGIAdapter> ad;ComPtr<IDXGIFactory> fac;OK24(dev.As(&gd));OK24(gd->GetAdapter(&ad));OK24(ad->GetParent(IID_PPV_ARGS(&fac)));
 DXGI_SWAP_CHAIN_DESC d={};d.BufferCount=2;d.BufferDesc.Width=ow;d.BufferDesc.Height=oh;d.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.OutputWindow=view;d.SampleDesc.Count=1;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
 OK24(fac->CreateSwapChain(dev.Get(),&d,&chain));fac->MakeWindowAssociation(view,DXGI_MWA_NO_ALT_ENTER);
 }else {OK24(chain->ResizeBuffers(0,ow,oh,DXGI_FORMAT_UNKNOWN,0));}
 D3D11_VIDEO_PROCESSOR_CONTENT_DESC desc={};desc.InputWidth=w;desc.InputHeight=h;desc.InputFrameRate={UINT(round(freq*1000)),1000};desc.OutputFrameRate=desc.InputFrameRate;desc.OutputWidth=ow;desc.OutputHeight=oh;desc.Usage=D3D11_VIDEO_USAGE_PLAYBACK_NORMAL;
 OK24(vd->CreateVideoProcessorEnumerator(&desc,&en));OK24(vd->CreateVideoProcessor(en.Get(),0,&vp));
 ComPtr<ID3D11Texture2D> target;OK24(chain->GetBuffer(0,IID_PPV_ARGS(&target)));
 D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC od={};od.ViewDimension=D3D11_VPOV_DIMENSION_TEXTURE2D;
 OK24(vd->CreateVideoProcessorOutputView(target.Get(),en.Get(),&od,&out));
 vc->VideoProcessorSetStreamAutoProcessingMode(vp.Get(),0,FALSE);
 }
 D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC id={};id.ViewDimension=D3D11_VPIV_DIMENSION_TEXTURE2D;id.Texture2D.ArraySlice=slice;
 ComPtr<ID3D11VideoProcessorInputView> in;OK24(vd->CreateVideoProcessorInputView(tex.Get(),en.Get(),&id,&in));
 AdjustVideo(r);double sc=min(double(r.right-r.left)/w,double(r.bottom-r.top)/h);
 int x=(ow-int(w*sc))/2,y=(oh-int(h*sc))/2;
 RECT dst={x,y,LONG(ow)-x,LONG(oh)-y};auto c=Crop();RECT src={LONG(c.left*w),LONG(c.top*h),LONG(c.right*w),LONG(c.bottom*h)};
 vc->VideoProcessorSetStreamSourceRect(vp.Get(),0,TRUE,&src);vc->VideoProcessorSetStreamDestRect(vp.Get(),0,TRUE,&dst);
 D3D11_VIDEO_PROCESSOR_STREAM stream={};stream.Enable=TRUE;stream.pInputSurface=in.Get();
 OK24(vc->VideoProcessorBlt(vp.Get(),out.Get(),0,1,&stream));OK24(chain->Present(1,0));return true;
 }
 bool Show(double t,bool force=false){
 if(shown>=0&&((force&&t<shown-.5/freq)||t>shown+max(.5,4/freq))){
 PROPVARIANT at={};at.vt=VT_I8;at.hVal.QuadPart=llround(t*1e7);
 OK24(rd->SetCurrentPosition(GUID_NULL,at));eof=false;pending.Reset();shown=-1;
 }
 bool change=false;auto deadline=GetTickCount64()+400;
 for(int i=0;i<300&&!eof;++i){
 if(GetTickCount64()>deadline)return false;
 if(!pending){
 DWORD flags=0;LONGLONG tm=0;
 OK24(rd->ReadSample(video,0,nullptr,&flags,&tm,&pending));
 if(flags&(MF_SOURCE_READERF_ERROR))return false;
 if(flags&MF_SOURCE_READERF_ENDOFSTREAM)eof=true;
 if(!pending)continue;
 due=tm*1e-7;
 }
 if(current&&shown>=0&&(due>t+.001||(change&&!force&&t-due<.09)))break;
 if(change&&!force)++lost;
 current.Reset();current.Attach(pending.Detach());shown=due;change=true;
 }
 if(!change)return current!=nullptr;
 ++count;return Draw();
 }
#undef OK24
};
unique_ptr<DirectFrames> frames;
S skipDirect;

