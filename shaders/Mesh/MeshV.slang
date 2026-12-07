import "Structures.slang";

struct Input {
    float3 Position : POSITION;
    float2 UV : TEXCOORD;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
    float3 Bitangent : BITANGENT;
};

struct Output {
    float4 Position : SV_Position;
    float3 WorldPosition : POSITION;
    float2 UV : TEXCOORD;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
    float3 Bitangent : BITANGENT;
}

[vk::binding(0, 0)]
ConstantBuffer<Transform> TransformBuffer : register(b0);

[shader("vertex")]
Output main(Input input) {
    float4x4 worldView = mul(TransformBuffer.View, TransformBuffer.World);
    float4x4 worldViewProjection = mul(TransformBuffer.Projection, worldView);

    Output output;

    output.Position = mul(worldViewProjection, float4(input.Position, 1.0));
    output.WorldPosition = mul(TransformBuffer.World, float4(input.Position, 1.0)).xyz;
    output.UV = input.UV;

    output.Normal = mul(float3x3(TransformBuffer.TransInvWorld), input.Normal);
    output.Tangent = mul(float3x3(TransformBuffer.TransInvWorld), input.Tangent);
    output.Bitangent = mul(float3x3(TransformBuffer.TransInvWorld), input.Bitangent);

    return output;
}