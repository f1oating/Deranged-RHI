//
// Created by alan on 18/09/2026.
//

#include "Render/Renderer.h"
#include <cstring>
#include "ShaderCompiler.h"
#include "Render/RenderGraph.h"

MeshRenderer::MeshRenderer(Device* device) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();

    CreateCBuffers();
    CreateSampler();
    CreatePipelines();
}

MeshRenderer::~MeshRenderer() {
    if (m_TransformCBuffer) delete m_TransformCBuffer;
    if (m_LightCBuffer) delete m_LightCBuffer;
    if (m_CameraCBuffer) delete m_CameraCBuffer;
    if (m_Sampler) delete m_Sampler;

    if (m_MeshSR) delete m_MeshSR;
    if (m_MeshDepthSR) delete m_MeshDepthSR;
    if (m_MeshDebugTBNSR) delete m_MeshDebugTBNSR;
    if (m_MeshDebugNormalMapSR) delete m_MeshDebugNormalMapSR;

    if (m_MeshPS) delete m_MeshPS;
    if (m_MeshDepthPS) delete m_MeshDepthPS;
    if (m_MeshDebugTBNPS) delete m_MeshDebugTBNPS;
    if (m_MeshDebugNormalMapPS) delete m_MeshDebugNormalMapPS;
}

void MeshRenderer::RenderColor(std::vector<Model*>& models, Camera* camera, double elapsedTime) {
    m_Queue->SetGraphicsPipelineState(m_MeshPS);

    for (auto* model : models) {
        for (int i = 0; i < model->GetNumMeshes(); i++) {
            Mesh mesh = model->GetMesh(i);

            m_Queue->SetVertexBuffer(mesh.Vertex);
            m_Queue->SetIndexBuffer(mesh.Index);

            Transform transform{};
            transform.World = SYSTEM_FIX_MATRIX * model->GetWorldMatrix();
            transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * model->GetWorldMatrix()));
            transform.View = camera->GetViewMatrix();
            transform.Projection = camera->GetProjectionMatrix();

            void* transformCBufferPtr = m_TransformCBuffer->Map();
            memcpy(transformCBufferPtr, &transform, sizeof(Transform));

            Light light{};
            light.Directional = transform.TransInvWorld * glm::vec4(cos(elapsedTime), 0.0f, sin(elapsedTime), 1.0f);
            void* lightCBufferPtr = m_LightCBuffer->Map();
            memcpy(lightCBufferPtr, &light, sizeof(Light));

            glm::vec3 cameraPos = SYSTEM_FIX_MATRIX * glm::vec4(camera->GetPosition(), 1.0f);
            void* cameraCBufferPtr = m_CameraCBuffer->Map();
            memcpy(cameraCBufferPtr, &cameraPos, sizeof(glm::vec3));

            m_MeshSR->Set("TransformBuffer", m_TransformCBuffer);
            m_MeshSR->Set("LightBuffer", m_LightCBuffer);
            m_MeshSR->Set("CameraBuffer", m_CameraCBuffer);

            Material material = model->GetMaterial(mesh.MaterialIndex);
            m_MeshSR->Set("Albedo", material.Diffuse->GetSRV());
            m_MeshSR->Set("Normal", material.Normal->GetSRV());
            m_MeshSR->Set("Roughness", material.Roughness->GetSRV());
            m_MeshSR->Set("Metallic", material.Metallic->GetSRV());
            m_MeshSR->Set("AO", material.AO->GetSRV());

            m_MeshSR->Set("Sampler", m_Sampler);

            m_Queue->SetShaderResources(m_MeshSR);

            m_Queue->DrawIndexedInstanced(mesh.NumIndices);
        }
    }
}

