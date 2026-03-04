#include "RendererD3D11.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

bool RendererD3D11::Initialize(HWND hwnd, int width, int height) {
    DXGI_SWAP_CHAIN_DESC swapChainDesc{};
    swapChainDesc.BufferDesc.Width = static_cast<UINT>((std::max)(width, 1));
    swapChainDesc.BufferDesc.Height = static_cast<UINT>((std::max)(height, 1));
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.BufferCount = 2;
    swapChainDesc.OutputWindow = hwnd;
    swapChainDesc.Windowed = TRUE;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
#if defined(_DEBUG)
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    auto tryCreateDevice = [&](UINT flags) {
        return D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            flags,
            &featureLevel,
            1,
            D3D11_SDK_VERSION,
            &swapChainDesc,
            &swapChain_,
            &device_,
            nullptr,
            &context_);
    };

    HRESULT hr = tryCreateDevice(createDeviceFlags);
    if (FAILED(hr) && (createDeviceFlags & D3D11_CREATE_DEVICE_DEBUG) != 0) {
        hr = tryCreateDevice(createDeviceFlags & ~D3D11_CREATE_DEVICE_DEBUG);
    }

    if (FAILED(hr)) {
        return false;
    }

    viewportWidth_ = (std::max)(width, 1);
    viewportHeight_ = (std::max)(height, 1);

    if (!CreateRenderTarget()) {
        return false;
    }

    if (!CreateDepthStencil(viewportWidth_, viewportHeight_)) {
        return false;
    }

    if (!CreatePipelineResources()) {
        return false;
    }

    return CreateDefaultMaterialTextures();
}

bool RendererD3D11::ProjectWorldToScreen(const Vec3& worldPos, float& outScreenX, float& outScreenY) const {
    if (!hasViewProj_ || viewportWidth_ <= 0 || viewportHeight_ <= 0) {
        return false;
    }

    const XMMATRIX viewProj = XMLoadFloat4x4(&viewProj_);
    const XMVECTOR world = XMVectorSet(worldPos.x, worldPos.y, worldPos.z, 1.0f);
    const XMVECTOR clip = XMVector4Transform(world, viewProj);

    const float w = XMVectorGetW(clip);
    if (w <= 0.001f) {
        return false;
    }

    const float ndcX = XMVectorGetX(clip) / w;
    const float ndcY = XMVectorGetY(clip) / w;
    const float ndcZ = XMVectorGetZ(clip) / w;

    if (ndcZ < 0.0f || ndcZ > 1.0f) {
        return false;
    }

    outScreenX = ((ndcX + 1.0f) * 0.5f) * static_cast<float>(viewportWidth_);
    outScreenY = ((1.0f - ndcY) * 0.5f) * static_cast<float>(viewportHeight_);
    return true;
}

bool RendererD3D11::CreateRenderTarget() {
    if (!swapChain_ || !device_) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    HRESULT hr = swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    if (FAILED(hr)) {
        return false;
    }

    hr = device_->CreateRenderTargetView(backBuffer.Get(), nullptr, &renderTargetView_);
    if (FAILED(hr)) {
        return false;
    }

    return true;
}

bool RendererD3D11::CreateDepthStencil(int width, int height) {
    depthStencilView_.Reset();

    D3D11_TEXTURE2D_DESC depthDesc{};
    depthDesc.Width = static_cast<UINT>((std::max)(width, 1));
    depthDesc.Height = static_cast<UINT>((std::max)(height, 1));
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthTexture;
    HRESULT hr = device_->CreateTexture2D(&depthDesc, nullptr, &depthTexture);
    if (FAILED(hr)) {
        return false;
    }

    hr = device_->CreateDepthStencilView(depthTexture.Get(), nullptr, &depthStencilView_);
    if (FAILED(hr)) {
        return false;
    }

    return true;
}

