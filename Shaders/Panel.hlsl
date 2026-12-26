// Roof panes: milky plastic, thicker at the frame, patches of snow. UV0 = (0 at the lip .. 1 at the ridge, s in metres).
float Bar = abs(frac(UV.y / 2.0) - 0.5) * 2.0;
float Snow = smoothstep(0.52, 0.72, SjezdNoise(float2(UV.x * 5.0, UV.y / 1.6)).x) * smoothstep(0.15, 0.6, UV.x);
Color = lerp(float3(0.30, 0.44, 0.58), float3(0.66, 0.74, 0.84), Snow);
return saturate(0.30 + 0.25 * smoothstep(0.88, 0.97, Bar) + 0.50 * Snow);