void MeshRenderer::RenderDepth(std::vector<Model*>& models, double elapsedTime) {
    m_Queue->SetGraphicsPipelineState(m_MeshDepthPS);

    for (auto* model : models) {
        for (int i = 0; i < model->GetNumMeshes(); i++) {
            Mesh mesh = model->GetMesh(i);

            m_Queue->SetVertexBuffer(mesh.Vertex);
            m_Queue->SetIndexBuffer(mesh.Index);

            glm::vec3 lightPos = glm::vec3(cos(elapsedTime), 0.0f, sin(elapsedTime));

            Transform transform{};
            transform.World = SYSTEM_FIX_MATRIX * model->GetWorldMatrix();
            transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * model->GetWorldMatrix()));
            transform.View = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            transform.Projection = glm::ortho(-64.0f, 64.0f, -64.0f, 64.0f, 0.1f, 100.0f);

            void* transformCBufferPtr = m_TransformCBuffer->Map();
            memcpy(transformCBufferPtr, &transform, sizeof(Transform));

            m_MeshDepthSR->Set("TransformBuffer", m_TransformCBuffer);

            m_Queue->SetShaderResources(m_MeshDepthSR);

            m_Queue->DrawIndexedInstanced(mesh.NumIndices);
        }
    }
}

void MeshRenderer::RenderDebugTBN(std::vector<Model*>& models, Camera* camera) {
    m_Queue->SetGraphicsPipelineState(m_MeshDebugTBNPS);

    for (auto* model : models) {
        for (int i = 0; i < model->GetNumMeshes(); i++) {
            Mesh mesh = model->GetMesh(i);

            m_Queue->SetVertexBuffer(mesh.Vertex);
            m_Queue->SetIndexBuffer(mesh.Index);

            Transform transform{};
            transform.World = SYSTEM_FIX_MATRIX * model->GetWorldMatrix();
            transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * model->GetWorldMatrix()));
            transform.View = camera->GetViewMatrix();
            transform.Projection = camera->GetProjectionMatrix();

            void* transformCBufferPtr = m_TransformCBuffer->Map();
            memcpy(transformCBufferPtr, &transform, sizeof(Transform));

            m_MeshDebugTBNSR->Set("TransformBuffer", m_TransformCBuffer);

            m_Queue->SetShaderResources(m_MeshDebugTBNSR);

            m_Queue->DrawIndexedInstanced(mesh.NumIndices);
        }
    }
}

void MeshRenderer::RenderDebugNormalMap(std::vector<Model*>& models, Camera* camera) {
    m_Queue->SetGraphicsPipelineState(m_MeshDebugNormalMapPS);

    for (auto* model : models) {
        for (int i = 0; i < model->GetNumMeshes(); i++) {
            Mesh mesh = model->GetMesh(i);

            m_Queue->SetVertexBuffer(mesh.Vertex);
            m_Queue->SetIndexBuffer(mesh.Index);

            Transform transform{};
            transform.World = SYSTEM_FIX_MATRIX * model->GetWorldMatrix();
            transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * model->GetWorldMatrix()));
            transform.View = camera->GetViewMatrix();
            transform.Projection = camera->GetProjectionMatrix();

            void* transformCBufferPtr = m_TransformCBuffer->Map();
            memcpy(transformCBufferPtr, &transform, sizeof(Transform));

            m_MeshDebugNormalMapSR->Set("TransformBuffer", m_TransformCBuffer);

            Material material = model->GetMaterial(mesh.MaterialIndex);
            m_MeshDebugNormalMapSR->Set("Normal", material.Normal->GetSRV());
            m_MeshDebugNormalMapSR->Set("Sampler", m_Sampler);

            m_Queue->SetShaderResources(m_MeshDebugNormalMapSR);

            m_Queue->DrawIndexedInstanced(mesh.NumIndices);
        }
    }
}