bool RendererD3D11::CreatePipelineResources() {
    static constexpr char kVertexShaderSource[] = R"(
cbuffer PerObject : register(b0) {
    float4x4 worldViewProj;
    float4 color;
};

struct VSInput {
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

VSOutput main(VSInput input) {
    VSOutput output;
    output.position = mul(float4(input.position, 1.0f), worldViewProj);
    output.uv = input.uv;
    output.color = color;
    return output;
}
)";

    static constexpr char kPixelShaderSource[] = R"(
Texture2D diffuseTex : register(t0);
SamplerState linearSampler : register(s0);

struct PSInput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

float4 main(PSInput input) : SV_TARGET {
    float4 texColor = diffuseTex.Sample(linearSampler, input.uv);
    return texColor * input.color;
}
)";

    Microsoft::WRL::ComPtr<ID3DBlob> vertexShaderBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> pixelShaderBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    UINT shaderFlags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
    shaderFlags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    HRESULT hr = D3DCompile(
        kVertexShaderSource,
        sizeof(kVertexShaderSource),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "vs_5_0",
        shaderFlags,
        0,
        &vertexShaderBlob,
        &errorBlob);

    if (FAILED(hr)) {
        return false;
    }

    hr = D3DCompile(
        kPixelShaderSource,
        sizeof(kPixelShaderSource),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "ps_5_0",
        shaderFlags,
        0,
        &pixelShaderBlob,
        &errorBlob);

    if (FAILED(hr)) {
        return false;
    }

    hr = device_->CreateVertexShader(
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        nullptr,
        &vertexShader_);

    if (FAILED(hr)) {
        return false;
    }

    hr = device_->CreatePixelShader(
        pixelShaderBlob->GetBufferPointer(),
        pixelShaderBlob->GetBufferSize(),
        nullptr,
        &pixelShader_);

    if (FAILED(hr)) {
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC inputLayoutDesc[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };

    hr = device_->CreateInputLayout(
        inputLayoutDesc,
        ARRAYSIZE(inputLayoutDesc),
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        &inputLayout_);

    if (FAILED(hr)) {
        return false;
    }

    const std::array<Vertex, 24> cubeVertices = {
        Vertex{-0.5f, -0.5f, -0.5f, 0.0f, 1.0f},
        Vertex{-0.5f, 0.5f, -0.5f, 0.0f, 0.0f},
        Vertex{0.5f, 0.5f, -0.5f, 1.0f, 0.0f},
        Vertex{0.5f, -0.5f, -0.5f, 1.0f, 1.0f},

        Vertex{0.5f, -0.5f, 0.5f, 0.0f, 1.0f},
        Vertex{0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
        Vertex{-0.5f, 0.5f, 0.5f, 1.0f, 0.0f},
        Vertex{-0.5f, -0.5f, 0.5f, 1.0f, 1.0f},

        Vertex{-0.5f, -0.5f, 0.5f, 0.0f, 1.0f},
        Vertex{-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
        Vertex{-0.5f, 0.5f, -0.5f, 1.0f, 0.0f},
        Vertex{-0.5f, -0.5f, -0.5f, 1.0f, 1.0f},

        Vertex{0.5f, -0.5f, -0.5f, 0.0f, 1.0f},
        Vertex{0.5f, 0.5f, -0.5f, 0.0f, 0.0f},
        Vertex{0.5f, 0.5f, 0.5f, 1.0f, 0.0f},
        Vertex{0.5f, -0.5f, 0.5f, 1.0f, 1.0f},

        Vertex{-0.5f, 0.5f, -0.5f, 0.0f, 1.0f},
        Vertex{-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
        Vertex{0.5f, 0.5f, 0.5f, 1.0f, 0.0f},
        Vertex{0.5f, 0.5f, -0.5f, 1.0f, 1.0f},

        Vertex{-0.5f, -0.5f, 0.5f, 0.0f, 1.0f},
        Vertex{-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},
        Vertex{0.5f, -0.5f, -0.5f, 1.0f, 0.0f},
        Vertex{0.5f, -0.5f, 0.5f, 1.0f, 1.0f},
    };

    const std::array<UINT16, 36> cubeIndices = {
        0, 1, 2, 0, 2, 3,
        4, 5, 6, 4, 6, 7,
        8, 9, 10, 8, 10, 11,
        12, 13, 14, 12, 14, 15,
        16, 17, 18, 16, 18, 19,
        20, 21, 22, 20, 22, 23,
    };

    D3D11_BUFFER_DESC vertexBufferDesc{};
    vertexBufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
    vertexBufferDesc.ByteWidth = static_cast<UINT>(sizeof(Vertex) * cubeVertices.size());
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vertexData{};
    vertexData.pSysMem = cubeVertices.data();

    hr = device_->CreateBuffer(&vertexBufferDesc, &vertexData, &vertexBuffer_);
    if (FAILED(hr)) {
        return false;
    }

    D3D11_BUFFER_DESC indexBufferDesc{};
    indexBufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
    indexBufferDesc.ByteWidth = static_cast<UINT>(sizeof(UINT16) * cubeIndices.size());
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA indexData{};
    indexData.pSysMem = cubeIndices.data();

    hr = device_->CreateBuffer(&indexBufferDesc, &indexData, &indexBuffer_);
    if (FAILED(hr)) {
        return false;
    }

    D3D11_BUFFER_DESC constantsDesc{};
    constantsDesc.Usage = D3D11_USAGE_DYNAMIC;
    constantsDesc.ByteWidth = sizeof(PerObjectConstants);
    constantsDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    constantsDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = device_->CreateBuffer(&constantsDesc, nullptr, &perObjectBuffer_);
    if (FAILED(hr)) {
        return false;
    }

    D3D11_SAMPLER_DESC samplerDesc{};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = device_->CreateSamplerState(&samplerDesc, &samplerState_);
    if (FAILED(hr)) {
        return false;
    }

    cubeIndexCount_ = static_cast<UINT>(cubeIndices.size());
    return true;
}

bool RendererD3D11::CreateMaterialTexture(
    unsigned char r0,
    unsigned char g0,
    unsigned char b0,
    unsigned char r1,
    unsigned char g1,
    unsigned char b1,
    bool checker,
    ID3D11ShaderResourceView** outSrv) {
    if (!outSrv) {
        return false;
    }

    constexpr int kSize = 64;
    std::vector<std::uint32_t> pixels(static_cast<size_t>(kSize * kSize));

    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            bool useAlt = false;
            if (checker) {
                const int cx = x / 8;
                const int cy = y / 8;
                useAlt = ((cx + cy) % 2) == 0;
            }

            const unsigned char r = useAlt ? r1 : r0;
            const unsigned char g = useAlt ? g1 : g0;
            const unsigned char b = useAlt ? b1 : b0;
            pixels[static_cast<size_t>(y * kSize + x)] = 0xFF000000u | (static_cast<std::uint32_t>(b) << 16u) | (static_cast<std::uint32_t>(g) << 8u) | static_cast<std::uint32_t>(r);
        }
    }

    D3D11_TEXTURE2D_DESC textureDesc{};
    textureDesc.Width = kSize;
    textureDesc.Height = kSize;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_IMMUTABLE;
    textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = pixels.data();
    initData.SysMemPitch = kSize * 4;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    HRESULT hr = device_->CreateTexture2D(&textureDesc, &initData, &texture);
    if (FAILED(hr)) {
        return false;
    }

    hr = device_->CreateShaderResourceView(texture.Get(), nullptr, outSrv);
    return SUCCEEDED(hr);
}

bool RendererD3D11::CreateDefaultMaterialTextures() {
    auto create = [&](MaterialType material,
                      unsigned char r0,
                      unsigned char g0,
                      unsigned char b0,
                      unsigned char r1,
                      unsigned char g1,
                      unsigned char b1,
                      bool checker) {
        return CreateMaterialTexture(
            r0,
            g0,
            b0,
            r1,
            g1,
            b1,
            checker,
            materialTextures_[static_cast<int>(material)].GetAddressOf());
    };

    return create(MaterialType::Grass, 90, 138, 80, 72, 120, 65, true) &&
        create(MaterialType::Asphalt, 66, 66, 68, 54, 54, 56, true) &&
        create(MaterialType::HouseWall, 215, 204, 186, 202, 190, 172, true) &&
        create(MaterialType::Roof, 150, 70, 60, 122, 55, 47, true) &&
        create(MaterialType::Metal, 180, 182, 186, 140, 145, 152, true) &&
        create(MaterialType::Leisure, 192, 170, 135, 174, 150, 116, true) &&
        create(MaterialType::Pool, 52, 146, 205, 38, 112, 172, true) &&
        create(MaterialType::Court, 55, 115, 58, 42, 95, 46, true) &&
        create(MaterialType::Roundabout, 74, 74, 74, 60, 60, 60, true) &&
        create(MaterialType::CharacterCloth, 55, 98, 184, 35, 70, 145, true) &&
        create(MaterialType::CharacterSkin, 227, 190, 160, 208, 166, 136, true);
}

void RendererD3D11::Resize(int width, int height) {
    if (!swapChain_ || !context_) {
        return;
    }

    viewportWidth_ = (std::max)(width, 1);
    viewportHeight_ = (std::max)(height, 1);

    renderTargetView_.Reset();
    depthStencilView_.Reset();
    context_->OMSetRenderTargets(0, nullptr, nullptr);

    const UINT safeWidth = static_cast<UINT>(viewportWidth_);
    const UINT safeHeight = static_cast<UINT>(viewportHeight_);
    swapChain_->ResizeBuffers(0, safeWidth, safeHeight, DXGI_FORMAT_UNKNOWN, 0);

    CreateRenderTarget();
    CreateDepthStencil(viewportWidth_, viewportHeight_);
}

void RendererD3D11::BuildRenderItems(const Scene& scene, std::vector<RenderItem>& items) const {
    items.clear();

    items.push_back({Vec3{0.0f, -0.5f, 150.0f}, Vec3{140.0f, 1.0f, 320.0f}, 0.0f, 0.0f, 0.0f, MaterialType::Grass});
    items.push_back({Vec3{0.0f, 0.01f, 150.0f}, Vec3{14.0f, 0.2f, 300.0f}, 0.0f, 0.0f, 0.0f, MaterialType::Asphalt});

    const WorldLayout& layout = scene.GetLayout();
    int houseIndex = 0;
    for (const WorldPoint& point : layout.points) {
        switch (point.type) {
        case PointType::House:
        {
            // Modelo modular baseado na referencia:
            // bloco principal + bloco superior + torre + carport lateral + telhados em niveis.
            const float facingSign = (point.position.x < 0.0f) ? 1.0f : -1.0f;
            const float houseYaw = (point.position.x < 0.0f) ? 0.0f : 3.14159265f;
            const int style = houseIndex % 3;
            const float roofPitch = 0.16f + (0.03f * static_cast<float>(style));
            const float upperShiftZ = (style == 0) ? 0.15f : ((style == 1) ? -0.45f : 0.55f);

            auto placeLocal = [&](float localX, float localY, float localZ) -> Vec3 {
                return Vec3{
                    point.position.x + (localX * facingSign),
                    point.position.y + localY,
                    point.position.z + localZ};
            };

            // Bloco principal (terreo).
            items.push_back({placeLocal(0.3f, 1.85f, 0.0f), Vec3{11.2f, 3.7f, 8.6f}, 0.0f, houseYaw, 0.0f, MaterialType::HouseWall});

            // Bloco superior frontal.
            items.push_back({placeLocal(2.2f, 4.95f, upperShiftZ), Vec3{8.2f, 2.5f, 6.2f}, 0.0f, houseYaw, 0.0f, MaterialType::HouseWall});

            // Torre/caixa vertical central.
            items.push_back({placeLocal(-0.8f, 6.35f, -1.7f), Vec3{4.1f, 5.2f, 3.6f}, 0.0f, houseYaw, 0.0f, MaterialType::HouseWall});

            // Carport lateral esquerdo da fachada.
            items.push_back({placeLocal(-8.3f, 1.35f, 1.3f), Vec3{5.4f, 2.7f, 5.9f}, 0.0f, houseYaw, 0.0f, MaterialType::HouseWall});

            // Abertura frontal do carport (vazio visual): reduz massa com "recorte" escuro.
            items.push_back({placeLocal(-8.3f, 1.05f, 3.65f), Vec3{4.7f, 2.1f, 1.25f}, 0.0f, houseYaw, 0.0f, MaterialType::Asphalt});

            // Telhado principal.
            items.push_back({placeLocal(-0.6f, 4.45f, 0.15f), Vec3{11.9f, 0.42f, 8.9f}, roofPitch, houseYaw, 0.0f, MaterialType::Roof});

            // Telhado do bloco superior.
            items.push_back({placeLocal(2.0f, 6.35f, upperShiftZ), Vec3{8.8f, 0.36f, 6.8f}, 0.08f + (0.02f * static_cast<float>(style)), houseYaw, 0.0f, MaterialType::Roof});

            // Telhado do carport.
            items.push_back({placeLocal(-8.3f, 3.05f, 1.35f), Vec3{5.9f, 0.34f, 6.3f}, 0.10f, houseYaw, 0.0f, MaterialType::Roof});

            // Janelas frontais simplificadas.
            items.push_back({placeLocal(5.35f, 4.95f, 1.15f), Vec3{2.1f, 1.0f, 0.18f}, 0.0f, houseYaw, 0.0f, MaterialType::Metal});
            items.push_back({placeLocal(4.7f, 2.35f, 1.9f), Vec3{1.7f, 1.0f, 0.18f}, 0.0f, houseYaw, 0.0f, MaterialType::Metal});

            // Porta principal.
            items.push_back({placeLocal(2.55f, 1.15f, 2.85f), Vec3{0.65f, 1.9f, 0.22f}, 0.0f, houseYaw, 0.0f, MaterialType::Roof});

            ++houseIndex;
            break;
        }
        case PointType::Gate:
            items.push_back({Vec3{point.position.x, point.position.y + 2.0f, point.position.z}, Vec3{1.5f, 4.0f, 1.5f}, 0.0f, 0.0f, 0.0f, MaterialType::Metal});
            break;
        case PointType::LeisureArea:
            items.push_back({point.position, Vec3{12.0f, 0.4f, 12.0f}, 0.0f, 0.0f, 0.0f, MaterialType::Leisure});
            break;
        case PointType::Pool:
            items.push_back({point.position, Vec3{8.0f, 0.25f, 15.0f}, 0.0f, 0.0f, 0.0f, MaterialType::Pool});
            break;
        case PointType::TennisCourt:
            // Quadra padrao de tenis (duplas): 10.97m x 23.77m.
            items.push_back({point.position, Vec3{10.97f, 0.2f, 23.77f}, 0.0f, 0.0f, 0.0f, MaterialType::Court});
            break;
        case PointType::Roundabout:
            items.push_back({point.position, Vec3{22.0f, 0.25f, 22.0f}, 0.0f, 0.0f, 0.0f, MaterialType::Roundabout});
            break;
        }
    }

    const CharacterState& character = scene.GetCharacter();
    const float walkPhase = character.walkCycleRadians;
    const float strideIntensity = character.moveBlend * (1.0f + (0.7f * character.sprintBlend));
    float legSwing = std::sin(walkPhase) * (0.95f + (0.55f * character.sprintBlend)) * strideIntensity;
    float armSwing = -std::sin(walkPhase) * (1.15f + (0.65f * character.sprintBlend)) * strideIntensity;
    if (!character.isGrounded) {
        legSwing = 0.35f + (0.25f * character.sprintBlend);
        armSwing = -0.55f - (0.25f * character.sprintBlend);
    }

    const float cosYaw = std::cos(character.yawRadians);
    const float sinYaw = std::sin(character.yawRadians);
    auto localToWorld = [&](float localX, float localY, float localZ) -> Vec3 {
        return Vec3{
            character.position.x + (localX * cosYaw) + (localZ * sinYaw),
            character.position.y + localY,
            character.position.z - (localX * sinYaw) + (localZ * cosYaw)};
    };

    // Tronco e cabeca (altura total ~1.5m).
    const float torsoLean = -0.10f * character.sprintBlend;
    items.push_back({localToWorld(0.0f, 0.58f, 0.0f), Vec3{0.38f, 0.72f, 0.24f}, torsoLean, character.yawRadians, 0.0f, MaterialType::CharacterCloth});
    items.push_back({localToWorld(0.0f, 1.28f, 0.0f), Vec3{0.30f, 0.44f, 0.30f}, 0.0f, character.yawRadians, 0.0f, MaterialType::CharacterSkin});

    // Pernas.
    items.push_back({localToWorld(-0.12f, 0.25f, 0.0f), Vec3{0.14f, 0.50f, 0.14f}, legSwing, character.yawRadians, 0.0f, MaterialType::CharacterCloth});
    items.push_back({localToWorld(0.12f, 0.25f, 0.0f), Vec3{0.14f, 0.50f, 0.14f}, -legSwing, character.yawRadians, 0.0f, MaterialType::CharacterCloth});

    // Bracos.
    items.push_back({localToWorld(-0.30f, 0.80f, 0.0f), Vec3{0.12f, 0.46f, 0.12f}, armSwing, character.yawRadians, 0.0f, MaterialType::CharacterSkin});
    items.push_back({localToWorld(0.30f, 0.80f, 0.0f), Vec3{0.12f, 0.46f, 0.12f}, -armSwing, character.yawRadians, 0.0f, MaterialType::CharacterSkin});
}

void RendererD3D11::Render(const Scene& scene) {
    if (!context_ || !renderTargetView_ || !depthStencilView_ || !swapChain_ || !vertexShader_ || !pixelShader_ || !inputLayout_ || !vertexBuffer_ || !indexBuffer_ || !perObjectBuffer_ || !samplerState_) {
        return;
    }

    const float clearColor[4] = {0.58f, 0.78f, 0.95f, 1.0f};
    context_->ClearRenderTargetView(renderTargetView_.Get(), clearColor);
    context_->ClearDepthStencilView(depthStencilView_.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    context_->OMSetRenderTargets(1, renderTargetView_.GetAddressOf(), depthStencilView_.Get());

    D3D11_VIEWPORT viewport{};
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = static_cast<float>(viewportWidth_);
    viewport.Height = static_cast<float>(viewportHeight_);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &viewport);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context_->IASetVertexBuffers(0, 1, vertexBuffer_.GetAddressOf(), &stride, &offset);
    context_->IASetIndexBuffer(indexBuffer_.Get(), DXGI_FORMAT_R16_UINT, 0);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->IASetInputLayout(inputLayout_.Get());

    context_->VSSetShader(vertexShader_.Get(), nullptr, 0);
    context_->PSSetShader(pixelShader_.Get(), nullptr, 0);
    context_->VSSetConstantBuffers(0, 1, perObjectBuffer_.GetAddressOf());
    context_->PSSetConstantBuffers(0, 1, perObjectBuffer_.GetAddressOf());
    context_->PSSetSamplers(0, 1, samplerState_.GetAddressOf());

    const CharacterState& character = scene.GetCharacter();
    const float cosPitch = std::cosf(character.pitchRadians);
    const float forwardX = std::sinf(character.yawRadians) * cosPitch;
    const float forwardY = std::sinf(character.pitchRadians);
    const float forwardZ = std::cosf(character.yawRadians) * cosPitch;

    const float cameraDistance = 8.5f;
    const float lookAhead = 4.0f;
    const float cameraPivotHeight = 1.2f;

    const XMFLOAT3 pivot{
        character.position.x,
        character.position.y + cameraPivotHeight,
        character.position.z};

    const XMFLOAT3 desiredCameraPos{
        pivot.x - (forwardX * cameraDistance),
        (std::max)(pivot.y - (forwardY * cameraDistance), 0.5f),
        pivot.z - (forwardZ * cameraDistance)};

    if (!cameraInitialized_) {
        smoothedCameraPos_ = desiredCameraPos;
        cameraInitialized_ = true;
    } else {
        constexpr float smoothing = 0.12f;
        smoothedCameraPos_.x += (desiredCameraPos.x - smoothedCameraPos_.x) * smoothing;
        smoothedCameraPos_.y += (desiredCameraPos.y - smoothedCameraPos_.y) * smoothing;
        smoothedCameraPos_.z += (desiredCameraPos.z - smoothedCameraPos_.z) * smoothing;
    }

    const XMVECTOR cameraPosition = XMVectorSet(
        smoothedCameraPos_.x,
        smoothedCameraPos_.y,
        smoothedCameraPos_.z,
        1.0f);

    const XMVECTOR cameraTarget = XMVectorSet(
        pivot.x + (forwardX * lookAhead),
        pivot.y + (forwardY * lookAhead),
        pivot.z + (forwardZ * lookAhead),
        1.0f);

    const XMVECTOR upVector = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    const XMMATRIX view = XMMatrixLookAtLH(cameraPosition, cameraTarget, upVector);
    const float aspectRatio = static_cast<float>(viewportWidth_) / static_cast<float>((std::max)(viewportHeight_, 1));
    const XMMATRIX proj = XMMatrixPerspectiveFovLH(XM_PIDIV4, aspectRatio, 0.1f, 1000.0f);
    const XMMATRIX viewProj = view * proj;
    XMStoreFloat4x4(&viewProj_, viewProj);
    hasViewProj_ = true;

    std::vector<RenderItem> items;
    items.reserve(128);
    BuildRenderItems(scene, items);

    for (const RenderItem& item : items) {
        const XMMATRIX scale = XMMatrixScaling(item.scale.x, item.scale.y, item.scale.z);
        const XMMATRIX rotation = XMMatrixRotationRollPitchYaw(item.pitchRadians, item.yawRadians, item.rollRadians);
        const XMMATRIX translation = XMMatrixTranslation(item.position.x, item.position.y, item.position.z);
        const XMMATRIX world = scale * rotation * translation;
        const XMMATRIX wvp = world * viewProj;

        PerObjectConstants constants{};
        XMStoreFloat4x4(&constants.worldViewProj, XMMatrixTranspose(wvp));
        constants.color = XMFLOAT4(item.color[0], item.color[1], item.color[2], item.color[3]);

        D3D11_MAPPED_SUBRESOURCE mapped{};
        HRESULT hr = context_->Map(perObjectBuffer_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
        if (FAILED(hr)) {
            continue;
        }

        *reinterpret_cast<PerObjectConstants*>(mapped.pData) = constants;
        context_->Unmap(perObjectBuffer_.Get(), 0);

        ID3D11ShaderResourceView* texture = materialTextures_[static_cast<int>(item.material)].Get();
        context_->PSSetShaderResources(0, 1, &texture);
        context_->DrawIndexed(cubeIndexCount_, 0, 0);
    }

    ID3D11ShaderResourceView* nullTexture = nullptr;
    context_->PSSetShaderResources(0, 1, &nullTexture);

    swapChain_->Present(1, 0);
}
