// Scenery: albedo from the vertex colour, snow where A allows it and the surface faces up.
float Snow = smoothstep(0.35, 0.80, MaskA) * smoothstep(0.05, 0.45, abs(Up));
return lerp(Mask.rgb, float3(0.80, 0.83, 0.88), Snow);
