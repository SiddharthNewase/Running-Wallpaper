#define COBJMACROS

#include "d3d_renderer.h"

#include <d3dcompiler.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define SAFE_RELEASE(p) \
    do { \
        if ((p) != NULL) { \
            (p)->lpVtbl->Release(p); \
            (p) = NULL; \
        } \
    } while (0)

static const char *vertexShaderSource =
    "struct VSOutput {"
    "    float4 position : SV_POSITION;"
    "    float2 uv : TEXCOORD;"
    "};"
    "VSOutput main(uint id : SV_VertexID) {"
    "    VSOutput output;"
    "    float2 position = float2("
    "        (id == 2) ? 3.0 : -1.0,"
    "        (id == 1) ? 3.0 : -1.0"
    "    );"
    "    output.position = float4(position, 0.0, 1.0);"
    "    output.uv = float2("
    "        (position.x + 1.0) * 0.5,"
    "        1.0 - (position.y + 1.0) * 0.5"
    "    );"
    "    return output;"
    "}";

static const char *pixelShaderSource =
    "Texture2D videoTexture : register(t0);"
    "SamplerState videoSampler : register(s0);"
    "float4 main(float4 position : SV_POSITION,"
    "            float2 uv : TEXCOORD) : SV_TARGET {"
    "    return videoTexture.Sample(videoSampler, uv);"
    "}";

static bool CreateRenderTarget(D3DRenderer *renderer)
{
    ID3D11Texture2D *backBuffer = NULL;

    HRESULT hr = IDXGISwapChain_GetBuffer(
        renderer->swapChain,
        0,
        &IID_ID3D11Texture2D,
        (void **)&backBuffer
    );

    if (FAILED(hr)) {
        return false;
    }

    hr = ID3D11Device_CreateRenderTargetView(
        renderer->device,
        (ID3D11Resource *)backBuffer,
        NULL,
        &renderer->renderTargetView
    );

    SAFE_RELEASE(backBuffer);

    return SUCCEEDED(hr);
}

static bool CreateShaders(D3DRenderer *renderer)
{
    ID3DBlob *vertexBlob = NULL;
    ID3DBlob *pixelBlob = NULL;
    ID3DBlob *errors = NULL;

    HRESULT hr = D3DCompile(
        vertexShaderSource,
        strlen(vertexShaderSource),
        NULL,
        NULL,
        NULL,
        "main",
        "vs_4_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &vertexBlob,
        &errors
    );

    SAFE_RELEASE(errors);

    if (FAILED(hr)) {
        SAFE_RELEASE(vertexBlob);
        return false;
    }

    hr = ID3D11Device_CreateVertexShader(
        renderer->device,
        ID3D10Blob_GetBufferPointer(vertexBlob),
        ID3D10Blob_GetBufferSize(vertexBlob),
        NULL,
        &renderer->vertexShader
    );

    SAFE_RELEASE(vertexBlob);

    if (FAILED(hr)) {
        return false;
    }

    hr = D3DCompile(
        pixelShaderSource,
        strlen(pixelShaderSource),
        NULL,
        NULL,
        NULL,
        "main",
        "ps_4_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &pixelBlob,
        &errors
    );

    SAFE_RELEASE(errors);

    if (FAILED(hr)) {
        SAFE_RELEASE(pixelBlob);
        return false;
    }

    hr = ID3D11Device_CreatePixelShader(
        renderer->device,
        ID3D10Blob_GetBufferPointer(pixelBlob),
        ID3D10Blob_GetBufferSize(pixelBlob),
        NULL,
        &renderer->pixelShader
    );

    SAFE_RELEASE(pixelBlob);

    return SUCCEEDED(hr);
}

bool D3DRenderer_Initialize(
    D3DRenderer *renderer,
    HWND window
)
{
    if (renderer == NULL || window == NULL) {
        return false;
    }

    memset(renderer, 0, sizeof(*renderer));

    renderer->window = window;

    RECT rect;

    if (!GetClientRect(window, &rect)) {
        return false;
    }

    UINT width = (UINT)(rect.right - rect.left);
    UINT height = (UINT)(rect.bottom - rect.top);

    if (width == 0) width = 1;
    if (height == 0) height = 1;

    renderer->windowWidth = width;
    renderer->windowHeight = height;

    DXGI_SWAP_CHAIN_DESC swapDesc = {0};

    swapDesc.BufferCount = 2;
    swapDesc.BufferDesc.Width = width;
    swapDesc.BufferDesc.Height = height;
    swapDesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.OutputWindow = window;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.Windowed = TRUE;
    swapDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;

    const D3D_FEATURE_LEVEL requestedLevels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        NULL,
        D3D_DRIVER_TYPE_HARDWARE,
        NULL,
        0,
        requestedLevels,
        ARRAYSIZE(requestedLevels),
        D3D11_SDK_VERSION,
        &swapDesc,
        &renderer->swapChain,
        &renderer->device,
        &featureLevel,
        &renderer->context
    );

    if (FAILED(hr)) {
        return false;
    }

    if (!CreateRenderTarget(renderer)) {
        D3DRenderer_Shutdown(renderer);
        return false;
    }

    if (!CreateShaders(renderer)) {
        D3DRenderer_Shutdown(renderer);
        return false;
    }

    D3D11_SAMPLER_DESC samplerDesc = {0};

    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = ID3D11Device_CreateSamplerState(
        renderer->device,
        &samplerDesc,
        &renderer->samplerState
    );

    if (FAILED(hr)) {
        D3DRenderer_Shutdown(renderer);
        return false;
    }

    renderer->viewport.TopLeftX = 0.0f;
    renderer->viewport.TopLeftY = 0.0f;
    renderer->viewport.Width = (float)width;
    renderer->viewport.Height = (float)height;
    renderer->viewport.MinDepth = 0.0f;
    renderer->viewport.MaxDepth = 1.0f;

    renderer->initialized = true;

    return true;
}

