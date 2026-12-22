// The light tracer behind Tools/preview-lighting.py, which builds and runs it for you.
//
// It follows light around the gray-box room the way real light behaves: out of each lamp,
// the sun and the sky, off the walls a few times, and into the eye. It isn't Unreal's
// renderer (Lumen), so it shows how bright things are compared with each other, not what the
// screen will look like exactly. Every surface is matt, and every model is a plain box.
//
// Reads a scene from standard input (see write_scene in the Python script), writes 32-bit
// floats to standard output: the picture's pixels (red, green, blue), or one value for each
// measuring point.
//
// Units: centimeters, candela, lux and candela per square meter, as in Unreal.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

struct Vec {
    double x = 0, y = 0, z = 0;
};
static Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vec operator*(Vec a, Vec b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static Vec operator*(Vec a, double s) { return {a.x * s, a.y * s, a.z * s}; }
static double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static Vec unit(Vec a) { return a * (1.0 / std::sqrt(dot(a, a))); }

static const double Pi = 3.14159265358979323846;

struct Random {
    uint64_t state;
    explicit Random(uint64_t seed) : state(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
    double next() {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return double((state * 0x2545F4914F6CDD1Dull) >> 11) * (1.0 / 9007199254740992.0);
    }
};

struct Box {
    Vec center, half, color, glow;
    double cosYaw = 1, sinYaw = 0;
    int blocksLight = 1;  // 0 for things with Cast Shadow off
};
struct Bulb {
    Vec at, candela;
    double radius = 0, reach = 1000;
};
struct Panel {  // a Rect Light: it shines toward "facing", and "across" and "along" are its two sides
    Vec at, facing, across, along, candela;
    double width = 0, height = 0, reach = 1000, doorAngle = 0, doorLength = 0;
};

static std::vector<Box> boxes;
static std::vector<Bulb> bulbs;
static std::vector<Panel> panels;
static Vec sunFrom, sunLux, skyLow, skyHigh;  // sunFrom points from the room to the sun
static bool sunUp = false;

struct Hit {
    double t = 1e30;
    int box = -1;
    Vec normal;
};

static bool hitBox(const Box& b, Vec o, Vec d, double tMax, double& tHit, Vec& normal) {
    const Vec r = o - b.center;
    const Vec lo{r.x * b.cosYaw + r.y * b.sinYaw, -r.x * b.sinYaw + r.y * b.cosYaw, r.z};
    const Vec ld{d.x * b.cosYaw + d.y * b.sinYaw, -d.x * b.sinYaw + d.y * b.cosYaw, d.z};
    double t0 = -1e30, t1 = 1e30, sign = 1;
    int axis = 0;
    const double O[3] = {lo.x, lo.y, lo.z}, D[3] = {ld.x, ld.y, ld.z}, H[3] = {b.half.x, b.half.y, b.half.z};
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(D[i]) < 1e-12) {
            if (std::fabs(O[i]) > H[i]) return false;
            continue;
        }
        double a = (-H[i] - O[i]) / D[i], c = (H[i] - O[i]) / D[i];
        double s = -1;
        if (a > c) {
            std::swap(a, c);
            s = 1;
        }
        if (a > t0) {
            t0 = a;
            axis = i;
            sign = s;
        }
        t1 = std::min(t1, c);
        if (t0 > t1) return false;
    }
    if (t0 < 1e-4 || t0 >= tMax) return false;
    tHit = t0;
    const Vec n{axis == 0 ? sign : 0, axis == 1 ? sign : 0, axis == 2 ? sign : 0};
    normal = {n.x * b.cosYaw - n.y * b.sinYaw, n.x * b.sinYaw + n.y * b.cosYaw, n.z};
    return true;
}

