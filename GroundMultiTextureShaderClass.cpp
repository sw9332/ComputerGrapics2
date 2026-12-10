#include "stdafx.h"
#include "GroundMultiTextureShaderClass.h"

GroundMultiTextureShaderClass::GroundMultiTextureShaderClass()
{
    m_vertexShader = nullptr;
    m_pixelShader = nullptr;
    m_layout = nullptr;
    m_matrixBuffer = nullptr;
    m_lightPositionBuffer = nullptr;
    m_lightColorBuffer = nullptr;
    m_tilingBuffer = nullptr;
    m_sampleState = nullptr;
}

GroundMultiTextureShaderClass::GroundMultiTextureShaderClass(
    const GroundMultiTextureShaderClass& other)
{
    (void)other;

    m_vertexShader = nullptr;
    m_pixelShader = nullptr;
    m_layout = nullptr;
    m_matrixBuffer = nullptr;
    m_lightPositionBuffer = nullptr;
    m_lightColorBuffer = nullptr;
    m_tilingBuffer = nullptr;
    m_sampleState = nullptr;
}

GroundMultiTextureShaderClass::~GroundMultiTextureShaderClass()
{
    Shutdown();
}

bool GroundMultiTextureShaderClass::Initialize(
    ID3D11Device* device,
    HWND hwnd)
{
    return InitializeShader(
        device,
        hwnd,
        L"./data/groundMultiTexture.hlsl");
}

void GroundMultiTextureShaderClass::Shutdown()
{
    ShutdownShader();
}

