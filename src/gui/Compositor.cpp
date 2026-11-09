/* Copyright 2026 the WiniPDF project authors.
   License: GPLv3 (see COPYING) */

#include "base/Base.h"
#include "base/ScopedWin.h"
#include "base/Win.h"

#include <d3d11.h>
#include <d2d1.h>
#include <d2d1_1.h>
#include <dwmapi.h>
#include <dxgi1_3.h>
#include <wrl/client.h>

// El proyecto declara WINVER/NTDDI_VERSION de Windows 7 para seguir arrancando
// alli; dcomp.h se vacia bajo esa version. Se sube solo para leer las
// interfaces de composicion (son binarias, no cambian el SO minimo).
#ifdef NTDDI_VERSION
#pragma push_macro("NTDDI_VERSION")
#undef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000000
#define COMPOSITOR_RESTORE_NTDDI 1
#endif
#include <dcomp.h>
#ifdef COMPOSITOR_RESTORE_NTDDI
#pragma pop_macro("NTDDI_VERSION")
#undef COMPOSITOR_RESTORE_NTDDI
#endif

#include "gui/Compositor.h"

using Microsoft::WRL::ComPtr;

// Win11 backdrop / corner attributes; the SDK defines them, but a build against
// an older one must still compile and simply fail the call at runtime.
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif
#ifndef DWMSBT_MAINWINDOW
#define DWMSBT_MAINWINDOW 2
#endif

typedef HRESULT(WINAPI* Sig_D3D11CreateDevice)(IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*,
                                               UINT, UINT, ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
typedef HRESULT(WINAPI* Sig_DCompositionCreateDevice)(IUnknown*, REFIID, void**);
typedef HRESULT(WINAPI* Sig_D2D1CreateFactory)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);

// Loaded by hand so a Windows without d3d11/dcomp/d2d1 still starts the app.
template <typename T>
static T LoadProc(HMODULE mod, const char* name) {
    if (!mod) {
        return nullptr;
    }
    return (T)GetProcAddress(mod, name);
}

struct Compositor::Impl {
    HWND hwnd = nullptr;
    bool ready = false;
    int dx = 0;
    int dy = 0;

    HMODULE modD3D = nullptr;
    HMODULE modDComp = nullptr;
    HMODULE modD2D = nullptr;

    ComPtr<ID3D11Device> d3d;
    ComPtr<ID3D11DeviceContext> d3dCtx;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<IDCompositionDevice> comp;
    ComPtr<IDCompositionTarget> compTarget;
    ComPtr<IDCompositionVisual> compVisual;

    ComPtr<ID2D1Factory1> d2dFactory;
    ComPtr<ID2D1Device> d2dDevice;
    ComPtr<ID2D1DeviceContext> d2dCtx;
    ComPtr<ID2D1Bitmap1> targetBitmap;
    ComPtr<ID2D1Bitmap> dibBitmap;
    int dibW = 0;
    int dibH = 0;

    bool BindTarget();
    bool CreateDevice(HWND hwnd);
    bool CreateSwapChain();
    bool CreateComposition();
    bool CreateD2D();
    void ApplyWindowMaterial(bool dark);
};

bool Compositor::Impl::CreateDevice(HWND hwnd) {
    modD3D = LoadLibraryW(L"d3d11.dll");
    auto create = LoadProc<Sig_D3D11CreateDevice>(modD3D, "D3D11CreateDevice");
    if (!create) {
        logf("Compositor: no D3D11CreateDevice\n");
        return false;
    }
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    HRESULT hr = create(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 2, D3D11_SDK_VERSION,
                        d3d.GetAddressOf(), nullptr, d3dCtx.GetAddressOf());
    if (FAILED(hr)) {
        logf("Compositor: D3D11CreateDevice 0x%08x\n", (unsigned)hr);
        return false;
    }
    this->hwnd = hwnd;
    return true;
}

