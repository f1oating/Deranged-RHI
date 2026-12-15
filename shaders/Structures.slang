struct Transform {
    float4x4 World;
    float4x4 TransInvWorld;
    float4x4 View;
    float4x4 Projection;
}

struct Light {
    float4x4 SpaceMatrix;
    float3 Directional;
}

struct Camera {
    float3 Position;
}

struct Exposure {
    float Exposure;
}