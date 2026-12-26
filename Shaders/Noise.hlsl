// Value noise with derivatives; integer hash, because the coordinates reach thousands of cells.
#ifndef SJEZD_NOISE
#define SJEZD_NOISE
float SjezdHash(int2 I)
{
	uint H = uint(I.x + 65536) * 1597334677u ^ uint(I.y + 65536) * 3812015801u;
	H = (H ^ (H >> 15)) * 2246822519u;
	H ^= H >> 13;
	return float(H & 0xffffffu) / 16777215.0;
}
// x = value 0..1, yz = derivatives by P
float3 SjezdNoise(float2 P)
{
	int2 I = int2(floor(P));
	float2 F = P - floor(P);
	float2 U = F * F * (3.0 - 2.0 * F), D = 6.0 * F * (1.0 - F);
	float A = SjezdHash(I), B = SjezdHash(I + int2(1, 0)), C = SjezdHash(I + int2(0, 1)), E = SjezdHash(I + int2(1, 1));
	float K = A - B - C + E;
	return float3(A + (B - A) * U.x + (C - A) * U.y + K * U.x * U.y, D * float2(B - A + K * U.y, C - A + K * U.x));
}
// 1 while a pattern of the given period is wider than two pixels
float SjezdFade(float Period, float Pixel) { return saturate(Period / max(Pixel, 1e-5) * 0.5 - 0.6); }
#endif
