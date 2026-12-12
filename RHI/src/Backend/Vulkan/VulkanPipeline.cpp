//
// Created by alan on 11/08/2026.
//

#include "Backend/Vulkan/VulkanPipeline.h"
#include "Backend/Vulkan/VulkanDevice.h"
#include <vector>
#include <spirv_reflect.h>
#include "Debug.h"

namespace vk {

VulkanShaderResourceBinding::VulkanShaderResourceBinding(VulkanPipelineState* pipeline) {
    m_Pipeline = pipeline;
}

VulkanShaderResourceBinding::~VulkanShaderResourceBinding() {

}

void VulkanShaderResourceBinding::Set(std::string name, Buffer* buffer) {
    VulkanBuffer* vkBuffer = static_cast<VulkanBuffer*>(buffer);

    VkDescriptorBufferInfo bufferInfo = {
        .buffer = vkBuffer->GetVkBuffer(),
        .offset = vkBuffer->GetOffset(),
        .range = vkBuffer->GetDesc().Size
    };

    m_BufferInfos[name] = bufferInfo;
}

void VulkanShaderResourceBinding::Set(std::string name, TextureView* textureView) {
    VulkanTextureView* vkTextureView = static_cast<VulkanTextureView*>(textureView);

    VkDescriptorImageInfo imageInfo = {
        .imageView = vkTextureView->GetVkImageView(),
        .imageLayout = ToVkImageLayout(vkTextureView->GetVkTexture()->GetLayout())
    };

    m_ImageInfos[name] = imageInfo;
}

void VulkanShaderResourceBinding::Set(std::string name, Sampler* sampler) {
    VulkanSampler* vkSampler = static_cast<VulkanSampler*>(sampler);

    VkDescriptorImageInfo imageInfo = {
        .sampler = vkSampler->GetVkSampler()
    };

    m_ImageInfos[name] = imageInfo;
}

VulkanPipelineState::VulkanPipelineState(const GraphicsPipelineDesc& desc, VulkanDevice* device) {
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

    CreatePipelineLayout();
    CreateGraphicsPipeline(desc);

    m_Type = PipelineType::Graphics;
}

VulkanPipelineState::VulkanPipelineState(const ComputePipelineDesc& desc, VulkanDevice* device) {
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

    CreatePipelineLayout();
    CreateComputePipeline(desc);

    m_Type = PipelineType::Compute;
}

VulkanPipelineState::~VulkanPipelineState() {
    if (m_Pipeline) {
        m_Device->ReleaseResource(
            new PipelineReleaseResource(m_Device->GetVkDevice(), m_Pipeline));
    }
    if (m_Layout) {
        m_Device->ReleaseResource(
            new DescriptorSetLayoutReleaseResource(m_Device->GetVkDevice(), m_DescriptorSetLayouts));
        m_Device->ReleaseResource(
            new PipelineLayoutReleaseResource(m_Device->GetVkDevice(), m_Layout));
    }
}

ShaderResourceBinding* VulkanPipelineState::CreateShaderResourceBinding() {
    return new VulkanShaderResourceBinding(this);
}

PipelineType VulkanPipelineState::GetPipelineType() {
    return m_Type;
}

void VulkanPipelineState::ReflectShader(const Shader& shader) {
    SpvReflectShaderModule module;
    SpvReflectResult res = spvReflectCreateShaderModule(shader.Size, shader.Data, &module);

    uint32_t setsCount = 0;
    std::vector<SpvReflectDescriptorSet*> sets;
    res = spvReflectEnumerateDescriptorSets(&module, &setsCount, nullptr);
    sets.resize(setsCount);
    spvReflectEnumerateDescriptorSets(&module, &setsCount, sets.data());

    for (int i = 0; i < setsCount; i++) {
        for (int j = 0; j < sets[i]->binding_count; j++) {
            SpvReflectDescriptorBinding* binding = sets[i]->bindings[j];

            m_PipelineResources[binding->name] = {
                .Set = binding->set,
                .Binding = binding->binding,
                .Type = ToVkDescriptorType(binding->descriptor_type)
            };
        }
    }

    spvReflectDestroyShaderModule(&module);
}

void VulkanPipelineState::CreatePipelineLayout() {
    std::unordered_map<uint32_t, std::vector<VkDescriptorSetLayoutBinding>> bindings;
    for (auto [name, descriptor] : m_PipelineResources) {

        VkDescriptorSetLayoutBinding descriptorSetLayoutBinding = {
            .binding = descriptor.Binding,
            .descriptorType = descriptor.Type,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_ALL,
            .pImmutableSamplers = nullptr
        };

        bindings[descriptor.Set].push_back(descriptorSetLayoutBinding);
    }

    std::vector<VkDescriptorSetLayout> layouts;
    for (auto [set, layoutBindings] : bindings) {
        VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .bindingCount = (uint32_t)bindings[set].size(),
            .pBindings = bindings[set].data()
        };

        VkDescriptorSetLayout layout = nullptr;
        vkCreateDescriptorSetLayout(m_Device->GetVkDevice(), &descriptorSetLayoutCreateInfo,
            nullptr, &layout);

        layouts.push_back(layout);
        m_DescriptorSetLayouts[set] = layout;
    }

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = (uint32_t)layouts.size(),
        .pSetLayouts = layouts.data()
    };
    vkCreatePipelineLayout(m_Device->GetVkDevice(), &pipelineLayoutCreateInfo, nullptr, &m_Layout);
}

