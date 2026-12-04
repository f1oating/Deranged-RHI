import "Structures.slang";

[vk::binding(0, 0)]
Texture2D<float4> Color : register(t0);

[vk::binding(1, 0)]
RWTexture2D<float4> Swapchain : register(u0);

[vk::binding(2, 0)]
ConstantBuffer<Exposure> ExposureBuffer : register(b0);

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadId : SV_DispatchThreadID)
{
    uint2 texelCoord = threadId.xy;

    float3 color = Color[threadId.xy].rgb;
    color = float3(1.0) - exp(-color * ExposureBuffer.Exposure);

    Swapchain[threadId.xy] = float4(pow(color, 1.0 / 2.2), 1.0);
}