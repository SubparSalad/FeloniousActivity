// The night sky behind the stars: Milky Way, glows, Moon and clouds. Mirrored in preview.py.
// D = world direction (Z up), Q = the same direction in the celestial frame, N = north, E = east.
//CLOUDS
const float TAU = 6.2831853;
float2 uv = float2(frac(0.5 - atan2(-Q.y, Q.x) / TAU), 0.5 - asin(clamp(Q.z, -1.0, 1.0)) / (TAU * 0.5));
float h = D.z;
float clearAir = 0.12 + 0.88 * smoothstep(-0.02, 0.40, h);  // haze near the horizon
float3 col = lerp(float3(0.0050, 0.0075, 0.0160), float3(0.0006, 0.0011, 0.0036), saturate(h * 1.6));
float3 milky = MilkyWay.SampleLevel(MilkyWaySampler, uv, 0).rgb;
col += milky * 0.09 * MilkyWayBrightness * clearAir * lerp(float3(1.0, 0.72, 0.5), float3(1, 1, 1), smoothstep(0.0, 0.45, h));
float low = exp(-max(h, 0.0) * 8.0);
col += float3(0.070, 0.030, 0.010) * CityGlow * low;

// The Moon.
float theta = acos(clamp(dot(D, MoonDir), -1.0, 1.0));
float R = radians(MoonDiameter * 0.5);
float3 mRight = normalize(cross(float3(0, 0, 1), MoonDir));  // Unreal is left-handed: up x forward = right
float3 mUp = cross(MoonDir, mRight);
float3 sun = SunDir - MoonDir * dot(SunDir, MoonDir);
float2 side = normalize(float2(dot(sun, mRight), dot(sun, mUp)) + 1e-5);
float cosPhase = 2.0 * MoonLit - 1.0;
float3 L = float3(side * sqrt(1.0 - cosPhase * cosPhase), cosPhase);
float disc = 0.0;
float3 moon = 0.0;
// Which mip of the 2048-wide Moon maps suits its size on screen.
float mip = log2(max(fwidth(theta) / R * 2048.0 / (TAU * 0.5), 1.0));
if (theta < R * 1.05)
{
    float2 xy = float2(dot(D, mRight), dot(D, mUp)) / sin(R);
    float r2 = dot(xy, xy);
    disc = saturate((1.0 - sqrt(r2)) * 40.0);
    float3 n = float3(xy, sqrt(max(1.0 - r2, 0.0)));
    float lon = atan2(n.x, n.z), lat = asin(clamp(n.y, -1.0, 1.0));
    float2 muv = float2(0.5 + lon / TAU, 0.5 - lat / (TAU * 0.5));
    float3 albedo = MoonColor.SampleLevel(MoonColorSampler, muv, mip).rgb;
    float3 t = MoonNormal.SampleLevel(MoonNormalSampler, muv, mip).rgb * 2.0 - 1.0;
    float3 east = float3(cos(lon), 0, -sin(lon));
    float3 north = float3(-sin(lat) * sin(lon), cos(lat), -sin(lat) * cos(lon));
    float3 bumped = normalize(east * t.x + north * t.y + n * t.z);
    float mu0 = saturate(dot(bumped, L)) * smoothstep(-0.06, 0.10, dot(n, L));
    float lit = 2.0 * mu0 / (mu0 + max(n.z, 0.06));
    moon = albedo * (lit * 1.25 * MoonBrightness + float3(0.020, 0.028, 0.045));  // earthshine
    col = lerp(col, moon * (0.35 + 0.65 * clearAir), disc);
}
float glow = MoonBrightness * (0.25 + 0.75 * MoonLit);
col += float3(0.55, 0.66, 0.9) * glow * (0.050 * exp(-max(theta - R, 0.0) / 0.020) + 0.010 * exp(-theta / 0.14)) * (1.0 - disc);

// Clouds in front of it all: dark, lit orange from the street and silver near the Moon.
float nearMoon = pow(saturate(dot(D, MoonDir)), 24.0);
float3 cloud = float3(0.0045, 0.0060, 0.0100) + float3(0.055, 0.024, 0.009) * CityGlow * low
             + float3(0.11, 0.13, 0.18) * glow * nearMoon * (1.0 - cover * 0.6);
col = lerp(col, cloud, cover);
col *= EngineBrightness;  // the night has units of its own