bool Compositor::Impl::CreateSwapChain() {
    ComPtr<IDXGIDevice> dxgiDevice;
    HRESULT hr = d3d.As(&dxgiDevice);
    if (FAILED(hr)) {
        return false;
    }
    ComPtr<IDXGIAdapter> adapter;
    hr = dxgiDevice->GetAdapter(&adapter);
    if (FAILED(hr)) {
        return false;
    }
    ComPtr<IDXGIFactory2> factory;
    hr = adapter->GetParent(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        return false;
    }

    Size size = HwndClientRect(hwnd).Size();
    // El swapchain se crea del tamano del monitor y solo crece: al
    // redimensionar nunca queda area sin cubrir (eso era el negro).
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    GetMonitorInfoW(mon, &mi);
    int monDx = mi.rcMonitor.right - mi.rcMonitor.left;
    int monDy = mi.rcMonitor.bottom - mi.rcMonitor.top;
    dx = std::max(size.dx, monDx);
    dy = std::max(size.dy, monDy);
    if (dx <= 0) {
        dx = 1;
    }
    if (dy <= 0) {
        dy = 1;
    }

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = (UINT)dx;
    desc.Height = (UINT)dy;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

    hr = factory->CreateSwapChainForComposition(d3d.Get(), &desc, nullptr, swap.GetAddressOf());
    logf("Compositor: CreateSwapChainForComposition 0x%08x\n", (unsigned)hr);
    return SUCCEEDED(hr);
}

bool Compositor::Impl::CreateComposition() {
    modDComp = LoadLibraryW(L"dcomp.dll");
    auto create = LoadProc<Sig_DCompositionCreateDevice>(modDComp, "DCompositionCreateDevice");
    if (!create) {
        logf("Compositor: no DCompositionCreateDevice\n");
        return false;
    }
    ComPtr<IDXGIDevice> dxgiDevice;
    d3d.As(&dxgiDevice);
    HRESULT hr = create(dxgiDevice.Get(), __uuidof(IDCompositionDevice), (void**)comp.GetAddressOf());
    if (FAILED(hr)) {
        logf("Compositor: DCompositionCreateDevice 0x%08x\n", (unsigned)hr);
        return false;
    }
    hr = comp->CreateTargetForHwnd(hwnd, TRUE, compTarget.GetAddressOf());
    if (FAILED(hr)) {
        logf("Compositor: CreateTargetForHwnd 0x%08x\n", (unsigned)hr);
        return false;
    }
    hr = comp->CreateVisual(compVisual.GetAddressOf());
    if (FAILED(hr)) {
        return false;
    }
    compVisual->SetContent(swap.Get());
    compTarget->SetRoot(compVisual.Get());
    hr = comp->Commit();
    logf("Compositor: Commit 0x%08x\n", (unsigned)hr);
    return SUCCEEDED(hr);
}

bool Compositor::Impl::CreateD2D() {
    modD2D = LoadLibraryW(L"d2d1.dll");
    auto create = LoadProc<Sig_D2D1CreateFactory>(modD2D, "D2D1CreateFactory");
    if (!create) {
        logf("Compositor: no D2D1CreateFactory\n");
        return false;
    }
    ID2D1Factory* base = nullptr;
    HRESULT hr = create(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void**)&base);
    if (FAILED(hr) || !base) {
        logf("Compositor: D2D1CreateFactory 0x%08x\n", (unsigned)hr);
        return false;
    }
    ID2D1Factory1* factory1 = nullptr;
    hr = base->QueryInterface(IID_PPV_ARGS(&factory1));
    base->Release();
    if (FAILED(hr)) {
        return false;
    }
    d2dFactory.Attach(factory1);

    ComPtr<IDXGIDevice> dxgiDevice;
    d3d.As(&dxgiDevice);
    hr = d2dFactory->CreateDevice(dxgiDevice.Get(), d2dDevice.GetAddressOf());
    if (FAILED(hr)) {
        logf("Compositor: D2D CreateDevice 0x%08x\n", (unsigned)hr);
        return false;
    }
    hr = d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, d2dCtx.GetAddressOf());
    if (FAILED(hr)) {
        return false;
    }
    d2dCtx->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    return true;
}

