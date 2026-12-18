
#ifndef D3D_RENDERER_H
#define D3D_RENDERER_H

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <stdbool.h>

typedef struct D3DRenderer {
    bool initialized;

    HWND window;

    ID3D11Device *device;
    ID3D11DeviceContext *context;

    IDXGISwapChain *swapChain;

    ID3D11RenderTargetView *renderTargetView;

    ID3D11Texture2D *videoTexture;
    ID3D11ShaderResourceView *videoShaderView;
    ID3D11VertexShader *vertexShader;
    ID3D11PixelShader *pixelShader;

    ID3D11SamplerState *samplerState;

    D3D11_VIEWPORT viewport;

    UINT32 videoWidth;
    UINT32 videoHeight;

    UINT32 windowWidth;
    UINT32 windowHeight;

} D3DRenderer;

/* Initialize Direct3D 11. */
bool D3DRenderer_Initialize(
    D3DRenderer *renderer,
    HWND window
);

/* Create or resize the video texture. */
bool D3DRenderer_CreateVideoTexture(
    D3DRenderer *renderer,
    UINT32 width,
    UINT32 height
);

/* Upload one decoded RGB32 frame. */
bool D3DRenderer_UploadFrame(
    D3DRenderer *renderer,
    const BYTE *frameBuffer,
    UINT32 bufferSize,
    LONG frameStride
);

/* Present the rendered frame. */
void D3DRenderer_Present(D3DRenderer *renderer);

/* Resize the rendering surface. */
void D3DRenderer_Resize(
    D3DRenderer *renderer,
    UINT32 width,
    UINT32 height
);

/* Release Direct3D resources. */
void D3DRenderer_Shutdown(D3DRenderer *renderer);

#endif
