//
// Created by alan on 12/08/2026.
//

#include "Backend/DX12/DX12Pipeline.h"
#include "Backend/DX12/DX12Device.h"
#include "Backend/DX12/DX12Resource.h"
#include <d3d12shader.h>
#include <dxcapi.h>
#include <set>

namespace dx {

DX12ShaderResourceBinding::DX12ShaderResourceBinding(DX12PipelineState* pipeline) {
    m_Pipeline = pipeline;
}

DX12ShaderResourceBinding::~DX12ShaderResourceBinding() {
    
}

void DX12ShaderResourceBinding::Set(std::string name, Buffer* buffer) {
    DX12Buffer* dxBuffer = static_cast<DX12Buffer*>(buffer);

    m_CBVs[name] = {
        .BufferLocation = dxBuffer->GetDX12Resource()->GetGPUVirtualAddress() + dxBuffer->GetOffset(),
        .SizeInBytes = (uint32_t)AlignUp((uint32_t)dxBuffer->GetDesc().Size, 256)
    };
}

void DX12ShaderResourceBinding::Set(std::string name, TextureView* textureView) {
    DX12TextureView* dxTextureView = static_cast<DX12TextureView*>(textureView);

    m_Allocations[name] = dxTextureView->GetAllocation();
}

void DX12ShaderResourceBinding::Set(std::string name, Sampler* sampler) {
    DX12Sampler* dxSampler = static_cast<DX12Sampler*>(sampler);

    m_Allocations[name] = dxSampler->GetAllocation();
}

DX12PipelineState::DX12PipelineState(const GraphicsPipelineDesc& desc, DX12Device* device) {
    m_Device = device;

    for (auto& [name, resource] : m_PipelineResources) {
        resource.Usage = desc.ResourceLayout.DefaultUsage;
    }
    for (auto resource : desc.ResourceLayout.Resources) {
        m_PipelineResources[resource.Name].Usage = resource.Usage;
        m_PipelineResources[resource.Name].Flags = resource.Flags;
    }

    if (desc.VertexShader.Data) {
        ReflectShader(desc.VertexShader);
    }
    if (desc.GeometryShader.Data) {
        ReflectShader(desc.GeometryShader);
    }
    if (desc.FragmentShader.Data) {
        ReflectShader(desc.FragmentShader);
    }

    CreateRootSignature();
    CreateGraphicsPipeline(desc);

    m_Type = PipelineType::Graphics;
    m_Topology = ToD3D12PrimitiveTopology(desc.PrimitiveTopology);
}

DX12PipelineState::DX12PipelineState(const ComputePipelineDesc& desc, DX12Device* device) {
    m_Device = device;

    for (auto& [name, resource] : m_PipelineResources) {
        resource.Usage = desc.ResourceLayout.DefaultUsage;
    }
    for (auto resource : desc.ResourceLayout.Resources) {
        m_PipelineResources[resource.Name].Usage = resource.Usage;
        m_PipelineResources[resource.Name].Flags = resource.Flags;
    }

    if (desc.ComputeShader.Data) {
        ReflectShader(desc.ComputeShader);
    }

    CreateRootSignature();
    CreateComputePipeline(desc);

    m_Type = PipelineType::Compute;
}

DX12PipelineState::~DX12PipelineState() {
    if (m_RootSignature) {
        m_Device->ReleaseResource(new RootSignatureReleaseResource(m_RootSignature));
    }
    if (m_PipelineState) {
        m_Device->ReleaseResource(new PipelineStateReleaseResource(m_PipelineState));
    }
}

ShaderResourceBinding* DX12PipelineState::CreateShaderResourceBinding() {
    return new DX12ShaderResourceBinding(this);
}

PipelineType DX12PipelineState::GetPipelineType() {
    return m_Type;
}

void DX12PipelineState::ReflectShader(const Shader& shader) {
    IDxcUtils* utils = nullptr;
    DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils));

    DxcBuffer buffer = {
        .Ptr = shader.Data,
        .Size = shader.Size,
        .Encoding = 0,
    };

    ID3D12ShaderReflection* shaderReflection = nullptr;
    utils->CreateReflection(&buffer, IID_PPV_ARGS(&shaderReflection));

    D3D12_SHADER_DESC desc{};
    shaderReflection->GetDesc(&desc);

    for (int i = 0; i < desc.BoundResources; i++) {
        D3D12_SHADER_INPUT_BIND_DESC shaderInputBindDesc = {};
        shaderReflection->GetResourceBindingDesc(i, &shaderInputBindDesc);

        std::string name = shaderInputBindDesc.Name;
        DX12PipelineResource& resource = m_PipelineResources[name.substr(0, name.find('_'))];
        resource.Space = shaderInputBindDesc.Space;
        resource.Binding = shaderInputBindDesc.BindPoint;
        resource.Type = ToPipelineResourceType(shaderInputBindDesc.Type);
    }

    shaderReflection->Release();
    utils->Release();
}