bool Compositor::Impl::BindTarget() {
    if (!d2dCtx || !swap) {
        return false;
    }
    d2dCtx->SetTarget(nullptr);
    targetBitmap.Reset();

    ComPtr<IDXGISurface> surface;
    HRESULT hr = swap->GetBuffer(0, IID_PPV_ARGS(&surface));
    if (FAILED(hr)) {
        logf("Compositor: GetBuffer 0x%08x\n", (unsigned)hr);
        return false;
    }
    D2D1_BITMAP_PROPERTIES1 props =
        D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    hr = d2dCtx->CreateBitmapFromDxgiSurface(surface.Get(), &props, targetBitmap.GetAddressOf());
    if (FAILED(hr)) {
        logf("Compositor: CreateBitmapFromDxgiSurface 0x%08x\n", (unsigned)hr);
        return false;
    }
    d2dCtx->SetTarget(targetBitmap.Get());
    return true;
}

// Mica real: DWM compone el material del sistema detrás de los píxeles
// transparentes del swapchain. Requiere Windows 11 22H2 o posterior; en
// versiones anteriores el HRESULT falla y la ventana se queda con el color que
// pinte el llamador.
void Compositor::Impl::ApplyWindowMaterial(bool dark) {
    BOOL darkFlag = dark ? TRUE : FALSE;
    HRESULT hrDark = DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkFlag, sizeof(darkFlag));
    int corner = 2; // DWMWCP_ROUND
    HRESULT hrCorner = DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
    // El backdrop de DWM se aplica al marco; con el marco propio (NCCALCSIZE=0)
    // hay que extenderlo al cliente para que el material quede detras del chrome.
    MARGINS margins = {-1, -1, -1, -1};
    HRESULT hrFrame = DwmExtendFrameIntoClientArea(hwnd, &margins);
    int backdrop = DWMSBT_MAINWINDOW;
    HRESULT hrMica = DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));
    logf("Compositor: DWM dark 0x%08x corner 0x%08x frame 0x%08x mica 0x%08x\n", (unsigned)hrDark, (unsigned)hrCorner,
         (unsigned)hrFrame, (unsigned)hrMica);
}

bool Compositor::Create(HWND hwnd) {
    Destroy();
    impl = new Impl();
    if (!impl->CreateDevice(hwnd) || !impl->CreateSwapChain() || !impl->CreateComposition() || !impl->CreateD2D() ||
        !impl->BindTarget()) {
        Destroy();
        return false;
    }
    impl->ApplyWindowMaterial(true);
    impl->ready = true;
    return true;
}

void Compositor::Destroy() {
    if (!impl) {
        return;
    }
    impl->d2dCtx.Reset();
    impl->targetBitmap.Reset();
    impl->d2dDevice.Reset();
    impl->d2dFactory.Reset();
    impl->compVisual.Reset();
    impl->compTarget.Reset();
    impl->comp.Reset();
    impl->swap.Reset();
    impl->d3dCtx.Reset();
    impl->d3d.Reset();
    delete impl;
    impl = nullptr;
}

bool Compositor::IsReady() const {
    return impl && impl->ready;
}

// Mica necesita Windows 11 22H2 (build 22621) o posterior.
bool CompositorIsSupported() {
    typedef LONG(WINAPI * Sig_RtlGetVersion)(PRTL_OSVERSIONINFOW);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    auto getVersion = LoadProc<Sig_RtlGetVersion>(ntdll, "RtlGetVersion");
    if (!getVersion) {
        return false;
    }
    RTL_OSVERSIONINFOW vi = {};
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (getVersion(&vi) != 0) {
        return false;
    }
    return vi.dwMajorVersion >= 10 && vi.dwBuildNumber >= 22621;
}