bool D3DRenderer_CreateVideoTexture(
    D3DRenderer *renderer,
    UINT32 width,
    UINT32 height
)
{
    if (renderer == NULL || !renderer->initialized ||
        width == 0 || height == 0) {
        return false;
    }

    SAFE_RELEASE(renderer->videoShaderView);
    SAFE_RELEASE(renderer->videoTexture);

    D3D11_TEXTURE2D_DESC textureDesc = {0};

    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    HRESULT hr = ID3D11Device_CreateTexture2D(
        renderer->device,
        &textureDesc,
        NULL,
        &renderer->videoTexture
    );

    if (FAILED(hr)) {
        return false;
    }

    hr = ID3D11Device_CreateShaderResourceView(
        renderer->device,
        (ID3D11Resource *)renderer->videoTexture,
        NULL,
        &renderer->videoShaderView
    );

    if (FAILED(hr)) {
        SAFE_RELEASE(renderer->videoTexture);
        return false;
    }

    renderer->videoWidth = width;
    renderer->videoHeight = height;

    return true;
}

bool D3DRenderer_UploadFrame(
    D3DRenderer *renderer,
    const BYTE *frameBuffer,
    UINT32 bufferSize,
    LONG frameStride
)
{
    if (renderer == NULL ||
        !renderer->initialized ||
        renderer->videoTexture == NULL ||
        frameBuffer == NULL ||
        frameStride <= 0) {
        return false;
    }

    UINT32 rowBytes = renderer->videoWidth * 4;

    if ((UINT32)frameStride < rowBytes) {
        return false;
    }

    if (bufferSize < (UINT32)frameStride * renderer->videoHeight) {
        return false;
    }

    ID3D11DeviceContext_UpdateSubresource(
        renderer->context,
        (ID3D11Resource *)renderer->videoTexture,
        0,
        NULL,
        frameBuffer,
        (UINT32)frameStride,
        0
    );

    return true;
}

void D3DRenderer_Present(D3DRenderer *renderer)
{
    if (renderer == NULL || !renderer->initialized) {
        return;
    }

    const FLOAT clearColor[4] = {
        0.04f, 0.04f, 0.05f, 1.0f
    };

    ID3D11DeviceContext_OMSetRenderTargets(
        renderer->context,
        1,
        &renderer->renderTargetView,
        NULL
    );

    ID3D11DeviceContext_ClearRenderTargetView(
        renderer->context,
        renderer->renderTargetView,
        clearColor
    );

    ID3D11DeviceContext_RSSetViewports(
        renderer->context,
        1,
        &renderer->viewport
    );

    if (renderer->videoShaderView != NULL) {

        ID3D11DeviceContext_IASetPrimitiveTopology(
            renderer->context,
            D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
        );

        ID3D11DeviceContext_VSSetShader(
            renderer->context,
            renderer->vertexShader,
            NULL,
            0
        );

        ID3D11DeviceContext_PSSetShader(
            renderer->context,
            renderer->pixelShader,
            NULL,
            0
        );

        ID3D11DeviceContext_PSSetShaderResources(
            renderer->context,
            0,
            1,
            &renderer->videoShaderView
        );

        ID3D11DeviceContext_PSSetSamplers(
            renderer->context,
            0,
            1,
            &renderer->samplerState
        );

        ID3D11DeviceContext_Draw(
            renderer->context,
            3,
            0
        );

        ID3D11ShaderResourceView *nullShaderView = NULL;

        ID3D11DeviceContext_PSSetShaderResources(
            renderer->context,
            0,
            1,
            &nullShaderView
        );
    }

HRESULT presentResult = IDXGISwapChain_Present(
    renderer->swapChain,
    1,
    0
);

if (FAILED(presentResult)) {
    wchar_t message[128];

    swprintf(
        message,
        128,
        L"Direct3D Present failed.\nHRESULT: 0x%08X",
        (unsigned int)presentResult
    );

    MessageBoxW(
        renderer->window,
        message,
        L"Running Wallpaper - Rendering Diagnostic",
        MB_OK | MB_ICONERROR
    );
}
}
void D3DRenderer_Resize(
    D3DRenderer *renderer,
    UINT32 width,
    UINT32 height
)
{
    if (renderer == NULL ||
        !renderer->initialized ||
        width == 0 ||
        height == 0) {
        return;
    }

    SAFE_RELEASE(renderer->renderTargetView);

    HRESULT hr = IDXGISwapChain_ResizeBuffers(
        renderer->swapChain,
        0,
        width,
        height,
        DXGI_FORMAT_UNKNOWN,
        0
    );

    if (FAILED(hr)) {
        return;
    }

    if (!CreateRenderTarget(renderer)) {
        return;
    }

    renderer->windowWidth = width;
    renderer->windowHeight = height;

    renderer->viewport.Width = (float)width;
    renderer->viewport.Height = (float)height;
}

void D3DRenderer_Shutdown(D3DRenderer *renderer)
{
    if (renderer == NULL) {
        return;
    }

    SAFE_RELEASE(renderer->videoShaderView);
    SAFE_RELEASE(renderer->videoTexture);

    SAFE_RELEASE(renderer->samplerState);
    SAFE_RELEASE(renderer->pixelShader);
    SAFE_RELEASE(renderer->vertexShader);

    SAFE_RELEASE(renderer->renderTargetView);

    SAFE_RELEASE(renderer->swapChain);
    SAFE_RELEASE(renderer->context);
    SAFE_RELEASE(renderer->device);

    renderer->initialized = false;
}