//
// Created by alan on 11/08/2026.
//

#include "Backend/Vulkan/VulkanPipeline.h"
#include "Backend/Vulkan/VulkanDevice.h"
#include <vector>
#include <spirv_reflect.h>
#include "Debug.h"

namespace vk {

VulkanShaderBinding::VulkanShaderBinding(std::string name, int set, int binding, VkDescriptorType type) {
    m_Name = name;
    m_Set = set;
    m_Binding = binding;
    m_Type = type;
}

VulkanShaderBinding::~VulkanShaderBinding() {

}

VulkanGraphicsShaderProgram::VulkanGraphicsShaderProgram(GraphicsShaderProgramDesc desc, VulkanDevice* device) {
    m_Device = device;

    if (desc.VertexShader.Data) {
        CreateShaderModule(desc.VertexShader, &m_VertexShader);
        ReflectShader(desc.VertexShader);
    }
    if (desc.GeometryShader.Data) {
        CreateShaderModule(desc.GeometryShader, &m_GeometryShader);
        ReflectShader(desc.GeometryShader);
    }
    if (desc.FragmentShader.Data) {
        CreateShaderModule(desc.FragmentShader, &m_FragmentShader);
        ReflectShader(desc.FragmentShader);
    }
}

VulkanGraphicsShaderProgram::~VulkanGraphicsShaderProgram() {
    for (auto [name, binding] : m_Bindings) {
        if (binding) {
            delete binding;
        }
    }

    if (m_FragmentShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), m_FragmentShader, nullptr);
    }
    if (m_GeometryShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), m_GeometryShader, nullptr);
    }
    if (m_VertexShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), m_VertexShader, nullptr);
    }
}

ShaderBinding* VulkanGraphicsShaderProgram::GetBindingByName(std::string name) {
    if (m_Bindings.count(name)) {
        return m_Bindings.at(name);
    }

    Debug::Assert(false, std::format("Can not found shader binding - \"{0}\"", name));
}

void VulkanGraphicsShaderProgram::CreateShaderModule(Shader desc, VkShaderModule* module) {
    VkShaderModuleCreateInfo shaderModuleCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = desc.Size,
        .pCode = (uint32_t*)desc.Data,
    };
    vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, module);
}

void VulkanGraphicsShaderProgram::ReflectShader(Shader desc) {
    SpvReflectShaderModule module;
    SpvReflectResult res = spvReflectCreateShaderModule(desc.Size, desc.Data, &module);

    uint32_t setsCount = 0;
    std::vector<SpvReflectDescriptorSet*> sets;
    res = spvReflectEnumerateDescriptorSets(&module, &setsCount, nullptr);
    sets.resize(setsCount);
    spvReflectEnumerateDescriptorSets(&module, &setsCount, sets.data());

    for (int i = 0; i < setsCount; i++) {
        for (int j = 0; j < sets[i]->binding_count; j++) {
            SpvReflectDescriptorBinding* binding = sets[i]->bindings[j];
            m_Bindings.emplace(binding->name, new VulkanShaderBinding(binding->name, binding->set,
                binding->binding, ToVkDescriptorType(binding->descriptor_type)));
        }
    }

    spvReflectDestroyShaderModule(&module);
}

VulkanComputeShaderProgram::VulkanComputeShaderProgram(ComputeShaderProgramDesc desc, VulkanDevice* device) {
    m_Device = device;

    if (desc.ComputeShader.Data) {
        CreateShaderModule(desc.ComputeShader, &m_ComputeShader);
        ReflectShader(desc.ComputeShader);
    }
}

VulkanComputeShaderProgram::~VulkanComputeShaderProgram() {
    for (auto [name, binding] : m_Bindings) {
        if (binding) {
            delete binding;
        }
    }

    if (m_ComputeShader) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), m_ComputeShader, nullptr);
    }
}

ShaderBinding* VulkanComputeShaderProgram::GetBindingByName(std::string name) {
    if (m_Bindings.count(name)) {
        return m_Bindings.at(name);
    }

    Debug::Assert(false, std::format("Can not found shader binding - \"{0}\"", name));
}

void VulkanComputeShaderProgram::CreateShaderModule(Shader desc, VkShaderModule* module) {
    VkShaderModuleCreateInfo shaderModuleCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = desc.Size,
        .pCode = (uint32_t*)desc.Data,
    };
    vkCreateShaderModule(m_Device->GetVkDevice(), &shaderModuleCreateInfo, nullptr, module);
}