void DX12PipelineState::CreateRootSignature() {
    uint32_t offset = 0;
    uint32_t samplerOffset = 0;
    std::vector<D3D12_DESCRIPTOR_RANGE> descriptorRanges;
    std::vector<D3D12_DESCRIPTOR_RANGE> samplerDescriptorRanges;

    for (auto& [name, descriptor] : m_PipelineResources) {
        D3D12_DESCRIPTOR_RANGE descriptorRange = {
            .RangeType = ToD3D12DescriptorRangeType(descriptor.Type),
            .NumDescriptors = 1,
            .BaseShaderRegister = descriptor.Binding,
            .RegisterSpace = descriptor.Space,
            .OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND
        };

        if (descriptor.Type != DX12PipelineResourceType::Sampler) {
            m_NumResources++;
            descriptor.Offset = offset++;
            descriptorRanges.push_back(descriptorRange);
        } else {
            m_NumSamplers++;
            descriptor.Offset = samplerOffset++;
            samplerDescriptorRanges.push_back(descriptorRange);
        }
    }

    std::vector<D3D12_ROOT_PARAMETER> rootParameters;

    if (m_NumResources) {
        D3D12_ROOT_DESCRIPTOR_TABLE descriptorTable = {
            .NumDescriptorRanges = (uint32_t)descriptorRanges.size(),
            .pDescriptorRanges = descriptorRanges.data()
        };

        rootParameters.push_back({
            .ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
            .DescriptorTable = descriptorTable,
            .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL
        });
    }

    if (m_NumSamplers) {
        D3D12_ROOT_DESCRIPTOR_TABLE descriptorTable = {
            .NumDescriptorRanges = (uint32_t)samplerDescriptorRanges.size(),
            .pDescriptorRanges = samplerDescriptorRanges.data()
        };

        rootParameters.push_back({
            .ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
            .DescriptorTable = descriptorTable,
            .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL
        });
    }

    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {
        .NumParameters = (uint32_t)rootParameters.size(),
        .pParameters = rootParameters.data(),
        .NumStaticSamplers = 0,
        .pStaticSamplers = nullptr,
        .Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT
    };

    ID3DBlob* serializedSignature = nullptr;
    ID3DBlob* diagnosticBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1_0,
        &serializedSignature, &diagnosticBlob);
    if (diagnosticBlob) {
        printf("%s", (const char*)diagnosticBlob->GetBufferPointer());
        diagnosticBlob->Release();
    }

    hr = m_Device->GetDX12Device()->CreateRootSignature(0, serializedSignature->GetBufferPointer(),
        serializedSignature->GetBufferSize(), IID_PPV_ARGS(&m_RootSignature));
}