// The same test against every box at once, laid out so the compiler can do eight at a time.
struct Packed {
    std::vector<float> x, y, z, hx, hy, hz, c, s;
    void add(const Box& b) {
        x.push_back(float(b.center.x)), y.push_back(float(b.center.y)), z.push_back(float(b.center.z));
        hx.push_back(float(b.half.x)), hy.push_back(float(b.half.y)), hz.push_back(float(b.half.z));
        c.push_back(float(b.cosYaw)), s.push_back(float(b.sinYaw));
    }
};
static Packed all, solid;  // solid leaves out the glowing panel and bulb, which cast no shadow

static float away(double v) { return float(std::fabs(v) < 1e-7 ? (v < 0 ? -1e-7 : 1e-7) : v); }

// Fills "start" with the distance to each box, or something huge for a miss.
static float distances(const Packed& p, Vec o, Vec d, float* start) {
    const float ox = float(o.x), oy = float(o.y), oz = float(o.z), dx = away(d.x), dy = away(d.y), dz = away(d.z);
    const float *x = p.x.data(), *y = p.y.data(), *z = p.z.data(), *hx = p.hx.data(), *hy = p.hy.data(), *hz = p.hz.data();
    const float *c = p.c.data(), *s = p.s.data();
    const size_t count = p.x.size();
    float nearest = 1e30f;
    for (size_t i = 0; i < count; ++i) {
        const float rx = ox - x[i], ry = oy - y[i], rz = oz - z[i];
        const float ix = 1.0f / (dx * c[i] + dy * s[i] + 1e-9f), iy = 1.0f / (dy * c[i] - dx * s[i] + 1e-9f), iz = 1.0f / dz;
        const float mx = -(rx * c[i] + ry * s[i]) * ix, my = -(ry * c[i] - rx * s[i]) * iy, mz = -rz * iz;
        const float wx = std::fabs(hx[i] * ix), wy = std::fabs(hy[i] * iy), wz = std::fabs(hz[i] * iz);
        const float in = std::max(std::max(mx - wx, my - wy), mz - wz), out = std::min(std::min(mx + wx, my + wy), mz + wz);
        const float t = (in <= out && in > 1e-4f) ? in : 1e30f;
        start[i] = t;
        nearest = std::min(nearest, t);
    }
    return nearest;
}

static Hit trace(Vec o, Vec d) {
    thread_local std::vector<float> start;
    start.resize(boxes.size());
    Hit h;
    const float nearest = distances(all, o, d, start.data());
    if (nearest > 1e29f) return h;
    for (size_t i = 0; i < boxes.size(); ++i) {
        if (start[i] > nearest) continue;
        double t;
        Vec n;
        if (hitBox(boxes[i], o, d, 1e30, t, n)) {
            h.t = t;
            h.box = int(i);
            h.normal = n;
            break;
        }
    }
    return h;
}

static bool blocked(Vec o, Vec d, double distance) {
    thread_local std::vector<float> start;
    start.resize(boxes.size());
    return distances(solid, o, d, start.data()) < float(distance - 0.02);
}

// Unreal fades a lamp to nothing at its Attenuation Radius.
static double fade(double distance, double reach) {
    const double q = distance / reach;
    const double w = std::max(0.0, 1.0 - q * q * q * q);
    return w * w;
}

static Vec sky(Vec d) {
    if (d.z <= 0) return skyLow * 0.3;  // the street and the houses, seen from above
    const double k = std::pow(1.0 - d.z, 3.0);
    return skyHigh * (1 - k) + skyLow * k;
}