void VulkanComputeShaderProgram::ReflectShader(Shader desc) {
    SpvReflectShaderModule module;
    SpvReflectResult res = spvReflectCreateShaderModule(desc.Size, desc.Data, &module);

    uint32_t setsCount = 0;
    std::vector<SpvReflectDescriptorSet*> sets;
    res = spvReflectEnumerateDescriptorSets(&module, &setsCount, nullptr);
    sets.resize(setsCount);
    spvReflectEnumerateDescriptorSets(&module, &setsCount, sets.data());

    for (int i = 0; i < setsCount; i++) {
        for (int j = 0; j < sets[i]->binding_count; j++) {
            SpvReflectDescriptorBinding* binding = sets[i]->bindings[j];
            m_Bindings.emplace(binding->name, new VulkanShaderBinding(binding->name, binding->set,
                binding->binding, ToVkDescriptorType(binding->descriptor_type)));
        }
    }

    spvReflectDestroyShaderModule(&module);
}

VulkanShaderResources::VulkanShaderResources(std::unordered_map<uint32_t, VkDescriptorSetLayout> layouts,
    std::unordered_map<std::string, Descriptor> state) {
    m_DescriptorSetLayouts = layouts;
    m_DescriptorState = state;
}

VulkanShaderResources::~VulkanShaderResources() {

}

void VulkanShaderResources::SetShaderResource(std::string name, Buffer* buffer) {
    VulkanBuffer* vkBuffer = static_cast<VulkanBuffer*>(buffer);

    VkDescriptorBufferInfo bufferInfo = {
        .buffer = vkBuffer->GetVkBuffer(),
        .offset = vkBuffer->GetOffset(),
        .range = vkBuffer->GetDesc().Size
    };

    m_DescriptorState[name].BufferInfo = bufferInfo;
}

void VulkanShaderResources::SetShaderResource(std::string name, TextureView* textureView) {
    VulkanTextureView* vkTextureView = static_cast<VulkanTextureView*>(textureView);

    VkDescriptorImageInfo imageInfo = {
        .imageView = vkTextureView->GetVkImageView(),
        .imageLayout = ToVkImageLayout(vkTextureView->GetVkTexture()->GetLayout())
    };

    m_DescriptorState[name].ImageInfo = imageInfo;
}

void VulkanShaderResources::SetShaderResource(std::string name, Sampler* sampler) {
    VulkanSampler* vkSampler = static_cast<VulkanSampler*>(sampler);

    VkDescriptorImageInfo imageInfo = {
        .sampler = vkSampler->GetVkSampler()
    };

    m_DescriptorState[name].ImageInfo = imageInfo;
}

VulkanGraphicsPipelineState::VulkanGraphicsPipelineState(GraphicsPipelineDesc desc, VulkanDevice* device) {
    m_Device = device;
    m_Desc = desc;

    CreatePipelineLayout();
    CreatePipeline();
}

VulkanGraphicsPipelineState::~VulkanGraphicsPipelineState() {
    if (m_Pipeline && m_Layout) {
        m_Device->ReleaseResource(
            new PipelineStateReleaseResource(m_Device->GetVkDevice(), m_Layout, m_Pipeline));
        m_Device->ReleaseResource(
            new DescriptorSetLayoutReleaseResource(m_Device->GetVkDevice(), m_DescriptorSetLayouts));
    }
}

ShaderResources* VulkanGraphicsPipelineState::CreateShaderResources() {
    return new VulkanShaderResources(m_DescriptorSetLayouts, m_DescriptorState);
}

GraphicsPipelineDesc VulkanGraphicsPipelineState::GetDesc() {
    return m_Desc;
}

