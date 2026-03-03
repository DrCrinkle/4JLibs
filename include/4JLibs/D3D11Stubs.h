#pragma once

#ifndef _WIN32

// ============================================================
// D3D11 type stubs for non-Windows platforms
// Provides minimal definitions so headers referencing D3D11
// types can compile on Linux.
// ============================================================

// Forward declarations of D3D11 / DXGI interfaces as empty structs
struct ID3D11Device {};
struct ID3D11DeviceContext {};
struct IDXGISwapChain {};
struct ID3D11Texture2D {};
struct ID3D11Buffer {};
struct ID3D11ShaderResourceView {};
struct ID3D11RenderTargetView {};
struct ID3D11DepthStencilView {};
struct ID3D11PixelShader {};
struct ID3D11VertexShader {};
struct ID3D11InputLayout {};
struct ID3D11BlendState {};
struct ID3D11DepthStencilState {};
struct ID3D11RasterizerState {};
struct ID3D11SamplerState {};
struct ID3DUserDefinedAnnotation {};

// --------------- Stub structs ---------------

struct D3D11_RECT {
    long left;
    long top;
    long right;
    long bottom;
};

struct D3D11_MAPPED_SUBRESOURCE {
    void*    pData;
    unsigned int RowPitch;
    unsigned int DepthPitch;
};

struct D3D11_VIEWPORT {
    float TopLeftX;
    float TopLeftY;
    float Width;
    float Height;
    float MinDepth;
    float MaxDepth;
};

struct D3D11_RENDER_TARGET_BLEND_DESC {
    int   BlendEnable;
    int   SrcBlend;
    int   DestBlend;
    int   BlendOp;
    int   SrcBlendAlpha;
    int   DestBlendAlpha;
    int   BlendOpAlpha;
    unsigned char RenderTargetWriteMask;
};

struct D3D11_BLEND_DESC {
    int AlphaToCoverageEnable;
    int IndependentBlendEnable;
    D3D11_RENDER_TARGET_BLEND_DESC RenderTarget[8];
};

struct D3D11_DEPTH_STENCILOP_DESC {
    int StencilFailOp;
    int StencilDepthFailOp;
    int StencilPassOp;
    int StencilFunc;
};

struct D3D11_DEPTH_STENCIL_DESC {
    int  DepthEnable;
    int  DepthWriteMask;
    int  DepthFunc;
    int  StencilEnable;
    unsigned char StencilReadMask;
    unsigned char StencilWriteMask;
    D3D11_DEPTH_STENCILOP_DESC FrontFace;
    D3D11_DEPTH_STENCILOP_DESC BackFace;
};

struct D3D11_RASTERIZER_DESC {
    int FillMode;
    int CullMode;
    int FrontCounterClockwise;
    int DepthBias;
    float DepthBiasClamp;
    float SlopeScaledDepthBias;
    int DepthClipEnable;
    int ScissorEnable;
    int MultisampleEnable;
    int AntialiasedLineEnable;
};

// --------------- Enums ---------------

enum D3D11_BLEND {
    D3D11_BLEND_ZERO             = 1,
    D3D11_BLEND_ONE              = 2,
    D3D11_BLEND_SRC_COLOR        = 3,
    D3D11_BLEND_INV_SRC_COLOR    = 4,
    D3D11_BLEND_SRC_ALPHA        = 5,
    D3D11_BLEND_INV_SRC_ALPHA    = 6,
    D3D11_BLEND_DEST_ALPHA       = 7,
    D3D11_BLEND_INV_DEST_ALPHA   = 8,
    D3D11_BLEND_DEST_COLOR       = 9,
    D3D11_BLEND_INV_DEST_COLOR   = 10,
    D3D11_BLEND_BLEND_FACTOR     = 14,
    D3D11_BLEND_INV_BLEND_FACTOR = 15
};

enum D3D11_COMPARISON_FUNC {
    D3D11_COMPARISON_NEVER         = 1,
    D3D11_COMPARISON_LESS          = 2,
    D3D11_COMPARISON_EQUAL         = 3,
    D3D11_COMPARISON_LESS_EQUAL    = 4,
    D3D11_COMPARISON_GREATER       = 5,
    D3D11_COMPARISON_NOT_EQUAL     = 6,
    D3D11_COMPARISON_GREATER_EQUAL = 7,
    D3D11_COMPARISON_ALWAYS        = 8
};

enum D3D_PRIMITIVE_TOPOLOGY {
    D3D_PRIMITIVE_TOPOLOGY_UNDEFINED     = 0,
    D3D_PRIMITIVE_TOPOLOGY_LINELIST      = 2,
    D3D_PRIMITIVE_TOPOLOGY_LINESTRIP     = 3,
    D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST  = 4,
    D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP = 5
};

enum DXGI_FORMAT {
    DXGI_FORMAT_UNKNOWN        = 0,
    DXGI_FORMAT_R8G8B8A8_UNORM = 28,
    DXGI_FORMAT_B8G8R8A8_UNORM = 87
};

// --------------- DirectXMath stubs ---------------

namespace DirectX {

struct XMMATRIX {
    float m[4][4];
};

struct XMFLOAT4 {
    float x, y, z, w;
};

} // namespace DirectX

#endif // !_WIN32