void MeshRenderer::CreateCBuffers() {
    BufferDesc transformCBufferDesc = {
        .Size = sizeof(Transform),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_TransformCBuffer = m_Device->CreateBuffer(transformCBufferDesc);

    BufferDesc lightCBufferDesc = {
        .Size = sizeof(Light),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_LightCBuffer = m_Device->CreateBuffer(lightCBufferDesc);

    BufferDesc cameraCBufferDesc = {
        .Size = sizeof(glm::vec3),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_CameraCBuffer = m_Device->CreateBuffer(cameraCBufferDesc);
}

void MeshRenderer::CreateSampler() {
    SamplerDesc samplerDesc = {};
    m_Sampler = m_Device->CreateSampler(samplerDesc);
}

void MeshRenderer::CreatePipelines() {
    {
        auto vertexSource = ShaderCompiler::CompileShader("Mesh/MeshV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Mesh/MeshF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "TransformBuffer" },
                { "Albedo" },
                { "Normal" },
                { "Roughness" },
                { "Metallic" },
                { "AO" },
                { "Sampler" },
                { "LightBuffer" },
                { "CameraBuffer" },
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 },
                { "TANGENT", ValueType::Float3 },
                { "BITANGENT", ValueType::Float3 },
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_MeshPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_MeshSR = m_MeshPS->CreateShaderResourceBinding();
    }
    {
        auto vertexSource = ShaderCompiler::CompileShader("Mesh/MeshV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "TransformBuffer" },
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 },
                { "TANGENT", ValueType::Float3 },
                { "BITANGENT", ValueType::Float3 },
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = {},
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_MeshDepthPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_MeshDepthSR = m_MeshDepthPS->CreateShaderResourceBinding();
    }
    {
        auto vertexSource = ShaderCompiler::CompileShader("Mesh/DebugNTB/DebugNTBV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto geometrySource = ShaderCompiler::CompileShader("Mesh/DebugNTB/DebugNTBG.slang");
        Shader geometryShader{
            .Data = geometrySource.data(),
            .Size = geometrySource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Mesh/DebugNTB/DebugNTBF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "TransformBuffer" },
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 },
                { "TANGENT", ValueType::Float3 },
                { "BITANGENT", ValueType::Float3 },
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .GeometryShader = geometryShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_MeshDebugTBNPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_MeshDebugTBNSR = m_MeshDebugTBNPS->CreateShaderResourceBinding();
    }
    {
        auto vertexSource = ShaderCompiler::CompileShader("Mesh/DebugNormalMap/DebugNormalMapV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto geometrySource = ShaderCompiler::CompileShader("Mesh/DebugNormalMap/DebugNormalMapG.slang");
        Shader geometryShader{
            .Data = geometrySource.data(),
            .Size = geometrySource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Mesh/DebugNormalMap/DebugNormalMapF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "TransformBuffer" },
                { "Normal" },
                { "Sampler" },
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 },
                { "TANGENT", ValueType::Float3 },
                { "BITANGENT", ValueType::Float3 },
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .GeometryShader = geometryShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_MeshDebugNormalMapPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_MeshDebugTBNSR = m_MeshDebugNormalMapPS->CreateShaderResourceBinding();
    }
}

TerrainRenderer::TerrainRenderer(Device* device) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();

    CreateCBuffers();
    CreateSampler();
    CreatePipelines();
}

TerrainRenderer::~TerrainRenderer() {
    if (m_TransformCBuffer) delete m_TransformCBuffer;
    if (m_LightCBuffer) delete m_LightCBuffer;
    if (m_Sampler) delete m_Sampler;

    if (m_TerrainSR) delete m_TerrainSR;
    if (m_TerrainDepthSR) delete m_TerrainDepthSR;
    if (m_TerrainDebugNormalSR) delete m_TerrainDebugNormalSR;

    if (m_TerrainPS) delete m_TerrainPS;
    if (m_TerrainDepthPS) delete m_TerrainDepthPS;
    if (m_TerrainDebugNormalPS) delete m_TerrainDebugNormalPS;
}

void TerrainRenderer::RenderColor(Terrain* terrain, Camera* camera, double elapsedTime) {
    m_Queue->SetGraphicsPipelineState(m_TerrainPS);

    Mesh mesh = terrain->GetMesh();

    m_Queue->SetVertexBuffer(mesh.Vertex);
    m_Queue->SetIndexBuffer(mesh.Index);

    Transform transform{};
    transform.World = SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix();
    transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix()));
    transform.View = camera->GetViewMatrix();
    transform.Projection = camera->GetProjectionMatrix();

    void* transformCBufferPtr = m_TransformCBuffer->Map();
    memcpy(transformCBufferPtr, &transform, sizeof(Transform));

    Light light{};
    light.Directional = transform.TransInvWorld * glm::vec4(cos(elapsedTime), 0.0f, sin(elapsedTime), 1.0f);
    void* lightCBufferPtr = m_LightCBuffer->Map();
    memcpy(lightCBufferPtr, &light, sizeof(Light));

    m_TerrainSR->Set("TransformBuffer", m_TransformCBuffer);
    m_TerrainSR->Set("LightBuffer", m_LightCBuffer);

    m_TerrainSR->Set("Diffuse", terrain->GetTexture()->GetSRV());
    m_TerrainSR->Set("Sampler", m_Sampler);

    m_Queue->SetShaderResources(m_TerrainSR);

    m_Queue->DrawIndexedInstanced(mesh.NumIndices);
}

