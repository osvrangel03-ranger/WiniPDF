/* Copyright 2026 the WiniPDF project authors.
   License: GPLv3 (see COPYING) */

// Motor de composición para el chrome de Windows 11.
//
// WiniPDF: aísla D3D11 + DirectComposition + el backdrop de DWM (Mica) en un
// objeto. La ventana deja de pintar su superficie con GDI y el chrome se dibuja
// con Direct2D sobre un swapchain transparente, de modo que DWM compone detrás
// el material real del sistema.
//
// Limitación conocida (medida en herramientas/spike-mica): con
// WS_EX_NOREDIRECTIONBITMAP los HWND hijos GDI no se componen sobre el
// swapchain, así que el canvas del documento tiene que presentarse como bitmap
// D2D desde su DIB. Este objeto todavía no lo hace: solo prepara el motor.
//
// Las DLL se cargan a mano, como en GfxDirect2D: un Windows sin ellas no debe
// impedir que la app arranque; IsReady() queda en false y el llamador usa el
// camino clásico.

struct ID2D1DeviceContext;

// WiniPDF: con el compositor las ventanas hijas (toolbar, pestañas) no se
// componen solas. Estas dos funciones las pintan fuera de pantalla y las
// presentan desde el frame. Viven en SumatraPDF.cpp.
bool CompositorOwnsHost(HWND child);
bool CompositorCaptureHost(HWND child, HDC srcDc, const Rect& rc);
// Windows 11 22H2+ es el minimo para el backdrop de DWM (Mica).
bool CompositorIsSupported();

struct Compositor {
    bool Create(HWND hwnd);
    void Destroy();
    void Resize(int dx, int dy);
    bool IsReady() const;
    void BeginFrame(ID2D1DeviceContext** ctxOut);
    void EndFrame();
    // Reaplica el material de DWM; debe llamarse con la ventana ya visible.
    void ApplyMaterial(bool dark);
    // Pinta un DIB de 32 bits (lo que ya produce DoubleBuffer) en el frame actual.
    void PaintDib(HBITMAP hbmp, const Rect& dest, float opacity = 1.0f);

    struct Impl;
    Impl* impl = nullptr;
};