void Compositor::ApplyMaterial(bool dark) {
    if (IsReady()) {
        impl->ApplyWindowMaterial(dark);
    }
}

void Compositor::Resize(int dx, int dy) {
    if (!IsReady() || dx <= 0 || dy <= 0) {
        return;
    }
    // Solo crece: si el buffer ya cubre la ventana no se toca (ResizeBuffers
    // descarta el contenido y se veria negro).
    if (dx <= impl->dx && dy <= impl->dy) {
        return;
    }
    int nw = std::max(dx, impl->dx);
    int nh = std::max(dy, impl->dy);
    impl->d2dCtx->SetTarget(nullptr);
    impl->targetBitmap.Reset();
    HRESULT hr = impl->swap->ResizeBuffers(0, (UINT)nw, (UINT)nh, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) {
        logf("Compositor: ResizeBuffers 0x%08x\n", (unsigned)hr);
        return;
    }
    impl->dx = nw;
    impl->dy = nh;
    impl->BindTarget();
}

// El llamador pinta el chrome con el contexto que recibe. Antes de devolverlo
// se limpia el frame a transparente para que el material de DWM se vea.
void Compositor::BeginFrame(ID2D1DeviceContext** ctxOut) {
    if (ctxOut) {
        *ctxOut = nullptr;
    }
    if (!IsReady()) {
        return;
    }
    if (!impl->targetBitmap) {
        impl->BindTarget();
    }
    impl->d2dCtx->BeginDraw();
    impl->d2dCtx->Clear(D2D1::ColorF(0, 0, 0, 0));
    if (ctxOut) {
        *ctxOut = impl->d2dCtx.Get();
    }
}

void Compositor::PaintDib(HBITMAP hbmp, const Rect& dest, float opacity) {
    if (!IsReady() || !hbmp || dest.IsEmpty()) {
        return;
    }
    DIBSECTION ds = {};
    if (GetObjectW(hbmp, sizeof(ds), &ds) != sizeof(ds) || !ds.dsBm.bmBits) {
        return;
    }
    int w = ds.dsBm.bmWidth;
    int h = ds.dsBm.bmHeight < 0 ? -ds.dsBm.bmHeight : ds.dsBm.bmHeight;
    int pitch = ds.dsBm.bmWidthBytes;
    if (w <= 0 || h <= 0 || pitch <= 0) {
        return;
    }
    if (!impl->dibBitmap || impl->dibW != w || impl->dibH != h) {
        impl->dibBitmap.Reset();
        D2D1_BITMAP_PROPERTIES props =
            D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96.0f, 96.0f);
        HRESULT hr = impl->d2dCtx->CreateBitmap(D2D1::SizeU(w, h), nullptr, 0, &props, impl->dibBitmap.GetAddressOf());
        if (FAILED(hr)) {
            logf("Compositor: CreateBitmap(dib) 0x%08x\n", (unsigned)hr);
            return;
        }
        impl->dibW = w;
        impl->dibH = h;
    }
    // El DIB de DoubleBuffer es BGRA de 32 bits y top-down, justo lo que espera
    // D2D; no hay conversion ni copia intermedia.
    HRESULT hr = impl->dibBitmap->CopyFromMemory(nullptr, ds.dsBm.bmBits, (UINT32)pitch);
    if (FAILED(hr)) {
        logf("Compositor: CopyFromMemory 0x%08x\n", (unsigned)hr);
        return;
    }
    D2D1_RECT_F r = D2D1::RectF((float)dest.x, (float)dest.y, (float)dest.Right(), (float)dest.Bottom());
    impl->d2dCtx->DrawBitmap(impl->dibBitmap.Get(), r, opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
}

void Compositor::EndFrame() {
    if (!IsReady()) {
        return;
    }
    HRESULT hr = impl->d2dCtx->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) {
        impl->BindTarget();
        return;
    }
    hr = impl->swap->Present(1, 0);
    if (FAILED(hr)) {
        logf("Compositor: Present 0x%08x\n", (unsigned)hr);
    }
}
