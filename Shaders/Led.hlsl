// Trough ice: scratched along the ride, frosted near the top, faint bands every 5 m. UV0 = (length along the
// cross-section, s), UV1.x = height above the floor, all in metres.
float2 Du = abs(ddx(UV)), Dv = abs(ddy(UV));
float Px = max(Du.x, Dv.x), Ps = max(Du.y, Dv.y);
float3 Big = SjezdNoise(UV / float2(0.9, 3.5));
float3 Mid = SjezdNoise(UV / float2(0.35, 1.1) + 13.3);
float3 Scratch = SjezdNoise(float2(UV.x / 0.018, UV.y / 1.7));
float3 Groove = SjezdNoise(float2(UV.x / 0.07, UV.y / 6.0) + 51.0);
float FineOn = SjezdFade(0.018, Px), GrooveOn = SjezdFade(0.07, Px);

float2 Slope = Big.yz * float2(0.035, 0.03) + Mid.yz * float2(0.02, 0.015) * SjezdFade(0.35, Px);
Slope.x += Scratch.y * 0.05 * FineOn + Groove.y * 0.05 * GrooveOn;

float3 C = lerp(float3(0.42, 0.60, 0.74), float3(0.62, 0.76, 0.85), Big.x * 0.6 + Mid.x * 0.4);
C += (Scratch.x - 0.5) * 0.14 * FineOn + (Groove.x - 0.5) * 0.16 * GrooveOn;
// runner tracks worn into the floor
float Track = exp(-pow((abs(UV.x) - 0.24) / 0.035, 2.0)) * SjezdFade(0.12, Px);
C = lerp(C, float3(0.30, 0.47, 0.62), Track * 0.45);
// bands across, for the sense of speed
C *= 1.0 - 0.13 * step(0.5, frac(UV.y / 10.0)) * SjezdFade(10.0, Ps);
// hoarfrost gathers high on the wall
float Frost = saturate((UV1.x - 0.35) * 0.9) * smoothstep(0.35, 0.75, Mid.x * 0.6 + Big.x * 0.4);
C = lerp(C, float3(0.84, 0.88, 0.93), Frost * 0.75);
// blue dye along both edges of the floor, red clock and finish lines
float Edge = 1.0 - smoothstep(0.02, 0.03 + Px, abs(abs(UV.x) - 0.66));
C = lerp(C, float3(0.05, 0.20, 0.62), Edge * 0.55);
float Line = 1.0 - smoothstep(0.22, 0.27 + Ps, min(abs(UV.y - Lines.x), abs(UV.y - Lines.y)));
C = lerp(C, float3(0.70, 0.02, 0.012), Line);
C *= lerp(1.0, Mask.g, 0.5);

Roughness = lerp(0.15 + 0.16 * Mid.x + 0.12 * Scratch.x * FineOn, 0.65, Frost);
Normal = normalize(float3(-Slope, 1.0));
return C;