void VulkanPipelineState::CreateGraphicsPipeline(const GraphicsPipelineDesc &desc) {
    VkShaderModule vertexShader = nullptr;
    VkShaderModule geometryShader = nullptr;
    VkShaderModule fragmentShader = nullptr;
    std::vector<VkPipelineShaderStageCreateInfo> shaderStages;

    if (desc.VertexShader.Data) {
        VkShaderModuleCreateInfo shaderModuleCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.VertexShader.Size,
            .pCode = (uint32_t*)desc.VertexShader.Data,
        };
        vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, &vertexShader);

        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vertexShader,
            .pName = "main"
        };
        shaderStages.push_back(shaderStageCreateInfo);
    }

    if (desc.GeometryShader.Data) {
        VkShaderModuleCreateInfo shaderModuleCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.GeometryShader.Size,
            .pCode = (uint32_t*)desc.GeometryShader.Data,
        };
        vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, &geometryShader);

        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_GEOMETRY_BIT,
            .module = geometryShader,
            .pName = "main"
        };
        shaderStages.push_back(shaderStageCreateInfo);
    }

    if (desc.FragmentShader.Data) {
        VkShaderModuleCreateInfo shaderModuleCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.FragmentShader.Size,
            .pCode = (uint32_t*)desc.FragmentShader.Data,
        };
        vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, &fragmentShader);

        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = fragmentShader,
            .pName = "main"
        };
        shaderStages.push_back(shaderStageCreateInfo);
    }

    std::vector<VkDynamicState> dynamicState = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_BLEND_CONSTANTS
    };

    VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = (uint32_t)dynamicState.size(),
        .pDynamicStates = dynamicState.data(),
    };

    std::vector<VkVertexInputAttributeDescription> inputAttributes;

    uint32_t offset = 0;
    for (int i = 0; i < desc.VertexInput.InputElements.size(); i++) {
        VkVertexInputAttributeDescription attributeDescription = {
            .location = (uint32_t)i,
            .binding = 0,
            .format = ToVkFormat(desc.VertexInput.InputElements[i].Type),
            .offset = offset
        };
        inputAttributes.push_back(attributeDescription);
        offset += ToSize(desc.VertexInput.InputElements[i].Type);
    }

    VkVertexInputBindingDescription inputBinding = {
        .binding = 0,
        .stride = offset,
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = desc.VertexInput.InputElements.size() ? 1U : 0U,
        .pVertexBindingDescriptions = desc.VertexInput.InputElements.size() ? &inputBinding : nullptr,
        .vertexAttributeDescriptionCount = (uint32_t)inputAttributes.size(),
        .pVertexAttributeDescriptions = inputAttributes.data()
    };

    VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = false,
        .pSampleMask = nullptr,
        .alphaToCoverageEnable = false,
        .alphaToOneEnable = false,
    };

    VkPipelineViewportStateCreateInfo viewportStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = ToVkPrimitiveTopology(desc.PrimitiveTopology),
        .primitiveRestartEnable = false
    };

    VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = desc.Rasterization.DepthBiasClamp > 0.0f,
        .rasterizerDiscardEnable = false,
        .polygonMode = ToVkPolygonMode(desc.Rasterization.Polygon),
        .cullMode = ToVkCullMode(desc.Rasterization.Cull),
        .frontFace = ToVkFrontFace(desc.Rasterization.Face),
        .depthBiasEnable = desc.Rasterization.DepthBiasConstant > 0,
        .depthBiasConstantFactor = desc.Rasterization.DepthBiasConstant,
        .depthBiasClamp = desc.Rasterization.DepthBiasClamp,
        .depthBiasSlopeFactor = desc.Rasterization.DepthBiasSlope,
        .lineWidth = 1.0f,
    };

    VkPipelineTessellationStateCreateInfo tessellationStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO
    };

    VkStencilOpState frontState = {
        .failOp = ToVkStencilOp(desc.DepthStencil.Front.Fail),
        .passOp = ToVkStencilOp(desc.DepthStencil.Front.Pass),
        .depthFailOp = ToVkStencilOp(desc.DepthStencil.Front.DepthFail),
        .compareOp = ToVkCompareOp(desc.DepthStencil.Front.StencilFunc),
        .compareMask = desc.DepthStencil.StencilReadMask,
        .writeMask = desc.DepthStencil.StencilWriteMask
    };

    VkStencilOpState backState = {
        .failOp = ToVkStencilOp(desc.DepthStencil.Back.Fail),
        .passOp = ToVkStencilOp(desc.DepthStencil.Back.Pass),
        .depthFailOp = ToVkStencilOp(desc.DepthStencil.Back.DepthFail),
        .compareOp = ToVkCompareOp(desc.DepthStencil.Back.StencilFunc),
        .compareMask = desc.DepthStencil.StencilReadMask,
        .writeMask = desc.DepthStencil.StencilWriteMask
    };

    VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = desc.DepthStencil.DepthEnable,
        .depthWriteEnable = desc.DepthStencil.DepthWriteEnable,
        .depthCompareOp = ToVkCompareOp(desc.DepthStencil.DepthCompare),
        .depthBoundsTestEnable = false,
        .stencilTestEnable = desc.DepthStencil.StencilEnable,
        .front = frontState,
        .back = backState,
        .minDepthBounds = 0.0f,
        .maxDepthBounds = 1.0f
    };

    std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachments;
    for (auto attachment : desc.Blend.ColorAttachments) {
        VkPipelineColorBlendAttachmentState colorBlendAttachment = {
            .blendEnable = attachment.BlendEnable,
            .srcColorBlendFactor = ToVkBlendFactor(attachment.SrcColorBlend),
            .dstColorBlendFactor = ToVkBlendFactor(attachment.DstColorBlend),
            .colorBlendOp = ToVkBlendOp(attachment.ColorBlend),
            .srcAlphaBlendFactor = ToVkBlendFactor(attachment.SrcAlphaBlend),
            .dstAlphaBlendFactor = ToVkBlendFactor(attachment.DstAlphaBlend),
            .alphaBlendOp = ToVkBlendOp(attachment.AlphaBlend),
            .colorWriteMask = ToVkColorWriteMask(attachment.ColorWriteMask)
        };
        colorBlendAttachments.push_back(colorBlendAttachment);
    }

    VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = desc.Blend.LogicOpEnable,
        .logicOp = ToVkLogicOp(desc.Blend.Logic),
        .attachmentCount = (uint32_t)colorBlendAttachments.size(),
        .pAttachments = colorBlendAttachments.data()
    };

    std::vector<VkFormat> colorAttachmentFormats;
    for (auto format : desc.ColorFormats) {
        colorAttachmentFormats.push_back(ToVkFormat(format));
    }

    VkPipelineRenderingCreateInfo renderingCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = (uint32_t)colorAttachmentFormats.size(),
        .pColorAttachmentFormats = colorAttachmentFormats.data(),
        .depthAttachmentFormat = ToVkFormat(desc.DepthStencilFormat),
        .stencilAttachmentFormat = HasStencilAspect(desc.DepthStencilFormat) ? ToVkFormat(desc.DepthStencilFormat) : VK_FORMAT_UNDEFINED
    };

    VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &renderingCreateInfo,
        .stageCount = (uint32_t)shaderStages.size(),
        .pStages = shaderStages.data(),
        .pVertexInputState = &vertexInputStateCreateInfo,
        .pInputAssemblyState = &inputAssemblyStateCreateInfo,
        .pTessellationState = &tessellationStateCreateInfo,
        .pViewportState = &viewportStateCreateInfo,
        .pRasterizationState = &rasterizationStateCreateInfo,
        .pMultisampleState = &multisampleStateCreateInfo,
        .pDepthStencilState = &depthStencilStateCreateInfo,
        .pColorBlendState = &colorBlendStateCreateInfo,
        .pDynamicState = &dynamicStateCreateInfo,
        .layout = m_Layout,
    };

    vkCreateGraphicsPipelines(m_Device->GetVkDevice(), nullptr,
        1, &graphicsPipelineCreateInfo, nullptr, &m_Pipeline);

    if (vertexShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), vertexShader, nullptr);
    }

    if (geometryShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), geometryShader, nullptr);
    }

    if (fragmentShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), fragmentShader, nullptr);
    }
}

void VulkanPipelineState::CreateComputePipeline(const ComputePipelineDesc& desc) {
    VkShaderModule computeShader = nullptr;

    VkShaderModuleCreateInfo shaderModuleCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = desc.ComputeShader.Size,
        .pCode = (uint32_t*)desc.ComputeShader.Data,
    };
    vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, &computeShader);

    VkPipelineShaderStageCreateInfo shaderStage = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_COMPUTE_BIT,
        .module = computeShader,
        .pName = "main"
    };
    VkComputePipelineCreateInfo computePipelineCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .stage = shaderStage,
        .layout = m_Layout
    };

    vkCreateComputePipelines(m_Device->GetVkDevice(), nullptr, 1, &computePipelineCreateInfo, nullptr, &m_Pipeline);

    if (computeShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), computeShader, nullptr);
    }
}

} // vk