void DX12PipelineState::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) {
    DXGI_SAMPLE_DESC sampleDesc = {
        .Count = 1,
        .Quality = 0
    };

    std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
    for (int i = 0; i < desc.VertexInput.InputElements.size(); i++) {
        D3D12_INPUT_ELEMENT_DESC inputElement = {
            .SemanticName = desc.VertexInput.InputElements[i].Name.c_str(),
            .SemanticIndex = 0,
            .Format = ToDXGIFormat(desc.VertexInput.InputElements[i].Type),
            .InputSlot = 0,
            .AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT,
            .InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            .InstanceDataStepRate = 0
        };
        inputElements.push_back(inputElement);
    }

    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = {
        .pInputElementDescs = inputElements.data(),
        .NumElements = (uint32_t)inputElements.size()
    };

    D3D12_RASTERIZER_DESC rasterizerDesc = {
        .FillMode = ToD3D12FillMode(desc.Rasterization.Polygon),
        .CullMode = ToD3D12CullMode(desc.Rasterization.Cull),
        .FrontCounterClockwise = desc.Rasterization.Face == FrontFace::CW ? false : true,
        .DepthBias = (int)desc.Rasterization.DepthBiasConstant,
        .DepthBiasClamp = desc.Rasterization.DepthBiasClamp,
        .SlopeScaledDepthBias = desc.Rasterization.DepthBiasSlope,
        .DepthClipEnable = true,
        .MultisampleEnable = false,
        .AntialiasedLineEnable = false,
        .ForcedSampleCount = 0,
        .ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF
    };

    D3D12_BLEND_DESC blendDesc = {
        .AlphaToCoverageEnable = false,
        .IndependentBlendEnable = false
    };

    for (int i = 0; i < desc.Blend.ColorAttachments.size(); i++) {
        D3D12_RENDER_TARGET_BLEND_DESC renderTargetBlendDesc = {
            .BlendEnable = desc.Blend.ColorAttachments[i].BlendEnable,
            .LogicOpEnable = desc.Blend.LogicOpEnable,
            .SrcBlend = ToD3D12Blend(desc.Blend.ColorAttachments[i].SrcColorBlend),
            .DestBlend = ToD3D12Blend(desc.Blend.ColorAttachments[i].DstColorBlend),
            .BlendOp = ToD3D12BlendOp(desc.Blend.ColorAttachments[i].ColorBlend),
            .SrcBlendAlpha = ToD3D12Blend(desc.Blend.ColorAttachments[i].SrcAlphaBlend),
            .DestBlendAlpha = ToD3D12Blend(desc.Blend.ColorAttachments[i].DstAlphaBlend),
            .BlendOpAlpha = ToD3D12BlendOp(desc.Blend.ColorAttachments[i].AlphaBlend),
            .LogicOp = ToD3D12LogicOp(desc.Blend.Logic),
            .RenderTargetWriteMask = ToD3D12ColorWriteMask(desc.Blend.ColorAttachments[i].ColorWriteMask)
        };

        blendDesc.RenderTarget[i] = renderTargetBlendDesc;
    }

    D3D12_DEPTH_STENCILOP_DESC frontState = {
        .StencilFailOp = ToD3D12StencilOp(desc.DepthStencil.Front.Fail),
        .StencilDepthFailOp = ToD3D12StencilOp(desc.DepthStencil.Front.DepthFail),
        .StencilPassOp = ToD3D12StencilOp(desc.DepthStencil.Front.Pass),
        .StencilFunc = ToD3D12ComparisonFunc(desc.DepthStencil.Front.StencilFunc)
    };

    D3D12_DEPTH_STENCILOP_DESC backState = {
        .StencilFailOp = ToD3D12StencilOp(desc.DepthStencil.Back.Fail),
        .StencilDepthFailOp = ToD3D12StencilOp(desc.DepthStencil.Back.DepthFail),
        .StencilPassOp = ToD3D12StencilOp(desc.DepthStencil.Back.Pass),
        .StencilFunc = ToD3D12ComparisonFunc(desc.DepthStencil.Back.StencilFunc)
    };

    D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {
        .DepthEnable = desc.DepthStencil.DepthEnable,
        .DepthWriteMask = desc.DepthStencil.DepthWriteEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO,
        .DepthFunc = ToD3D12ComparisonFunc(desc.DepthStencil.DepthCompare),
        .StencilEnable = desc.DepthStencil.StencilEnable,
        .StencilReadMask = desc.DepthStencil.StencilReadMask,
        .StencilWriteMask = desc.DepthStencil.StencilWriteMask,
        .FrontFace = frontState,
        .BackFace = backState
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc = {
        .pRootSignature = m_RootSignature,
        .VS = { desc.VertexShader.Data, desc.VertexShader.Size },
        .PS = { desc.FragmentShader.Data, desc.FragmentShader.Size },
        .GS = { desc.GeometryShader.Data, desc.GeometryShader.Size },
        .BlendState = blendDesc,
        .SampleMask = 0xffffffff,
        .RasterizerState = rasterizerDesc,
        .DepthStencilState = depthStencilDesc,
        .InputLayout = inputLayoutDesc,
        .PrimitiveTopologyType = ToD3D12PrimitiveTopologyType(desc.PrimitiveTopology),
        .NumRenderTargets = (uint32_t)desc.ColorFormats.size(),
        .SampleDesc = sampleDesc
    };

    for (int i = 0; i < desc.ColorFormats.size(); i++) {
        graphicsPipelineStateDesc.RTVFormats[0] = ToDXGIFormat(desc.ColorFormats[i]);
    }
    graphicsPipelineStateDesc.DSVFormat = ToDXGIFormat(desc.DepthStencilFormat);

    HRESULT hr = m_Device->GetDX12Device()->CreateGraphicsPipelineState(&graphicsPipelineStateDesc, IID_PPV_ARGS(&m_PipelineState));
}

void DX12PipelineState::CreateComputePipeline(const ComputePipelineDesc& desc) {
    D3D12_COMPUTE_PIPELINE_STATE_DESC computePipelineStateDesc = {
        .pRootSignature = m_RootSignature,
        .CS = { desc.ComputeShader.Data, desc.ComputeShader.Size }
    };

    HRESULT hr = m_Device->GetDX12Device()->CreateComputePipelineState(&computePipelineStateDesc, IID_PPV_ARGS(&m_PipelineState));
}

} // dx
