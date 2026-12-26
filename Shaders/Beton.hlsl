// Concrete shell and supports, from the world position in metres; snow lies on what faces up.
float3 P = Pos / 100.0;
float2 Q = float2(P.x + P.y * 0.6, P.z * 2.0 + P.y * 0.3);
float A = SjezdNoise(Q / 1.7).x, B = SjezdNoise(Q / 0.21 + 9.0).x;
float Streak = SjezdNoise(float2(Q.x / 0.16, P.z / 2.4)).x;
float3 C = float3(0.33, 0.34, 0.35) * (0.72 + 0.34 * A + 0.14 * B - 0.22 * Streak * Streak);
return lerp(C, float3(0.80, 0.83, 0.88), smoothstep(0.55, 0.85, Up));
