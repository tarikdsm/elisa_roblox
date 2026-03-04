#pragma once

#include <array>
#include <vector>

#include <d3d11.h>
#include <DirectXMath.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "Scene.h"

class RendererD3D11 {
public:
    bool Initialize(HWND hwnd, int width, int height);
    void Resize(int width, int height);
    void Render(const Scene& scene);
    [[nodiscard]] bool ProjectWorldToScreen(const Vec3& worldPos, float& outScreenX, float& outScreenY) const;

private:
    enum class MaterialType : int {
        Grass = 0,
        Asphalt,
        HouseWall,
        Roof,
        Metal,
        Leisure,
        Pool,
        Court,
        Roundabout,
        CharacterCloth,
        CharacterSkin,
        Count
    };

    struct Vertex {
        float x;
        float y;
        float z;
        float u;
        float v;
    };

    struct RenderItem {
        Vec3 position;
        Vec3 scale;
        float pitchRadians = 0.0f;
        float yawRadians = 0.0f;
        float rollRadians = 0.0f;
        MaterialType material = MaterialType::Grass;
        float color[4]{1.0f, 1.0f, 1.0f, 1.0f};
    };

    struct alignas(16) PerObjectConstants {
        DirectX::XMFLOAT4X4 worldViewProj;
        DirectX::XMFLOAT4 color;
    };

    bool CreateRenderTarget();
    bool CreateDepthStencil(int width, int height);
    bool CreatePipelineResources();
    bool CreateDefaultMaterialTextures();
    bool CreateMaterialTexture(
        unsigned char r0,
        unsigned char g0,
        unsigned char b0,
        unsigned char r1,
        unsigned char g1,
        unsigned char b1,
        bool checker,
        ID3D11ShaderResourceView** outSrv);
    void BuildRenderItems(const Scene& scene, std::vector<RenderItem>& items) const;

    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> perObjectBuffer_;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState_;
    std::array<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>, static_cast<int>(MaterialType::Count)> materialTextures_{};
    int viewportWidth_ = 1;
    int viewportHeight_ = 1;
    UINT cubeIndexCount_ = 0;
    DirectX::XMFLOAT3 smoothedCameraPos_{0.0f, 10.0f, -20.0f};
    bool cameraInitialized_ = false;
    DirectX::XMFLOAT4X4 viewProj_{};
    bool hasViewProj_ = false;
};
