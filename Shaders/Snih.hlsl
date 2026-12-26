// Groomed snow, ice plates, deep snow and painted lines, all from UV0 = (u, s), UV1 = (inside the edge, off the
// racing line) in metres and the vertex colours R = ice, B = deep snow, A = jump lip.
float2 Du = abs(ddx(UV)), Dv = abs(ddy(UV));
float Px = max(Du.x, Dv.x), Ps = max(Du.y, Dv.y), P = max(Px, Ps);
float Deep = saturate(Mask.b), Groomed = 1.0 - smoothstep(0.02, 0.35, Deep);
float2 Slope = 0; // height gradient (du, ds)

// big shapes: gentle mounds everywhere, lumps in the deep snow
float3 Big = SjezdNoise(UV / 7.0);
float3 Mid = SjezdNoise(UV / 1.3 + 31.7);
float3 Fine = SjezdNoise(UV / 0.17 + 7.1);
float3 Grain = SjezdNoise(UV / 0.035);
Slope += Big.yz * lerp(0.17, 0.22, Deep);
Slope += Mid.yz * lerp(0.17, 0.20, Deep) * SjezdFade(1.3, P);
Slope += Fine.yz * lerp(0.10, 0.13, Deep) * SjezdFade(0.17, P);
Slope += Grain.yz * 0.05 * SjezdFade(0.035, P);

// racing line: polished, rutted across the direction of travel, scratched along it
float Off = UV1.y + (Big.x - 0.5) * 2.0;
float Line = exp(-Off * Off / 7.0) * Groomed;
float Chatter = UV.y / 1.9 + Mid.x * 0.9;
Slope.y += cos(6.2832 * Chatter) * 0.38 * Line * SjezdFade(1.9, Ps);
float3 Scratch = SjezdNoise(float2(UV.x / 0.055, UV.y / 2.6));
float Scratched = Line * SjezdFade(0.055, Px);
Slope.x += Scratch.y * 0.22 * Scratched;

// corduroy of the groomer, worn off on the racing line; every 4.6 m a seam between two passes
float Cord = Groomed * (1.0 - 0.85 * Line) * smoothstep(0.25, 0.6, Mid.x * 0.5 + Big.x * 0.6);
Slope.x += cos(6.2832 * UV.x / 0.04) * 0.42 * Cord * SjezdFade(0.04, Px);
float Lane = (frac(UV.x / 4.6 + 0.5) - 0.5) * 4.6;
float Seam = exp(-Lane * Lane / 0.012) * Groomed * (1.0 - Line) * SjezdFade(0.25, Px);
Slope.x -= Lane * 9.0 * Seam;

// ice plates where the grip falls
float Plate = SjezdNoise(float2(UV.x / 3.0, UV.y / 7.0) + 90.0).x * 0.6 + Mid.x * 0.4;
float Ice = saturate(Mask.r * 3.6) * smoothstep(0.30, 0.52, Plate) * Groomed;
Slope *= lerp(1.0, 0.22, Ice);

float3 C = float3(0.86, 0.885, 0.92);
C *= 1.0 - 0.24 * (1.0 - Big.x) - 0.22 * (1.0 - Mid.x) * SjezdFade(1.3, P);
// passes of the groomer lean the grain to alternate sides
C *= 1.0 + 0.055 * (step(0.5, frac(UV.x / 9.2 + 0.25)) - 0.5) * 2.0 * Groomed * SjezdFade(9.2, Px);
C *= 1.0 - 0.22 * Seam;
C = lerp(C, float3(0.40, 0.53, 0.70), Line * (0.34 + 0.62 * Scratch.x * SjezdFade(0.055, Px)));
C = lerp(C, float3(0.36, 0.52, 0.66), Ice * 0.85);
C *= Mask.g;

// sprayed blue dye: dashes 2 m inside both edges, a band across every jump lip; the red finish line
float Spray = 0.75 + 0.5 * (Mid.x - 0.5) + 0.5 * (Fine.x - 0.5) * SjezdFade(0.17, P);
float Dash = (1.0 - smoothstep(0.10, 0.16 + Px, abs(UV1.x - 2.0))) * step(frac(UV.y / 10.0), 0.5);
float Lip = smoothstep(0.35, 0.65, MaskA);
C = lerp(C, float3(0.03, 0.15, 0.62), saturate(max(Dash, Lip * 0.8) * Spray) * Groomed);
C = lerp(C, float3(0.70, 0.02, 0.012), saturate((1.0 - smoothstep(0.45, 0.55 + Ps, abs(UV.y - Finish))) * Spray * 1.2) * step(0.0, UV1.x));

float Rough = lerp(0.78, 0.50, Line * 0.8);
Rough = lerp(Rough, 0.16, Ice);

// glitter: single crystals turned at random, one cell about a pixel wide at every distance
float Level = exp2(ceil(log2(max(P, 0.004) * 0.8)));
int2 Cell = int2(floor(UV / Level));
float Pick = SjezdHash(Cell + 977);
float Glint = step(0.992, Pick) * (1.0 - Ice) * saturate(1.0 - P / 0.12);
Slope += (float2(SjezdHash(Cell + 13), SjezdHash(Cell + 57)) - 0.5) * 0.9 * Glint;
Rough = lerp(Rough, 0.22, Glint);

Roughness = Rough;
Specular = lerp(lerp(0.25, 0.5, Ice), 0.9, Glint);
Normal = normalize(float3(-Slope, 1.0));
Emissive = 0;
if (ShowMask > 0.5) // tools: which pixels are snow
{
	Emissive = float3(0, 0.6, 0);
	return 0;
}
return C;