// Light arriving straight from the lamps and the sun, in lux.
static Vec direct(Vec p, Vec n, Random& rnd) {
    Vec sum;
    for (const Bulb& b : bulbs) {
        const double z = 2 * rnd.next() - 1, a = 2 * Pi * rnd.next(), s = std::sqrt(std::max(0.0, 1 - z * z));
        const Vec to = b.at + Vec{s * std::cos(a), s * std::sin(a), z} * b.radius - p;
        const double d2 = dot(to, to), d = std::sqrt(d2);
        if (d >= b.reach) continue;
        const Vec dir = to * (1 / d);
        const double c = dot(n, dir);
        if (c <= 0 || blocked(p, dir, d)) continue;
        sum = sum + b.candela * (c * fade(d, b.reach) * 1e4 / d2);
    }
    for (const Panel& r : panels) {
        const Vec from = r.at + r.across * ((rnd.next() - 0.5) * r.width) + r.along * ((rnd.next() - 0.5) * r.height);
        const Vec to = from - p;
        const double d2 = dot(to, to), d = std::sqrt(d2), out = -dot(to, r.facing);
        if (d >= r.reach || out <= 0) continue;
        if (r.doorLength > 0) {  // the barn doors: four flaps that cut off light going too far sideways
            const double drop = r.doorLength * std::cos(r.doorAngle), spread = r.doorLength * std::sin(r.doorAngle);
            if (out > drop) {
                const Vec edge = from - to * (drop / out) - r.at;
                if (std::fabs(dot(edge, r.across)) > r.width / 2 + spread || std::fabs(dot(edge, r.along)) > r.height / 2 + spread) continue;
            }
        }
        const Vec dir = to * (1 / d);
        const double c = dot(n, dir);
        if (c <= 0 || blocked(p, dir, d)) continue;
        sum = sum + r.candela * (c * (out / d) * fade(d, r.reach) * 1e4 / d2);
    }
    if (sunUp) {
        const Vec side = unit(cross(sunFrom, std::fabs(sunFrom.z) < 0.9 ? Vec{0, 0, 1} : Vec{1, 0, 0}));
        const Vec up = cross(side, sunFrom);
        const double a = 2 * Pi * rnd.next(), s = 0.00467 * std::sqrt(rnd.next());
        const Vec dir = unit(sunFrom + side * (s * std::cos(a)) + up * (s * std::sin(a)));
        const double c = dot(n, dir);
        if (c > 0 && !blocked(p, dir, 1e6)) sum = sum + sunLux * c;
    }
    return sum;
}

static Vec bounce(Vec n, Random& rnd) {
    const double a = 2 * Pi * rnd.next(), r2 = rnd.next(), r = std::sqrt(r2);
    const Vec side = unit(cross(n, std::fabs(n.z) < 0.9 ? Vec{0, 0, 1} : Vec{1, 0, 0}));
    const Vec up = cross(side, n);
    return unit(side * (r * std::cos(a)) + up * (r * std::sin(a)) + n * std::sqrt(1 - r2));
}

// Light arriving at a point from everywhere, in lux: straight from the lamps, then off the walls.
static Vec arriving(Vec p, Vec n, Random& rnd) {
    Vec total = direct(p, n, rnd), through{1, 1, 1};
    for (int i = 0; i < 4; ++i) {
        const Vec d = bounce(n, rnd);
        const Hit h = trace(p, d);
        if (h.box < 0) return total + through * sky(d) * Pi;
        const Box& b = boxes[size_t(h.box)];
        through = through * b.color;
        p = p + d * h.t + h.normal * 0.02;
        n = h.normal;
        total = total + through * direct(p, n, rnd);
    }
    return total;
}

static Vec seen(Vec o, Vec d, Random& rnd) {
    const Hit h = trace(o, d);
    if (h.box < 0) return sky(d);
    const Box& b = boxes[size_t(h.box)];
    return b.glow + b.color * arriving(o + d * h.t + h.normal * 0.02, h.normal, rnd) * (1 / Pi);
}

static Vec readVec() {
    Vec v;
    std::cin >> v.x >> v.y >> v.z;
    return v;
}

