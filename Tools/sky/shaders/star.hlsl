// One star on its little card. UV is the card's, Color/Brightness/Phase come per star. Mirrored in preview.py.
//CLOUDS
float r = length(UV - 0.5) * 2.0;
float shape = exp(-r * r * 9.0) + 0.10 * exp(-r * 3.5) * saturate(Brightness - 0.6);
shape *= saturate((1.0 - r) * 4.0);
float h = D.z;
float clearAir = smoothstep(-0.01, 0.30, h);
float shimmer = 1.0 + Twinkle * (1.0 - 0.6 * saturate(h)) * sin(Time * (2.2 + Phase * 4.0) + Phase * 61.0) * sin(Time * 1.3 + Phase * 17.0);
float behindMoon = step(cos(radians(MoonDiameter * 0.52)), dot(D, MoonDir));
float3 warm = lerp(float3(1.0, 0.62, 0.38), float3(1, 1, 1), smoothstep(0.0, 0.35, h));
return Color * warm * shape * Brightness * clearAir * shimmer * saturate(1.0 - cover * 1.1) * (1.0 - behindMoon) * StarFade * EngineBrightness;
