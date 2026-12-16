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

float CalculateShadowFactor(float3 position, float3 normal) {
    float3 lightSpacePosition = mul(LightBuffer.SpaceMatrix, float4(position, 1.0)).xyz;
    float currentDepth = clamp(lightSpacePosition.z, 0.0, 1.0);
    lightSpacePosition = lightSpacePosition * 0.5 + 0.5;
    lightSpacePosition.y = 1.0 - lightSpacePosition.y;

    float shadow = 0.0;
    float bias = max(0.05 * (1.0 - dot(normal, normalize(LightBuffer.Directional))), 0.005);

    float width;
    float height;
    ShadowMap.GetDimensions(width, height);
    float2 texelSize = float2(1.0 / width, 1.0 / height);
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float pcfDepth = ShadowMap.Sample(ShadowMapSampler, lightSpacePosition.xy + float2(x, y) * texelSize);
            shadow += currentDepth - bias < pcfDepth ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    return shadow;
}

[shader("fragment")]
float4 main(Input input) : SV_Target {
    float3 diffuse = Diffuse.Sample(Sampler, input.UV).xyz;

    float angle = max(0.0, dot(normalize(input.Normal), normalize(LightBuffer.Directional)));
    float3 lightColor = float3(0.05, 0.05, 0.05) * angle;

    float shadow = CalculateShadowFactor(input.WorldPosition, normalize(input.Normal));
    return float4((diffuse * AMBIENT + lightColor * shadow), 1.0);
}