void VulkanGraphicsPipelineState::CreatePipelineLayout() {
    std::unordered_map<uint32_t, std::vector<VkDescriptorSetLayoutBinding>> bindings;
    for (auto binding : m_Desc.PipelineLayout.Bindings) {
        VulkanShaderBinding* vkBinding = static_cast<VulkanShaderBinding*>(binding.Binding);

        VkDescriptorSetLayoutBinding descriptorSetLayoutBinding = {
            .binding = (uint32_t)vkBinding->GetBinding(),
            .descriptorType = vkBinding->GetDescriptorType(),
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_ALL,
            .pImmutableSamplers = nullptr
        };

        m_DescriptorState[vkBinding->GetName()] = {
            .Set = (uint32_t)vkBinding->GetSet(),
            .Binding = (uint32_t)vkBinding->GetBinding(),
            .Type = vkBinding->GetDescriptorType()
        };
        bindings[vkBinding->GetSet()].push_back(descriptorSetLayoutBinding);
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

void VulkanGraphicsPipelineState::CreatePipeline() {
    VulkanGraphicsShaderProgram* shaderProgram = static_cast<VulkanGraphicsShaderProgram*>(m_Desc.ShaderProgram);
    std::vector<VkPipelineShaderStageCreateInfo> shaderStages;

    if (shaderProgram->HasVertexShader()) {
        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = shaderProgram->GetVertexShader(),
            .pName = "main"
        };
        shaderStages.push_back(shaderStageCreateInfo);
    }

    if (shaderProgram->HasGeometryShader()) {
        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_GEOMETRY_BIT,
            .module = shaderProgram->GetGeometryShader(),
            .pName = "main"
        };
        shaderStages.push_back(shaderStageCreateInfo);
    }

    if (shaderProgram->HasFragmentShader()) {
        VkPipelineShaderStageCreateInfo shaderStageCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = shaderProgram->GetFragmentShader(),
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
    for (int i = 0; i < m_Desc.VertexInput.InputElements.size(); i++) {
        VkVertexInputAttributeDescription attributeDescription = {
            .location = (uint32_t)i,
            .binding = 0,
            .format = ToVkFormat(m_Desc.VertexInput.InputElements[i].Type),
            .offset = offset
        };
        inputAttributes.push_back(attributeDescription);
        offset += ToSize(m_Desc.VertexInput.InputElements[i].Type);
    }

    VkVertexInputBindingDescription inputBinding = {
        .binding = 0,
        .stride = offset,
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = m_Desc.VertexInput.InputElements.size() ? 1U : 0U,
        .pVertexBindingDescriptions = m_Desc.VertexInput.InputElements.size() ? &inputBinding : nullptr,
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
        .topology = ToVkPrimitiveTopology(m_Desc.PrimitiveTopology),
        .primitiveRestartEnable = false
    };

    VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = m_Desc.Rasterization.DepthBiasClamp > 0.0f,
        .rasterizerDiscardEnable = false,
        .polygonMode = ToVkPolygonMode(m_Desc.Rasterization.Polygon),
        .cullMode = ToVkCullMode(m_Desc.Rasterization.Cull),
        .frontFace = ToVkFrontFace(m_Desc.Rasterization.Face),
        .depthBiasEnable = m_Desc.Rasterization.DepthBiasConstant > 0,
        .depthBiasConstantFactor = m_Desc.Rasterization.DepthBiasConstant,
        .depthBiasClamp = m_Desc.Rasterization.DepthBiasClamp,
        .depthBiasSlopeFactor = m_Desc.Rasterization.DepthBiasSlope,
        .lineWidth = 1.0f,
    };

    VkPipelineTessellationStateCreateInfo tessellationStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO
    };

    VkStencilOpState frontState = {
        .failOp = ToVkStencilOp(m_Desc.DepthStencil.Front.Fail),
        .passOp = ToVkStencilOp(m_Desc.DepthStencil.Front.Pass),
        .depthFailOp = ToVkStencilOp(m_Desc.DepthStencil.Front.DepthFail),
        .compareOp = ToVkCompareOp(m_Desc.DepthStencil.Front.StencilFunc),
        .compareMask = m_Desc.DepthStencil.StencilReadMask,
        .writeMask = m_Desc.DepthStencil.StencilWriteMask
    };

    VkStencilOpState backState = {
        .failOp = ToVkStencilOp(m_Desc.DepthStencil.Back.Fail),
        .passOp = ToVkStencilOp(m_Desc.DepthStencil.Back.Pass),
        .depthFailOp = ToVkStencilOp(m_Desc.DepthStencil.Back.DepthFail),
        .compareOp = ToVkCompareOp(m_Desc.DepthStencil.Back.StencilFunc),
        .compareMask = m_Desc.DepthStencil.StencilReadMask,
        .writeMask = m_Desc.DepthStencil.StencilWriteMask
    };

    VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = m_Desc.DepthStencil.DepthEnable,
        .depthWriteEnable = m_Desc.DepthStencil.DepthWriteEnable,
        .depthCompareOp = ToVkCompareOp(m_Desc.DepthStencil.DepthCompare),
        .depthBoundsTestEnable = false,
        .stencilTestEnable = m_Desc.DepthStencil.StencilEnable,
        .front = frontState,
        .back = backState,
        .minDepthBounds = 0.0f,
        .maxDepthBounds = 1.0f
    };

    std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachments;
    for (auto attachment : m_Desc.Blend.ColorAttachments) {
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
        .logicOpEnable = m_Desc.Blend.LogicOpEnable,
        .logicOp = ToVkLogicOp(m_Desc.Blend.Logic),
        .attachmentCount = (uint32_t)colorBlendAttachments.size(),
        .pAttachments = colorBlendAttachments.data()
    };

    std::vector<VkFormat> colorAttachmentFormats;
    for (auto format : m_Desc.ColorFormats) {
        colorAttachmentFormats.push_back(ToVkFormat(format));
    }

    VkPipelineRenderingCreateInfo renderingCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = (uint32_t)colorAttachmentFormats.size(),
        .pColorAttachmentFormats = colorAttachmentFormats.data(),
        .depthAttachmentFormat = ToVkFormat(m_Desc.DepthStencilFormat),
        .stencilAttachmentFormat = HasStencilAspect(m_Desc.DepthStencilFormat) ? ToVkFormat(m_Desc.DepthStencilFormat) : VK_FORMAT_UNDEFINED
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
}

