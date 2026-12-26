// A constellation line, or with Streak 1 a shooting star (bright at the head, fading behind).
float across = saturate(1.0 - abs(UV.y - 0.5) * 2.0);
float ends = saturate(min(UV.x, 1.0 - UV.x) * 14.0);
float tail = lerp(1.0, UV.x * UV.x * UV.x, Streak);
float3 colour = lerp(float3(1.0, 0.70, 0.32), float3(0.75, 0.85, 1.0), Streak);
return colour * across * sqrt(across) * ends * tail * Opacity * 0.22 * EngineBrightness;
