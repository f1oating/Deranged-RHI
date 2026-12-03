import "Structures.slang";

struct Input {
    float4 Position : SV_Position;
    float2 UV : TEXCOORD;
}

[vk::binding(0, 0)]
Texture2D<float4> Color : register(t0);

[vk::binding(1, 0)]
SamplerState Sampler : register(s0);

[shader("fragment")]
float4 main(Input input) : SV_Target {
    float3 color = Color.Sample(Sampler, input.UV).rgb;
    color = color / (color + 1.0);

    return float4(pow(color, 1.0 / 2.2), 1.0);
}