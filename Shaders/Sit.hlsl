// Safety net: 10 cm mesh, a coverage value once the threads are thinner than a pixel. UV0 = (s, height) in metres.
float2 W = max(abs(ddx(UV)), abs(ddy(UV)));
float2 G = abs(frac(UV / 0.1) - 0.5) * 0.1; // distance from the middle of a cell
float2 T = smoothstep(0.042 - W, 0.042 + W, G);
float Threads = max(T.x, T.y);
float Far = saturate(max(W.x, W.y) / 0.05 - 0.4);
float Rope = step(1.93, UV.y) + step(UV.y, 0.05);
return saturate(max(lerp(Threads, 0.34, Far), Rope));