// Twilight and day, in screen values, so turning the night up can't burn the day out.
float sunUp = SunDir.z;
float day = smoothstep(-0.20, 0.06, sunUp);
if (day > 0.0)
{
    float up = saturate(h);
    float sunSide = saturate(dot(normalize(D.xy + 1e-5), normalize(SunDir.xy + 1e-5)));
    float dusk = exp(-pow((sunUp - 0.01) / 0.13, 2.0));
    float high = smoothstep(-0.02, 0.45, sunUp);
    float3 zenith = lerp(float3(0.012, 0.022, 0.070), float3(0.070, 0.180, 0.460), high);
    float3 horizon = lerp(float3(0.085, 0.075, 0.140), float3(0.420, 0.530, 0.690), high);
    float3 sky = lerp(zenith, horizon, pow(1.0 - up, 4.0));
    sky += float3(0.20, 0.06, 0.09) * dusk * exp(-up * 2.5) * (1.0 - 0.6 * sunSide);              // rose belt
    sky += float3(0.80, 0.24, 0.04) * dusk * exp(-up * 7.0) * (0.12 + 0.88 * sunSide * sunSide * sunSide);  // fire under the Sun
    float s = acos(clamp(dot(D, SunDir), -1.0, 1.0));
    float3 sunColour = lerp(float3(1.0, 0.36, 0.08), float3(1.0, 0.95, 0.86), smoothstep(0.0, 0.35, sunUp));
    float risen = smoothstep(-0.06, 0.02, sunUp);
    sky += sunColour * risen * (0.35 * exp(-s / 0.05) + 0.10 * exp(-s / 0.35));
    sky += sunColour * risen * 14.0 * smoothstep(0.013, 0.010, s) * step(0.0, h) * (1.0 - smoothstep(0.55, 0.80, CloudCover));  // the disc
    // A covered sky is flat and gray, the more so the less gets through.
    float overcast = smoothstep(0.55, 0.92, CloudCover);
    float grey = dot(sky, float3(0.3, 0.6, 0.1));
    sky = lerp(sky, grey * float3(0.85, 0.92, 1.05) * 0.75, overcast * 0.8);
    float3 lit = lerp(float3(0.60, 0.62, 0.66), float3(0.17, 0.18, 0.21), overcast) * (0.12 + 0.88 * smoothstep(-0.10, 0.30, sunUp));
    lit += float3(0.75, 0.27, 0.08) * dusk * (0.15 + 0.85 * sunSide) * (1.0 - overcast) * 0.7;     // lit from below
    lit += sunColour * risen * 0.45 * exp(-s / 0.22) * (1.0 - overcast);
    // Thick cloud has darker bellies.
    lit *= 1.0 - 0.35 * smoothstep(0.45, 0.85, cover) * (0.4 + 0.6 * overcast);
    // Under a lid of cloud the sky is mottled, not one flat gray.
    float2 lid = D.xy / (max(D.z, 0.0) + 0.3) * 0.16 + float2(1.0, 0.37) * CloudSpeed * Time;
    float mottle = Clouds.Sample(CloudsSampler, lid).r * 0.7 + Clouds.Sample(CloudsSampler, lid * 2.7).g * 0.3;
    sky *= lerp(1.0, 0.55 + 0.95 * mottle, overcast);
    lit *= lerp(1.0, 0.55 + 0.95 * mottle, overcast);
    sky = lerp(sky, lit, cover);
    sky += moon * 0.22 * disc * (1.0 - cover);  // the Moon by daylight
    sky = lerp(horizon * 0.25, sky, smoothstep(-0.12, 0.0, h));
    col = lerp(col * (1.0 - day), sky, day);
}
// Rare sights: an aurora in the north, a comet, a satellite, a rainbow.
float night = 1.0 - day;
float open_ = (1.0 - cover) * night;
if (Aurora * open_ > 0.0)
{
    float north = saturate(dot(normalize(D.xy + 1e-5), normalize(NorthDir.xy + 1e-5)));
    float az = atan2(D.y, D.x);
    float wave = 0.5 * sin(az * 9.0 + Time * 0.13) + 0.3 * sin(az * 23.0 - Time * 0.21) + 0.4 * sin(az * 4.0 + Time * 0.05);
    float base = 0.13 + 0.05 * wave;  // the curtain's lower edge
    float band = smoothstep(base - 0.035, base + 0.02, h) * exp(-max(h - base, 0.0) * 5.5);
    // Three uneven sets of rays, so the curtain doesn't look like a picket fence.
    float rays = 0.68 + 0.16 * sin(az * 140.0 + wave * 7.0 + Time * 0.5) + 0.12 * sin(az * 83.0 - wave * 11.0 - Time * 0.31)
               + 0.10 * sin(az * 37.0 + wave * 3.0 + Time * 0.17);
    float3 tint = lerp(float3(0.06, 0.55, 0.22), float3(0.28, 0.06, 0.34), saturate((h - base) * 4.0));
    col += tint * band * rays * north * north * north * Aurora * open_;
}
if (Comet * open_ > 0.0)
{
    float3 away = -normalize(SunDir - CometDir * dot(SunDir, CometDir));  // the tail points from the Sun
    float along = dot(D - CometDir, away);
    float across = length(D - CometDir - away * along);
    float head = acos(clamp(dot(D, CometDir), -1.0, 1.0));
    float tail = step(0.0, along) * exp(-pow(across / (0.002 + along * 0.11), 2.0)) * saturate(1.0 - along / 0.22);
    col += float3(0.55, 0.68, 0.85) * (tail * 0.30 + exp(-head / 0.0035) * 0.9) * Comet * open_ * step(0.5, dot(D, CometDir));
}
if (open_ > 0.0)
{
    float sat = acos(clamp(dot(D, SatelliteDir), -1.0, 1.0));
    col += float3(0.9, 0.92, 1.0) * smoothstep(0.0022, 0.0008, sat) * 0.7 * open_;
}
if (Rainbow * day > 0.0)
{
    float from = degrees(acos(clamp(dot(D, -SunDir), -1.0, 1.0)));  // 40 to 42.5 degrees round the Sun's opposite
    float k = (from - 40.0) / 2.6;
    float3 bow = float3(smoothstep(0.35, 0.75, k) + 0.35 * smoothstep(0.25, 0.0, k),
                        saturate(1.0 - abs(k - 0.5) * 2.4), 1.0 - smoothstep(0.25, 0.65, k));
    col += bow * smoothstep(0.0, 0.2, k) * smoothstep(1.0, 0.8, k) * 0.16 * Rainbow * day * smoothstep(0.0, 0.05, h);
}
// Fog swallows the horizon first; thick, it takes the whole sky.
if (Fog > 0.0)
{
    float3 mist = lerp(float3(0.026, 0.026, 0.034) + float3(0.05, 0.022, 0.008) * CityGlow, float3(0.40, 0.43, 0.47), day);
    col = lerp(col, mist, saturate(Fog * lerp(1.0, 0.6, saturate(h * 1.6))));
}
// Rain: three curtains of falling streaks, the far ones finer and slower. Drawn on the sky, so it
// shows out of doors and through windows and never falls inside a room.
if (Rain > 0.0)
{
    float az = atan2(D.y, D.x) / TAU;
    float el = D.z / max(length(D.xy), 0.12);
    float streak = 0.0;
    for (int k = 0; k < 3; k++)
    {
        float2 p = float2((az + el * (Wind - 0.2) * 0.02) * (240.0 + 170.0 * k),
                          el * (9.0 + 6.0 * k) + Time * (11.0 - 2.0 * k));
        p.y += frac(sin(floor(p.x) * 91.7) * 4375.85);  // so neighbouring columns don't fall in step
        float2 cell = floor(p), f = frac(p);
        float r = frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
        streak += step(1.0 - 0.45 * Rain, r) * saturate(1.0 - abs(f.x - 0.5) * 5.0) * f.y * (1.0 - f.y) * 4.0
                  * (1.0 - 0.25 * k);
    }
    col += (col * 0.45 + float3(0.020, 0.024, 0.034)) * streak * saturate(1.3 - abs(D.z) * 1.4);
}
// Lightning lights the cloud from inside.
col += float3(0.55, 0.60, 0.85) * Flash * (0.06 + cover * 0.9) * smoothstep(-0.02, 0.05, h);
float3 ground = float3(0.002, 0.002, 0.0025) * EngineBrightness;
return lerp(ground, col, smoothstep(-0.25, 0.0, h));