VulkanComputePipelineState::VulkanComputePipelineState(ComputePipelineDesc desc, VulkanDevice* device) {
    m_Device = device;
    m_Desc = desc;

    CreatePipelineLayout();
    CreatePipeline();
}
VulkanComputePipelineState::~VulkanComputePipelineState() {
    if (m_Pipeline && m_Layout) {
        m_Device->ReleaseResource(
            new PipelineStateReleaseResource(m_Device->GetVkDevice(), m_Layout, m_Pipeline));
        m_Device->ReleaseResource(
            new DescriptorSetLayoutReleaseResource(m_Device->GetVkDevice(), m_DescriptorSetLayouts));
    }
}

ShaderResources* VulkanComputePipelineState::CreateShaderResources() {
    return new VulkanShaderResources(m_DescriptorSetLayouts, m_DescriptorState);
}

ComputePipelineDesc VulkanComputePipelineState::GetDesc() {
    return m_Desc;
}

void VulkanComputePipelineState::CreatePipelineLayout() {
    std::unordered_map<uint32_t, std::vector<VkDescriptorSetLayoutBinding>> bindings;
    for (auto binding : m_Desc.PipelineLayout.Bindings) {
        VulkanShaderBinding* vkBinding = static_cast<VulkanShaderBinding*>(binding.Binding);

        VkDescriptorSetLayoutBinding descriptorSetLayoutBinding = {
            .binding = (uint32_t)vkBinding->GetBinding(),
            .descriptorType = vkBinding->GetDescriptorType(),
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_ALL,
            .pImmutableSamplers = nullptr
        };

        m_DescriptorState[vkBinding->GetName()] = {
            .Set = (uint32_t)vkBinding->GetSet(),
            .Binding = (uint32_t)vkBinding->GetBinding(),
            .Type = vkBinding->GetDescriptorType()
        };
        bindings[vkBinding->GetSet()].push_back(descriptorSetLayoutBinding);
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

void VulkanComputePipelineState::CreatePipeline() {
    VulkanComputeShaderProgram* shaderProgram = static_cast<VulkanComputeShaderProgram*>(m_Desc.ShaderProgram);

    VkPipelineShaderStageCreateInfo shaderStage = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_COMPUTE_BIT,
        .module = shaderProgram->GetComputeShader(),
        .pName = "main"
    };
    VkComputePipelineCreateInfo computePipelineCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .stage = shaderStage,
        .layout = m_Layout
    };

    vkCreateComputePipelines(m_Device->GetVkDevice(), nullptr, 1, &computePipelineCreateInfo, nullptr, &m_Pipeline);
}

} // vk