void TerrainRenderer::RenderDepth(Terrain* terrain, double elapsedTime) {
    m_Queue->SetGraphicsPipelineState(m_TerrainDepthPS);

    Mesh mesh = terrain->GetMesh();

    m_Queue->SetVertexBuffer(mesh.Vertex);
    m_Queue->SetIndexBuffer(mesh.Index);

    glm::vec3 lightPos = glm::vec3(cos(elapsedTime), 0.0f, sin(elapsedTime));

    Transform transform{};
    transform.World = SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix();
    transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix()));
    transform.View = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    transform.Projection = glm::ortho(-64.0f, 64.0f, -64.0f, 64.0f, 0.1f, 100.0f);

    void* transformCBufferPtr = m_TransformCBuffer->Map();
    memcpy(transformCBufferPtr, &transform, sizeof(Transform));

    m_TerrainDepthSR->Set("TransformBuffer", m_TransformCBuffer);

    m_Queue->SetShaderResources(m_TerrainDepthSR);

    m_Queue->DrawIndexedInstanced(mesh.NumIndices);
}

void TerrainRenderer::RenderDebugNormals(Terrain* terrain, Camera* camera) {
    m_Queue->SetGraphicsPipelineState(m_TerrainDebugNormalPS);

    Mesh mesh = terrain->GetMesh();

    m_Queue->SetVertexBuffer(mesh.Vertex);
    m_Queue->SetIndexBuffer(mesh.Index);

    Transform transform{};
    transform.World = SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix();
    transform.TransInvWorld = glm::transpose(glm::inverse(SYSTEM_FIX_MATRIX * terrain->GetWorldMatrix()));
    transform.View = camera->GetViewMatrix();
    transform.Projection = camera->GetProjectionMatrix();

    void* transformCBufferPtr = m_TransformCBuffer->Map();
    memcpy(transformCBufferPtr, &transform, sizeof(Transform));

    m_TerrainDebugNormalSR->Set("TransformBuffer", m_TransformCBuffer);

    m_Queue->SetShaderResources(m_TerrainDebugNormalSR);

    m_Queue->DrawIndexedInstanced(mesh.NumIndices);
}

