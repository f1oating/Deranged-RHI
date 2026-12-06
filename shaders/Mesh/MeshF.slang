import "Structures.slang";
import "Mesh/PBR.slang";

static const float3 AMBIENT = float3(0.3, 0.3, 0.3);

struct Input {
    float4 Position : SV_Position;
    float3 WorldPosition : POSITION;
    float2 UV : TEXCOORD;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
    float3 Bitangent : BITANGENT;
}

[vk::binding(0, 0)]
ConstantBuffer<Transform> TransformBuffer : register(b0);

[vk::binding(1, 0)]
Texture2D<float4> Diffuse : register(t0);

[vk::binding(2, 0)]
Texture2D<float4> Normal : register(t1);

[vk::binding(3, 0)]
Texture2D<float4> Roughness : register(t2);

[vk::binding(4, 0)]
Texture2D<float4> Metallic : register(t3);

[vk::binding(5, 0)]
Texture2D<float4> AO : register(t4);

[vk::binding(6, 0)]
SamplerState Sampler : register(s0);

[vk::binding(7, 0)]
ConstantBuffer<Light> LightBuffer : register(b1);

[vk::binding(8, 0)]
ConstantBuffer<Camera> CameraBuffer : register(b2);

float3 GetNormalFromNormalMap(Input input) {
    float3 normal = Normal.Sample(Sampler, input.UV).xyz;
    normal = 2.0 * normal - 1.0;

    input.Normal = normalize(input.Normal);
    input.Tangent = normalize(input.Tangent);
    input.Bitangent = normalize(input.Bitangent);

    normal = normalize(mul(transpose(float3x3(input.Tangent, input.Bitangent, input.Normal)), normal));

    return normal;
}

[shader("fragment")]
float4 main(Input input) : SV_Target {
    float3 normal = GetNormalFromNormalMap(input);
    normal = normalize(mul(float3x3(TransformBuffer.TransInvWorldView), normal));
    float3 diffuse = Diffuse.Sample(Sampler, input.UV).xyz;
    float roughness = Roughness.Sample(Sampler, input.UV).x;
    float metallic = Metallic.Sample(Sampler, input.UV).x;
    float ao = AO.Sample(Sampler, input.UV).x;

    float3 N = normal;
    float4x4 worldView = mul(TransformBuffer.View, TransformBuffer.World);
    float3 V = normalize(mul(worldView, float4(CameraBuffer.Position, 1.0)).xyz - input.WorldPosition);

    float3 F0 = float3(0.04);
    F0 = lerp(F0, diffuse, metallic);

    float3 Lo = float3(0.0);
    float3 L = normalize(LightBuffer.Directional);
    float3 H = normalize(V + L);
    float3 radiance = float3(1.0, 1.0, 1.0) * 5.0;

    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    float3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);

    float3 kS = F;
    float3 kD = float3(1.0) - kS;
    kD *= 1.0 - metallic;

    float3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    float3 specular = numerator / denominator;

    float NdotL = max(dot(N, L), 0.0);
    Lo += (kD * diffuse / PI + specular) * radiance * NdotL;

    float3 ambient = AMBIENT * diffuse * ao;
    float3 color = ambient + Lo;

    return float4(color, 1.0);
}