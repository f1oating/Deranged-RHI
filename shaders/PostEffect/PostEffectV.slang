import "Structures.slang";

struct Input {
    float3 Position : POSITION;
    float2 UV : TEXCOORD;
};

struct Output {
    float4 Position : SV_Position;
    float2 UV : TEXCOORD;
}

[shader("vertex")]
Output main(Input input) {
    Output output;
    output.Position = float4(input.Position, 1.0);
    output.UV = input.UV;

    return output;
}