//
// Created by alan on 13/11/2026.
//

#include "Render/Scene.h"
#include <glm/gtc/matrix_transform.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "ThirdParty/stb_image.h"
#include <string>

Model::Model(const char* path, Device* device, CommandQueue* queue) {
    m_Device = device;
    m_Queue = queue;

    LoadModel(path);
}

Model::~Model() {
    for (auto material : m_Materials) {
        if (material.Diffuse) delete material.Diffuse;
        if (material.Normal) delete material.Normal;
        if (material.Roughness) delete material.Roughness;
        if (material.Metallic) delete material.Metallic;
        if (material.AO) delete material.AO;
    }
    m_Materials.clear();
    for (auto mesh : m_Meshes) {
        if (mesh.Vertex) delete mesh.Vertex;
        if (mesh.Index) delete mesh.Index;
    }
    m_Meshes.clear();
}

glm::mat4 Model::GetWorldMatrix() {
    glm::mat4 worldMatrix = glm::mat4(1.0f);
    worldMatrix = glm::translate(worldMatrix, m_Position);
    worldMatrix = glm::scale(worldMatrix, m_Scale);
    return worldMatrix;
}

void Model::LoadModel(const char* path) {
    Assimp::Importer importer;

    const aiScene* aiScene = importer.ReadFile(path, aiProcess_FlipUVs | aiProcess_CalcTangentSpace |
        aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_MakeLeftHanded);

    for (int materialIndex = 0; materialIndex < 1; ++materialIndex) {
        aiMaterial* aiMaterial = aiScene->mMaterials[materialIndex];
        Material material{};

        aiString path;
        aiMaterial->Get(AI_MATKEY_TEXTURE_DIFFUSE(0), path);

        if (true) {
            int width, height, channels;
            std::string fullPath = std::string("resources/models/sharp-boulder2-albedo.png");
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            unsigned char* loadedData = stbi_load(fullPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);

            TextureDesc textureDesc = {
                .Width = (uint32_t)width,
                .Height = (uint32_t)height,
                .ArrayLayers = 1,
                .Format = TextureFormat::R8G8B8A8_SRGB,
                .BindFlags = TEXTURE_BIND_TRANSFER_DST | TEXTURE_BIND_SHADER_RESOURCE
            };
            material.Diffuse = m_Device->CreateTexture(textureDesc);

            m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
            {}, { { material.Diffuse, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

            m_Queue->CopyToTexture(material.Diffuse, width * height * 4, loadedData, { 0, 1 });

            stbi_image_free(loadedData);

            m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
            {}, { { material.Diffuse, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
        }

        aiMaterial->Get(AI_MATKEY_TEXTURE_NORMALS(0), path);

        if (true) {
            int width, height, channels;
            std::string fullPath = std::string("resources/models/sharp-boulder2-normal_ogl.png");
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            unsigned char* loadedData = stbi_load(fullPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);

            TextureDesc textureDesc = {
                .Width = (uint32_t)width,
                .Height = (uint32_t)height,
                .ArrayLayers = 1,
                .BindFlags = TEXTURE_BIND_TRANSFER_DST | TEXTURE_BIND_SHADER_RESOURCE
            };
            material.Normal = m_Device->CreateTexture(textureDesc);

            m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
            {}, { { material.Normal, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

            m_Queue->CopyToTexture(material.Normal, width * height * 4, loadedData, { 0, 1 });

            stbi_image_free(loadedData);

            m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
            {}, { { material.Normal, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
        }

        if (true) {
            int width, height, channels;
            std::string fullPath = std::string("resources/models/sharp-boulder2-roughness.png");
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            unsigned char* loadedData = stbi_load(fullPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);

            TextureDesc textureDesc = {
                .Width = (uint32_t)width,
                .Height = (uint32_t)height,
                .ArrayLayers = 1,
                .BindFlags = TEXTURE_BIND_TRANSFER_DST | TEXTURE_BIND_SHADER_RESOURCE
            };
            material.Roughness = m_Device->CreateTexture(textureDesc);

            m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
            {}, { { material.Roughness, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

            m_Queue->CopyToTexture(material.Roughness, width * height * 4, loadedData, { 0, 1 });

            stbi_image_free(loadedData);

            m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
            {}, { { material.Roughness, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
        }

        if (true) {
            int width, height, channels;
            std::string fullPath = std::string("resources/models/sharp-boulder2-metallic.png");
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            unsigned char* loadedData = stbi_load(fullPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);

            TextureDesc textureDesc = {
                .Width = (uint32_t)width,
                .Height = (uint32_t)height,
                .ArrayLayers = 1,
                .BindFlags = TEXTURE_BIND_TRANSFER_DST | TEXTURE_BIND_SHADER_RESOURCE
            };
            material.Metallic = m_Device->CreateTexture(textureDesc);

            m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
            {}, { { material.Metallic, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

            m_Queue->CopyToTexture(material.Metallic, width * height * 4, loadedData, { 0, 1 });

            stbi_image_free(loadedData);

            m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
            {}, { { material.Metallic, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
        }

        if (true) {
            int width, height, channels;
            std::string fullPath = std::string("resources/models/sharp-boulder2-ao.png");
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            unsigned char* loadedData = stbi_load(fullPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);

            TextureDesc textureDesc = {
                .Width = (uint32_t)width,
                .Height = (uint32_t)height,
                .ArrayLayers = 1,
                .BindFlags = TEXTURE_BIND_TRANSFER_DST | TEXTURE_BIND_SHADER_RESOURCE
            };
            material.AO = m_Device->CreateTexture(textureDesc);

            m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
            {}, { { material.AO, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

            m_Queue->CopyToTexture(material.AO, width * height * 4, loadedData, { 0, 1 });

            stbi_image_free(loadedData);

            m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
            {}, { { material.AO, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
        }

        m_Materials.push_back(material);
    }

    for (int meshIndex = 0; meshIndex < aiScene->mNumMeshes; meshIndex++) {
        aiMesh* aiMesh = aiScene->mMeshes[meshIndex];

        std::vector<VertexPositionTextureTBN> vertices;
        std::vector<uint32_t> indices;

        for (uint32_t i = 0; i < aiMesh->mNumVertices; ++i) {
            VertexPositionTextureTBN vertex{};

            vertex.Position = { aiMesh->mVertices[i].x, aiMesh->mVertices[i].y, aiMesh->mVertices[i].z };
            vertex.UV = { aiMesh->mTextureCoords[0][i].x, aiMesh->mTextureCoords[0][i].y };
            vertex.Normal = { aiMesh->mNormals[i].x, aiMesh->mNormals[i].y, aiMesh->mNormals[i].z };
            vertex.Tangent = { aiMesh->mTangents[i].x, aiMesh->mTangents[i].y, aiMesh->mTangents[i].z };
            vertex.Bitangent = { aiMesh->mBitangents[i].x, aiMesh->mBitangents[i].y, aiMesh->mBitangents[i].z };

            vertices.push_back(vertex);
        }

        for (uint32_t i = 0; i < aiMesh->mNumFaces; ++i) {
            aiFace face = aiMesh->mFaces[i];
            for (uint32_t j = 0; j < face.mNumIndices; ++j) {
                indices.push_back(face.mIndices[j]);
            }
        }

        BufferDesc vertexDesc = {
            .Size = vertices.size() * sizeof(VertexPositionTextureTBN),
            .BindFlags = BUFFER_BIND_VERTEX | BUFFER_BIND_TRANSFER_DST,
            .Stride = sizeof(VertexPositionTextureTBN),
        };

        BufferDesc indexDesc = {
            .Size = indices.size() * sizeof(uint32_t),
            .BindFlags = BUFFER_BIND_INDEX | BUFFER_BIND_TRANSFER_DST,
        };

        Mesh mesh{};
        mesh.Vertex = m_Device->CreateBuffer(vertexDesc);
        mesh.Index = m_Device->CreateBuffer(indexDesc);
        mesh.MaterialIndex = 0;
        mesh.NumIndices = indices.size();

        m_Queue->CopyToBuffer(mesh.Vertex, vertices.size() * sizeof(VertexPositionTextureTBN), vertices.data());
        m_Queue->CopyToBuffer(mesh.Index, indices.size() * sizeof(uint32_t), indices.data());

        m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_VERTEX_INPUT,
        { { mesh.Vertex, ACCESS_TRANSFER_WRITE, ACCESS_VERTEX_READ } }, {});
        m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_INDEX_INPUT,
        { { mesh.Index, ACCESS_TRANSFER_WRITE, ACCESS_INDEX_READ } }, {});

        m_Meshes.push_back(mesh);
    }
}

Terrain::Terrain(const char* path, Device* device, CommandQueue* queue) {
    m_Device = device;
    m_Queue = queue;

    GenerateFromHeightMap(path);
}

Terrain::~Terrain() {
    if (m_Texture) delete m_Texture;
    if (m_Mesh.Vertex) delete m_Mesh.Vertex;
    if (m_Mesh.Index) delete m_Mesh.Index;
}

glm::mat4 Terrain::GetWorldMatrix() {
    glm::mat4 worldMatrix = glm::mat4(1.0f);
    worldMatrix = glm::translate(worldMatrix, m_Position);
    worldMatrix = glm::scale(worldMatrix, m_Scale);
    return worldMatrix;
}

void Terrain::GenerateFromHeightMap(const char* path) {
    int width, height, nChannels;
    unsigned char* data = stbi_load(path, &width, &height, &nChannels, STBI_default);

    std::vector<VertexPositionTextureNormal> vertices;
    std::vector<uint32_t> indices;

    for (int x = 0; x < width; x++) {
        for (int y = 0; y < height; y++) {
            uint32_t texelIndex = (x + y * width) * nChannels;
            unsigned char texelData = data[texelIndex];

            VertexPositionTextureNormal vert{};
            vert.Position.x = -width / 2 + x;
            vert.Position.y = texelData * (64.0f / 256.0f) - 16.0f;
            vert.Position.z = -height / 2 + y;
            vert.UV.x = (float)x / (float)(width % 32);
            vert.UV.y = (float)y / (float)(height % 32);

            float hl = data[(std::max(0, x - 1) + y * width) * nChannels];
            float hr = data[(std::min(x + 1, width) + y * width) * nChannels];
            float hd = data[(x + std::min(y + 1, height) * width) * nChannels];
            float hu = data[(x + std::max(0, y - 1) * width) * nChannels];

            glm::vec3 normal{};
            normal.x = hl - hr;
            normal.y = 2.0f;
            normal.z = hd - hu;
            normal = glm::normalize(normal);
            vert.Normal = normal;

            vertices.push_back(vert);
        }
    }

    for (int x = 0; x < width - 1; x++) {
        for (int y = 0; y < height - 1; y++) {
            indices.push_back(x + y * width);
            indices.push_back(x + 1 + y * width);
            indices.push_back(x + (y + 1) * width);
            indices.push_back(x + 1 + y * width);
            indices.push_back(x + 1 + (y + 1) * width);
            indices.push_back(x + (y + 1) * width);
        }
    }

    stbi_image_free(data);

    BufferDesc vbDesc = {
        .Size = vertices.size() * sizeof(VertexPositionTextureNormal),
        .BindFlags = BUFFER_BIND_VERTEX | BUFFER_BIND_TRANSFER_DST,
        .Stride = sizeof(VertexPositionTextureNormal)
    };

    BufferDesc ibDesc = {
        .Size = indices.size() * sizeof(uint32_t),
        .BindFlags = BUFFER_BIND_INDEX | BUFFER_BIND_TRANSFER_DST,
    };

    data = stbi_load("resources/ground.jpg", &width, &height, &nChannels, 4);

    TextureDesc texDesc = {
        .Width = (uint32_t)width,
        .Height = (uint32_t)height,
        .Format = TextureFormat::R8G8B8A8_SRGB
    };

    m_Mesh.Vertex = m_Device->CreateBuffer(vbDesc);
    m_Mesh.Index = m_Device->CreateBuffer(ibDesc);
    m_Mesh.NumIndices = indices.size();
    m_Texture = m_Device->CreateTexture(texDesc);

    m_Queue->Barrier(PIPELINE_STAGE_NONE, PIPELINE_STAGE_TRANSFER,
    {}, { { m_Texture, TextureLayout::TransferDST, ACCESS_NONE, ACCESS_TRANSFER_WRITE } });

    m_Queue->CopyToTexture(m_Texture, width * height * 4, data, { 0, 1 });
    m_Queue->CopyToBuffer(m_Mesh.Vertex, vertices.size() * sizeof(VertexPositionTextureNormal), vertices.data());
    m_Queue->CopyToBuffer(m_Mesh.Index, indices.size() * sizeof(uint32_t), indices.data());

    m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_FRAGMENT_SHADER,
    {}, { { m_Texture, TextureLayout::ShaderResource, ACCESS_TRANSFER_WRITE, ACCESS_SHADER_READ } });
    m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_VERTEX_INPUT,
    { { m_Mesh.Vertex, ACCESS_TRANSFER_WRITE, ACCESS_VERTEX_READ } }, {});
    m_Queue->Barrier(PIPELINE_STAGE_TRANSFER, PIPELINE_STAGE_INDEX_INPUT,
    { { m_Mesh.Index, ACCESS_TRANSFER_WRITE, ACCESS_INDEX_READ } }, {});
}