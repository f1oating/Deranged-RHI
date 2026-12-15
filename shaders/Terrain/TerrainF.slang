import "Structures.slang";

static const float3 AMBIENT = float3(0.3, 0.3, 0.3);

struct Input {
    float4 Position : SV_Position;
    float3 WorldPosition : POSITION;
    float2 UV : TEXCOORD;
    float3 Normal : NORMAL;
}

[vk::binding(1, 0)]
Texture2D<float> ShadowMap : register(t0);

[vk::binding(2, 0)]
Texture2D<float4> Diffuse : register(t1);

[vk::binding(3, 0)]
SamplerState ShadowMapSampler : register(s0);

[vk::binding(4, 0)]
SamplerState Sampler : register(s1);

[vk::binding(5, 0)]
ConstantBuffer<Light> LightBuffer : register(b1);

float CalculateShadowFactor(float3 position) {
    float3 lightSpacePosition = mul(LightBuffer.SpaceMatrix, float4(position, 1.0)).xyz;
    float currentDepth = lightSpacePosition.z;
    lightSpacePosition = lightSpacePosition * 0.5 + 0.5;
    lightSpacePosition.y = 1.0 - lightSpacePosition.y;

    float depth = ShadowMap.Sample(ShadowMapSampler, lightSpacePosition.xy);

    return depth + 0.005 > currentDepth ? 1.0f : 0.0f;
}

[shader("fragment")]
float4 main(Input input) : SV_Target {
    float3 diffuse = Diffuse.Sample(Sampler, input.UV).xyz;

    float angle = max(0.0, dot(normalize(input.Normal), normalize(LightBuffer.Directional)));
    float3 lightColor = float3(0.05, 0.05, 0.05) * angle;

    return float4((diffuse * AMBIENT + lightColor) * CalculateShadowFactor(input.WorldPosition), 1.0);
}