void TerrainRenderer::CreateCBuffers() {
    BufferDesc transformCBufferDesc = {
        .Size = sizeof(Transform),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_TransformCBuffer = m_Device->CreateBuffer(transformCBufferDesc);

    BufferDesc lightCBufferDesc = {
        .Size = sizeof(Light),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_LightCBuffer = m_Device->CreateBuffer(lightCBufferDesc);
}

void TerrainRenderer::CreateSampler() {
    SamplerDesc samplerDesc = {};
    m_Sampler = m_Device->CreateSampler(samplerDesc);
}

void TerrainRenderer::CreatePipelines() {
    {
        auto vertexSource = ShaderCompiler::CompileShader("Terrain/TerrainV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                      { "TransformBuffer" },
                }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 }
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = {},
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_TerrainDepthPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_TerrainDepthSR = m_TerrainDepthPS->CreateShaderResourceBinding();
    }
    {
        auto vertexSource = ShaderCompiler::CompileShader("Terrain/TerrainV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Terrain/TerrainF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                  { "TransformBuffer" },
                  { "LightBuffer" },
                  { "Diffuse" },
                  { "Sampler" },
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 }
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_TerrainPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_TerrainSR = m_TerrainPS->CreateShaderResourceBinding();
    }
    {
        auto vertexSource = ShaderCompiler::CompileShader("Terrain/DebugNormal/DebugNormalV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto geometrySource = ShaderCompiler::CompileShader("Terrain/DebugNormal/DebugNormalG.slang");
        Shader geometryShader{
            .Data = geometrySource.data(),
            .Size = geometrySource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Terrain/DebugNormal/DebugNormalF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                  { "TransformBuffer" }
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 }
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::Less
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .GeometryShader = geometryShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_TerrainDebugNormalPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_TerrainDebugNormalSR = m_TerrainDebugNormalPS->CreateShaderResourceBinding();
    }
}

SkyboxRenderer::SkyboxRenderer(Device* device) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();

    CreateCBuffers();
    CreateSampler();
    CreatePipelines();

    CreateCubeMesh();
}

SkyboxRenderer::~SkyboxRenderer() {
    if (m_TransformCBuffer) delete m_TransformCBuffer;
    if (m_Sampler) delete m_Sampler;

    if (m_SkyboxSR) delete m_SkyboxSR;

    if (m_SkyboxPS) delete m_SkyboxPS;

    if (m_Cube.Vertex) delete m_Cube.Vertex;
    if (m_Cube.Index) delete m_Cube.Index;
}

void SkyboxRenderer::RenderColor(TextureView* skybox, Camera* camera) {
    m_Queue->SetGraphicsPipelineState(m_SkyboxPS);

    m_Queue->SetVertexBuffer(m_Cube.Vertex);
    m_Queue->SetIndexBuffer(m_Cube.Index);

    Transform transform{};
    transform.World = SYSTEM_FIX_MATRIX;
    transform.TransInvWorld = SYSTEM_FIX_MATRIX;
    transform.View = glm::mat4(glm::mat3(camera->GetViewMatrix()));
    transform.Projection = camera->GetProjectionMatrix();

    void* transformCBufferPtr = m_TransformCBuffer->Map();
    memcpy(transformCBufferPtr, &transform, sizeof(transform));

    m_SkyboxSR->Set("TransformBuffer", m_TransformCBuffer);
    m_SkyboxSR->Set("Skybox", skybox);
    m_SkyboxSR->Set("Sampler", m_Sampler);

    m_Queue->SetShaderResources(m_SkyboxSR);

    m_Queue->DrawIndexedInstanced(m_Cube.NumIndices);
}

void SkyboxRenderer::CreateCBuffers() {
    BufferDesc transformCBufferDesc = {
        .Size = sizeof(Transform),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_TransformCBuffer = m_Device->CreateBuffer(transformCBufferDesc);
}

void SkyboxRenderer::CreateSampler() {
    SamplerDesc samplerDesc = {};
    m_Sampler = m_Device->CreateSampler(samplerDesc);
}

void SkyboxRenderer::CreatePipelines() {
    {
        auto vertexSource = ShaderCompiler::CompileShader("Skybox/SkyboxV.slang");
        Shader vertexShader{
            .Data = vertexSource.data(),
            .Size = vertexSource.size()
        };
        auto fragmentSource = ShaderCompiler::CompileShader("Skybox/SkyboxF.slang");
        Shader fragmentShader{
            .Data = fragmentSource.data(),
            .Size = fragmentSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "TransformBuffer" },
                { "Skybox" },
                { "Sampler" }
            }
        };

        VertexInputDesc inputDesc = {
            {
                { "POSITION", ValueType::Float3 },
                { "TEXCOORD", ValueType::Float2 },
                { "NORMAL", ValueType::Float3 } }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        DepthStencilDesc depthStencilStateDesc = {
            .DepthEnable = true,
            .DepthWriteEnable = true,
            .DepthCompare = CompareOp::LessOrEqual
        };

        GraphicsPipelineDesc pipelineDesc = {
            .VertexShader = vertexShader,
            .FragmentShader = fragmentShader,
            .ResourceLayout = resourceLayout,
            .VertexInput = inputDesc,
            .DepthStencil = depthStencilStateDesc,
            .Blend = blendDesc,
            .ColorFormats = { TextureFormat::R16G16B16A16_FLOAT },
            .DepthStencilFormat = TextureFormat::D32_FLOAT,
            .PrimitiveTopology = Topology::TriangleList
        };

        m_SkyboxPS = m_Device->CreateGraphicsPipelineState(pipelineDesc);
        m_SkyboxSR = m_SkyboxPS->CreateShaderResourceBinding();
    }
}

void SkyboxRenderer::CreateCubeMesh() {
    glm::f32 x = 1.0f / 2.0f;
    glm::f32 y = 1.0f / 2.0f;
    glm::f32 z = 1.0f / 2.0f;

    glm::vec3 a0 = glm::vec3(+x, +y, +z);
    glm::vec3 a1 = glm::vec3(-x, +y, +z);
    glm::vec3 a2 = glm::vec3(-x, -y, +z);
    glm::vec3 a3 = glm::vec3(+x, -y, +z);
    glm::vec3 a4 = glm::vec3(+x, +y, -z);
    glm::vec3 a5 = glm::vec3(-x, +y, -z);
    glm::vec3 a6 = glm::vec3(-x, -y, -z);
    glm::vec3 a7 = glm::vec3(+x, -y, -z);

    glm::vec3 verts[] = {
        a1, a2, a3, a3, a0, a1,
        a2, a6, a7, a7, a3, a2,
        a6, a5, a4, a4, a7, a6,
        a5, a1, a0, a0, a4, a5,
        a0, a3, a7, a7, a4, a0,
        a5, a6, a2, a2, a1, a5
    };

    glm::vec2 texc[] = {
        glm::vec2(0,1), glm::vec2(0,0), glm::vec2(1,0), glm::vec2(1,0), glm::vec2(1,1), glm::vec2(0,1),
        glm::vec2(0,1), glm::vec2(0,0), glm::vec2(1,0), glm::vec2(1,0), glm::vec2(1,1), glm::vec2(0,1),
        glm::vec2(1,0), glm::vec2(1,1), glm::vec2(0,1), glm::vec2(0,1), glm::vec2(0,0), glm::vec2(1,0),
        glm::vec2(0,1), glm::vec2(0,0), glm::vec2(1,0), glm::vec2(1,0), glm::vec2(1,1), glm::vec2(0,1),
        glm::vec2(0,0), glm::vec2(1,0), glm::vec2(1,1), glm::vec2(1,1), glm::vec2(0,1), glm::vec2(0,0),
        glm::vec2(1,1), glm::vec2(0,1), glm::vec2(0,0), glm::vec2(0,0), glm::vec2(1,0), glm::vec2(1,1),
    };

    glm::vec3 norm[36];

    for (int i = 0; i < 36; i += 3)
    {
        glm::vec3 normal = glm::normalize(
            glm::cross(
                glm::vec3(verts[i + 1]) - glm::vec3(verts[i]),
                glm::vec3(verts[i + 2]) - glm::vec3(verts[i])));

        norm[i] = normal;
        norm[i + 1] = normal;
        norm[i + 2] = normal;
    }

    float vertices[36 * 8];
    for (int i = 0; i < 36; i++)
    {
        vertices[i * 8 + 0] = verts[i].x;
        vertices[i * 8 + 1] = verts[i].y;
        vertices[i * 8 + 2] = verts[i].z;

        vertices[i * 8 + 3] = texc[i].x;
        vertices[i * 8 + 4] = texc[i].y;

        vertices[i * 8 + 5] = norm[i].x;
        vertices[i * 8 + 6] = norm[i].y;
        vertices[i * 8 + 7] = norm[i].z;
    }


    BufferDesc vertexDesc = {
        .Size = sizeof(vertices),
        .BindFlags = BUFFER_BIND_VERTEX | BUFFER_BIND_TRANSFER_DST,
        .Stride = sizeof(VertexPositionTextureNormal),
        .Usage = BufferUsage::Default
    };

    uint32_t indices[] = {
        0, 1, 2, 3, 4, 5,
        6, 7, 8, 9, 10, 11,
        12, 13, 14, 15, 16, 17,
        18, 19, 20, 21, 22, 23,
        24, 25, 26, 27, 28, 29,
        30, 31, 32, 33, 34, 35,
    };

    BufferDesc indexDesc = {
        .Size = sizeof(indices),
        .BindFlags = BUFFER_BIND_INDEX | BUFFER_BIND_TRANSFER_DST,
        .Usage = BufferUsage::Default
    };

    m_Cube.Vertex = m_Device->CreateBuffer(vertexDesc);
    m_Cube.Index = m_Device->CreateBuffer(indexDesc);
    m_Cube.NumIndices = sizeof(indices) / sizeof(uint32_t);

    m_Queue->CopyToBuffer(m_Cube.Vertex, sizeof(vertices), vertices);
    m_Queue->CopyToBuffer(m_Cube.Index, sizeof(indices), indices);

    m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_VERTEX_INPUT,
    { { m_Cube.Vertex, ACCESS_TRANSFER_WRITE, ACCESS_VERTEX_READ } }, {});
    m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_INDEX_INPUT,
    { { m_Cube.Index, ACCESS_TRANSFER_WRITE, ACCESS_INDEX_READ } }, {});
}