int main() {
    std::string word;
    int width = 0, height = 0, samples = 16;
    Vec eye;
    double yaw = 0, pitch = 0, fov = 90;
    struct Meter {
        Vec at, normal;
    };
    std::vector<Meter> meters;
    while (std::cin >> word) {
        if (word == "box") {
            Box b;
            b.center = readVec();
            b.half = readVec();
            double turn;
            std::cin >> turn;
            b.cosYaw = std::cos(turn * Pi / 180);
            b.sinYaw = std::sin(turn * Pi / 180);
            b.color = readVec();
            b.glow = readVec();
            std::cin >> b.blocksLight;
            boxes.push_back(b);
            all.add(b);
            if (b.blocksLight) solid.add(b);
        } else if (word == "bulb") {
            Bulb b;
            b.at = readVec();
            b.candela = readVec();
            std::cin >> b.radius >> b.reach;
            bulbs.push_back(b);
        } else if (word == "panel") {
            Panel r;
            r.at = readVec();
            r.facing = unit(readVec());
            r.across = std::fabs(r.facing.z) > 0.9 ? Vec{0, 1, 0} : unit(cross({0, 0, 1}, r.facing));
            r.along = cross(r.facing, r.across);
            r.candela = readVec();
            std::cin >> r.width >> r.height >> r.reach >> r.doorAngle >> r.doorLength;
            r.doorAngle *= Pi / 180;
            panels.push_back(r);
        } else if (word == "sun") {
            sunFrom = unit(readVec());
            sunLux = readVec();
            sunUp = true;
        } else if (word == "sky") {
            skyLow = readVec();
            skyHigh = readVec();
        } else if (word == "meter") {
            Meter m;
            m.at = readVec();
            m.normal = readVec();
            meters.push_back(m);
        } else if (word == "camera") {
            eye = readVec();
            std::cin >> yaw >> pitch >> fov >> width >> height;
        } else if (word == "samples") {
            std::cin >> samples;
        } else {
            std::cerr << "Unknown word in the scene: " << word << "\n";
            return 1;
        }
    }

    const bool picture = width > 0;
    const int rows = picture ? height : int(meters.size()), columns = picture ? width : 1;
    std::vector<float> out(size_t(rows) * size_t(columns) * 3);
    const double cy = std::cos(yaw * Pi / 180), sy = std::sin(yaw * Pi / 180);
    const double cp = std::cos(pitch * Pi / 180), sp = std::sin(pitch * Pi / 180);
    const Vec forward{cp * cy, cp * sy, sp}, right{-sy, cy, 0}, up{-sp * cy, -sp * sy, cp};
    const double half = std::tan(fov * Pi / 360);

    const auto work = [&](int first, int step) {
        for (int row = first; row < rows; row += step) {
            Random rnd(uint64_t(row) + 1);
            for (int i = 0; i < 8; ++i) rnd.next();
            for (int column = 0; column < columns; ++column) {
                Vec sum;
                for (int s = 0; s < samples; ++s) {
                    if (picture) {
                        const double u = (2 * (column + rnd.next()) / columns - 1) * half;
                        const double v = (1 - 2 * (row + rnd.next()) / rows) * half * rows / columns;
                        Vec light = seen(eye, unit(forward + right * u + up * v), rnd);
                        // One stray bright sample would leave a white speck, so cap each one. 60 is still white.
                        const double most = std::max({light.x, light.y, light.z});
                        if (most > 60) light = light * (60 / most);
                        sum = sum + light;
                    } else {
                        sum = sum + arriving(meters[size_t(row)].at, meters[size_t(row)].normal, rnd);
                    }
                }
                float* cell = &out[(size_t(row) * size_t(columns) + size_t(column)) * 3];
                cell[0] = float(sum.x / samples);
                cell[1] = float(sum.y / samples);
                cell[2] = float(sum.z / samples);
            }
        }
    };
    const int threads = std::max(1, int(std::thread::hardware_concurrency()));
    std::vector<std::thread> pool;
    for (int i = 0; i < threads; ++i) pool.emplace_back(work, i, threads);
    for (std::thread& t : pool) t.join();
    std::fwrite(out.data(), sizeof(float), out.size(), stdout);
    return 0;
}