bool GroundMultiTextureShaderClass::InitializeShader(
    ID3D11Device* device,
    HWND hwnd,
    const WCHAR* filename)
{
    HRESULT result = S_OK;

    ID3D10Blob* errorMessage = nullptr;
    ID3D10Blob* vertexShaderBuffer = nullptr;
    ID3D10Blob* pixelShaderBuffer = nullptr;

    D3D11_INPUT_ELEMENT_DESC polygonLayout[5] = {};

    D3D11_BUFFER_DESC matrixBufferDesc = {};
    D3D11_BUFFER_DESC lightPositionBufferDesc = {};
    D3D11_BUFFER_DESC lightColorBufferDesc = {};
    D3D11_BUFFER_DESC tilingBufferDesc = {};
    D3D11_SAMPLER_DESC samplerDesc = {};

    // Compile Vertex Shader
    result = D3DCompileFromFile(
        filename,
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "GroundVertexShader",
        "vs_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &vertexShaderBuffer,
        &errorMessage);

    if (FAILED(result))
    {
        if (errorMessage)
        {
            OutputShaderErrorMessage(
                errorMessage,
                hwnd,
                filename);

            errorMessage = nullptr;
        }

        ShutdownShader();
        return false;
    }

    // Compile Pixel Shader
    result = D3DCompileFromFile(
        filename,
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "GroundPixelShader",
        "ps_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        &pixelShaderBuffer,
        &errorMessage);

    if (FAILED(result))
    {
        if (errorMessage)
        {
            OutputShaderErrorMessage(
                errorMessage,
                hwnd,
                filename);

            errorMessage = nullptr;
        }

        if (vertexShaderBuffer)
        {
            vertexShaderBuffer->Release();
            vertexShaderBuffer = nullptr;
        }

        ShutdownShader();
        return false;
    }

    // Create Vertex Shader
    result = device->CreateVertexShader(
        vertexShaderBuffer->GetBufferPointer(),
        vertexShaderBuffer->GetBufferSize(),
        nullptr,
        &m_vertexShader);

    if (FAILED(result))
    {
        if (vertexShaderBuffer)
        {
            vertexShaderBuffer->Release();
            vertexShaderBuffer = nullptr;
        }

        if (pixelShaderBuffer)
        {
            pixelShaderBuffer->Release();
            pixelShaderBuffer = nullptr;
        }

        ShutdownShader();
        return false;
    }

    // Create Pixel Shader
    result = device->CreatePixelShader(
        pixelShaderBuffer->GetBufferPointer(),
        pixelShaderBuffer->GetBufferSize(),
        nullptr,
        &m_pixelShader);

    if (FAILED(result))
    {
        vertexShaderBuffer->Release();
        vertexShaderBuffer = nullptr;

        pixelShaderBuffer->Release();
        pixelShaderBuffer = nullptr;

        ShutdownShader();
        return false;
    }

    // Vertex Input Layout (POSITION, TEXCOORD, NORMAL, TANGENT, BINORMAL)
    polygonLayout[0].SemanticName = "POSITION";
    polygonLayout[0].SemanticIndex = 0;
    polygonLayout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    polygonLayout[0].InputSlot = 0;
    polygonLayout[0].AlignedByteOffset = 0;
    polygonLayout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    polygonLayout[0].InstanceDataStepRate = 0;

    polygonLayout[1].SemanticName = "TEXCOORD";
    polygonLayout[1].SemanticIndex = 0;
    polygonLayout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
    polygonLayout[1].InputSlot = 0;
    polygonLayout[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    polygonLayout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    polygonLayout[1].InstanceDataStepRate = 0;

    polygonLayout[2].SemanticName = "NORMAL";
    polygonLayout[2].SemanticIndex = 0;
    polygonLayout[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    polygonLayout[2].InputSlot = 0;
    polygonLayout[2].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    polygonLayout[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    polygonLayout[2].InstanceDataStepRate = 0;

    polygonLayout[3].SemanticName = "TANGENT";
    polygonLayout[3].SemanticIndex = 0;
    polygonLayout[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    polygonLayout[3].InputSlot = 0;
    polygonLayout[3].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    polygonLayout[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    polygonLayout[3].InstanceDataStepRate = 0;

    polygonLayout[4].SemanticName = "BINORMAL";
    polygonLayout[4].SemanticIndex = 0;
    polygonLayout[4].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    polygonLayout[4].InputSlot = 0;
    polygonLayout[4].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    polygonLayout[4].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    polygonLayout[4].InstanceDataStepRate = 0;

    unsigned int numElements = sizeof(polygonLayout) / sizeof(polygonLayout[0]);

    result = device->CreateInputLayout(
        polygonLayout,
        numElements,
        vertexShaderBuffer->GetBufferPointer(),
        vertexShaderBuffer->GetBufferSize(),
        &m_layout);

    if (FAILED(result))
    {
        vertexShaderBuffer->Release();
        vertexShaderBuffer = nullptr;

        pixelShaderBuffer->Release();
        pixelShaderBuffer = nullptr;

        ShutdownShader();
        return false;
    }

    vertexShaderBuffer->Release();
    vertexShaderBuffer = nullptr;

    pixelShaderBuffer->Release();
    pixelShaderBuffer = nullptr;

    // 1. Matrix buffer (VS b0)
    matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
    matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    matrixBufferDesc.MiscFlags = 0;
    matrixBufferDesc.StructureByteStride = 0;

    result = device->CreateBuffer(
        &matrixBufferDesc,
        nullptr,
        &m_matrixBuffer);

    if (FAILED(result))
    {
        ShutdownShader();
        return false;
    }

    // 2. Light position buffer (PS b1)
    lightPositionBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    lightPositionBufferDesc.ByteWidth = sizeof(LightPositionBufferType);
    lightPositionBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    lightPositionBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    lightPositionBufferDesc.MiscFlags = 0;
    lightPositionBufferDesc.StructureByteStride = 0;

    result = device->CreateBuffer(
        &lightPositionBufferDesc,
        nullptr,
        &m_lightPositionBuffer);

    if (FAILED(result))
    {
        ShutdownShader();
        return false;
    }

    // 3. Light color buffer (PS b2)
    lightColorBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    lightColorBufferDesc.ByteWidth = sizeof(LightColorBufferType);
    lightColorBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    lightColorBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    lightColorBufferDesc.MiscFlags = 0;
    lightColorBufferDesc.StructureByteStride = 0;

    result = device->CreateBuffer(
        &lightColorBufferDesc,
        nullptr,
        &m_lightColorBuffer);

    if (FAILED(result))
    {
        ShutdownShader();
        return false;
    }

    // 4. Tiling buffer (VS b3)
    tilingBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    tilingBufferDesc.ByteWidth = sizeof(TilingBufferType);
    tilingBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    tilingBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    tilingBufferDesc.MiscFlags = 0;
    tilingBufferDesc.StructureByteStride = 0;

    result = device->CreateBuffer(
        &tilingBufferDesc,
        nullptr,
        &m_tilingBuffer);

    if (FAILED(result))
    {
        ShutdownShader();
        return false;
    }

    // 5. Sampler state
    samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 16;
    samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    samplerDesc.BorderColor[0] = 0;
    samplerDesc.BorderColor[1] = 0;
    samplerDesc.BorderColor[2] = 0;
    samplerDesc.BorderColor[3] = 0;
    samplerDesc.MinLOD = 0;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    result = device->CreateSamplerState(
        &samplerDesc,
        &m_sampleState);

    if (FAILED(result))
    {
        ShutdownShader();
        return false;
    }

    return true;
}

void GroundMultiTextureShaderClass::ShutdownShader()
{
    if (m_sampleState)
    {
        m_sampleState->Release();
        m_sampleState = nullptr;
    }

    if (m_tilingBuffer)
    {
        m_tilingBuffer->Release();
        m_tilingBuffer = nullptr;
    }

    if (m_lightColorBuffer)
    {
        m_lightColorBuffer->Release();
        m_lightColorBuffer = nullptr;
    }

    if (m_lightPositionBuffer)
    {
        m_lightPositionBuffer->Release();
        m_lightPositionBuffer = nullptr;
    }

    if (m_matrixBuffer)
    {
        m_matrixBuffer->Release();
        m_matrixBuffer = nullptr;
    }

    if (m_layout)
    {
        m_layout->Release();
        m_layout = nullptr;
    }

    if (m_pixelShader)
    {
        m_pixelShader->Release();
        m_pixelShader = nullptr;
    }

    if (m_vertexShader)
    {
        m_vertexShader->Release();
        m_vertexShader = nullptr;
    }
}

void GroundMultiTextureShaderClass::OutputShaderErrorMessage(
    ID3D10Blob* errorMessage,
    HWND hwnd,
    const WCHAR* shaderFilename)
{
    (void)hwnd;
    (void)shaderFilename;

    if (!errorMessage)
        return;

    OutputDebugStringA(
        static_cast<const char*>(
            errorMessage->GetBufferPointer()));

    errorMessage->Release();
}

bool GroundMultiTextureShaderClass::Render(
    ID3D11DeviceContext* deviceContext,
    int indexCount,
    XMMATRIX worldMatrix,
    XMMATRIX viewMatrix,
    XMMATRIX projectionMatrix,
    ID3D11ShaderResourceView* groundTexture,
    ID3D11ShaderResourceView* normalTexture,
    ID3D11ShaderResourceView* alphaTexture,
    ID3D11ShaderResourceView* lightmapTexture,
    XMFLOAT4 diffuseColor[],
    XMFLOAT4 lightPosition[],
    float uvScale)
{
    if (!SetShaderParameters(
        deviceContext,
        worldMatrix,
        viewMatrix,
        projectionMatrix,
        groundTexture,
        normalTexture,
        alphaTexture,
        lightmapTexture,
        diffuseColor,
        lightPosition,
        uvScale))
    {
        return false;
    }

    RenderShader(deviceContext, indexCount);

    return true;
}

bool GroundMultiTextureShaderClass::SetShaderParameters(
    ID3D11DeviceContext* deviceContext,
    XMMATRIX worldMatrix,
    XMMATRIX viewMatrix,
    XMMATRIX projectionMatrix,
    ID3D11ShaderResourceView* groundTexture,
    ID3D11ShaderResourceView* normalTexture,
    ID3D11ShaderResourceView* alphaTexture,
    ID3D11ShaderResourceView* lightmapTexture,
    XMFLOAT4 diffuseColor[],
    XMFLOAT4 lightPosition[],
    float uvScale)
{
    HRESULT result;
    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    if (!deviceContext ||
        !m_matrixBuffer ||
        !m_lightPositionBuffer ||
        !m_lightColorBuffer ||
        !m_tilingBuffer ||
        !m_sampleState ||
        !groundTexture ||
        !normalTexture ||
        !alphaTexture ||
        !lightmapTexture)
    {
        return false;
    }

    // 1. Matrix Buffer -> VS b0
    worldMatrix = XMMatrixTranspose(worldMatrix);
    viewMatrix = XMMatrixTranspose(viewMatrix);
    projectionMatrix = XMMatrixTranspose(projectionMatrix);

    result = deviceContext->Map(
        m_matrixBuffer,
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource);

    if (FAILED(result))
        return false;

    MatrixBufferType* matrixData =
        static_cast<MatrixBufferType*>(mappedResource.pData);

    matrixData->world = worldMatrix;
    matrixData->view = viewMatrix;
    matrixData->projection = projectionMatrix;

    deviceContext->Unmap(m_matrixBuffer, 0);
    deviceContext->VSSetConstantBuffers(0, 1, &m_matrixBuffer);

    // 2. Light Position Buffer -> PS b1
    result = deviceContext->Map(
        m_lightPositionBuffer,
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource);

    if (FAILED(result))
        return false;

    LightPositionBufferType* posData =
        static_cast<LightPositionBufferType*>(mappedResource.pData);

    for (int i = 0; i < NUM_LIGHTS; ++i)
    {
        posData->lightPosition[i] = lightPosition[i];
    }

    deviceContext->Unmap(m_lightPositionBuffer, 0);
    deviceContext->PSSetConstantBuffers(1, 1, &m_lightPositionBuffer);

    // 3. Light Color Buffer -> PS b2
    result = deviceContext->Map(
        m_lightColorBuffer,
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource);

    if (FAILED(result))
        return false;

    LightColorBufferType* colData =
        static_cast<LightColorBufferType*>(mappedResource.pData);

    for (int i = 0; i < NUM_LIGHTS; ++i)
    {
        colData->diffuseColor[i] = diffuseColor[i];
    }

    deviceContext->Unmap(m_lightColorBuffer, 0);
    deviceContext->PSSetConstantBuffers(2, 1, &m_lightColorBuffer);

    // 4. Tiling Buffer -> VS b3
    result = deviceContext->Map(
        m_tilingBuffer,
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource);

    if (FAILED(result))
        return false;

    TilingBufferType* tilingData =
        static_cast<TilingBufferType*>(mappedResource.pData);

    tilingData->uvScale = uvScale;
    tilingData->padding = XMFLOAT3(0.0f, 0.0f, 0.0f);

    deviceContext->Unmap(m_tilingBuffer, 0);
    deviceContext->VSSetConstantBuffers(3, 1, &m_tilingBuffer);

    // 5. Textures (ground: t0, normal: t1, alpha: t2, lightmap: t3)
    ID3D11ShaderResourceView* textures[4] =
    {
        groundTexture,
        normalTexture,
        alphaTexture,
        lightmapTexture
    };

    deviceContext->PSSetShaderResources(0, 4, textures);

    // 6. Sampler (s0)
    deviceContext->PSSetSamplers(0, 1, &m_sampleState);

    return true;
}

void GroundMultiTextureShaderClass::RenderShader(
    ID3D11DeviceContext* deviceContext,
    int indexCount)
{
    deviceContext->IASetInputLayout(m_layout);

    deviceContext->VSSetShader(
        m_vertexShader,
        nullptr,
        0);

    deviceContext->PSSetShader(
        m_pixelShader,
        nullptr,
        0);

    deviceContext->DrawIndexed(
        indexCount,
        0,
        0);

    // Unbind textures so they do not affect subsequent draw calls
    ID3D11ShaderResourceView* nullTextures[4] =
    {
        nullptr,
        nullptr,
        nullptr,
        nullptr
    };

    deviceContext->PSSetShaderResources(
        0,
        4,
        nullTextures);
}