PostEffectRenderer::PostEffectRenderer(Device* device) {
    m_Device = device;
    m_Queue = m_Device->GetCommandQueue();

    CreateCBuffers();
    CreatePipelines();
}

PostEffectRenderer::~PostEffectRenderer() {
    if (m_ExposureCBuffer) delete m_ExposureCBuffer;

    if (m_PostEffectSR) delete m_PostEffectSR;

    if (m_PostEffectPS) delete m_PostEffectPS;
}

void PostEffectRenderer::RenderToCompositeBuffer(Texture* colorbuffer, Texture* compositebuffer) {
    m_Queue->SetComputePipelineState(m_PostEffectPS);

    float exposure = 1.0f;
    void* exposureCBufferPtr = m_ExposureCBuffer->Map();
    memcpy(exposureCBufferPtr, &exposure, sizeof(float));

    m_PostEffectSR->Set("ExposureBuffer", m_ExposureCBuffer);
    m_PostEffectSR->Set("Color", colorbuffer->GetSRV());
    m_PostEffectSR->Set("Composite", compositebuffer->GetUAV());

    m_Queue->SetShaderResources(m_PostEffectSR, false);

    m_Queue->Dispatch(colorbuffer->GetDesc().Width, colorbuffer->GetDesc().Height, 1);
}

void PostEffectRenderer::CreateCBuffers() {
    BufferDesc exposureCBufferDesc = {
        .Size = sizeof(float),
        .BindFlags = BUFFER_BIND_UNIFORM,
        .Usage = BufferUsage::Dynamic
    };
    m_ExposureCBuffer = m_Device->CreateBuffer(exposureCBufferDesc);
}

void PostEffectRenderer::CreatePipelines() {
    {
        auto computeSource = ShaderCompiler::CompileShader("PostEffect/PostEffectC.slang");
        Shader computeShader{
            .Data = computeSource.data(),
            .Size = computeSource.size()
        };

        ResourceLayoutDesc resourceLayout = {
            .Resources = {
                { "ExposureBuffer" },
                { "Color" },
                { "Composite" }
            }
        };

        BlendDesc blendDesc = {
            .ColorAttachments = { {} }
        };

        ComputePipelineDesc pipelineDesc = {
            .ComputeShader = computeShader,
            .ResourceLayout = resourceLayout
        };

        m_PostEffectPS = m_Device->CreateComputePipelineState(pipelineDesc);
        m_PostEffectSR = m_PostEffectPS->CreateShaderResourceBinding();
    }
}