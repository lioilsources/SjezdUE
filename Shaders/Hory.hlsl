// Far ridges: snow on gentle faces, rock on steep ones, forest low in the valley. UV0 = metres, UV1.y = height in metres.
float P = max(length(ddx(UV)), length(ddy(UV)));
float2 Slope = 0, Q = UV / 210.0;
float2x2 Turn = float2x2(0.80, 0.60, -0.60, 0.80), Back = float2x2(1, 0, 0, 1);
float Sum = 0, Amp = 0.5, Period = 210.0;
for (int I = 0; I < 6; ++I)
{
	float3 N = SjezdNoise(Q + I * 17.3);
	float K = Amp * SjezdFade(Period, P);
	Sum += (N.x - 0.5) * K;
	Slope += mul(N.yz, Back) * K;
	Q = mul(Turn, Q) * 2.07;
	Back = mul(Turn, Back);
	Amp *= 0.55;
	Period /= 2.07;
}
float Steep = Up + Sum * 0.60;
float Snow = smoothstep(0.74, 0.84, Steep);
float3 Rock = lerp(float3(0.10, 0.10, 0.115), float3(0.24, 0.23, 0.235), saturate(Sum + 0.5));
float3 C = lerp(Rock, float3(0.84, 0.87, 0.92), Snow);
// forest up to a ragged tree line, thinner towards it
float Low = saturate((TreeLine - UV1.y - Sum * 420.0) / 260.0);
float Trees = smoothstep(0.0, 0.30, Low * 0.75 + Sum * 0.55 - 0.12) * smoothstep(0.55, 0.72, Up);
C = lerp(C, float3(0.050, 0.075, 0.075), Trees * 0.82);
Normal = normalize(float3(-Slope * lerp(0.75, 0.38, Snow), 1.0));
return C;
