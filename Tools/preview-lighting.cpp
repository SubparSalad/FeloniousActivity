// The light tracer behind Tools/preview-lighting.py and Tools/preview-hallway.py, which build
// and run it for you.
//
// It follows light around the gray-box room the way real light behaves: out of each lamp,
// the sun and the sky, off the walls a few times, and into the eye. It isn't Unreal's
// renderer (Lumen), so it shows how bright things are compared with each other, not what the
// screen will look like exactly. Every surface is matt. The room's models are plain boxes, and
// the hallway's are their real shapes, as "mesh" lines.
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
struct Paint {  // the look of one part of a model
    Vec color, glow;
    int blocksLight = 1;
};
struct Triangle {
    Vec corner, sideA, sideB;
    int paint = 0;
};
struct Crate {  // a box around some triangles: either a few of them, or two smaller crates
    Vec lo, hi;
    int first = 0, count = 0, second = 0;  // count 0: the smaller crates are the next one and "second"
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
static std::vector<Paint> paints;
static std::vector<Triangle> triangles;
static std::vector<Crate> crates;
static std::vector<Bulb> bulbs;
static std::vector<Panel> panels;
static Vec sunFrom, sunLux, skyLow, skyHigh;  // sunFrom points from the room to the sun
static bool sunUp = false;

struct Hit {
    double t = 1e30;
    Vec normal, color, glow;
    bool any() const { return t < 1e29; }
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

// Sorts the triangles into crates inside crates, so a ray only tests the few it passes close to.
static void pack(int first, int count) {
    Crate crate{{1e30, 1e30, 1e30}, {-1e30, -1e30, -1e30}, first, count, 0};
    for (int i = first; i < first + count; ++i) {
        const Triangle& t = triangles[size_t(i)];
        for (const Vec& p : {t.corner, t.corner + t.sideA, t.corner + t.sideB}) {
            crate.lo = {std::min(crate.lo.x, p.x - 0.01), std::min(crate.lo.y, p.y - 0.01), std::min(crate.lo.z, p.z - 0.01)};
            crate.hi = {std::max(crate.hi.x, p.x + 0.01), std::max(crate.hi.y, p.y + 0.01), std::max(crate.hi.z, p.z + 0.01)};
        }
    }
    const size_t self = crates.size();
    crates.push_back(crate);
    if (count <= 4) return;
    const Vec size = crate.hi - crate.lo;
    const Vec longest = size.x >= size.y && size.x >= size.z ? Vec{1, 0, 0} : size.y >= size.z ? Vec{0, 1, 0} : Vec{0, 0, 1};
    const auto middle = [&](const Triangle& t) { return dot(t.corner * 3 + t.sideA + t.sideB, longest); };
    const auto start = triangles.begin() + first;
    std::nth_element(start, start + count / 2, start + count, [&](const Triangle& a, const Triangle& b) { return middle(a) < middle(b); });
    crates[self].count = 0;
    pack(first, count / 2);
    crates[self].second = int(crates.size());
    pack(first + count / 2, count - count / 2);
}

// The first triangle the ray meets before "nearest", or -1. Moves "nearest" to it. For a shadow, any one will do.
static int hitTriangle(Vec o, Vec d, double& nearest, bool shadow) {
    if (crates.empty()) return -1;
    const Vec way{1 / double(away(d.x)), 1 / double(away(d.y)), 1 / double(away(d.z))};
    int found = -1, waiting[64], count = 1;
    waiting[0] = 0;
    while (count > 0) {
        const int at = waiting[--count];
        const Crate& c = crates[size_t(at)];
        const Vec a = (c.lo - o) * way, b = (c.hi - o) * way;
        const double in = std::max({std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z), 0.0});
        const double out = std::min({std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z), nearest});
        if (in > out) continue;
        if (c.count == 0) {
            waiting[count++] = c.second;
            waiting[count++] = at + 1;
            continue;
        }
        for (int i = c.first; i < c.first + c.count; ++i) {
            const Triangle& t = triangles[size_t(i)];
            if (shadow && !paints[size_t(t.paint)].blocksLight) continue;
            const Vec p = cross(d, t.sideB);
            const double det = dot(t.sideA, p);
            if (std::fabs(det) < 1e-12) continue;
            const Vec s = o - t.corner, q = cross(s, t.sideA);
            const double u = dot(s, p) / det, v = dot(d, q) / det, far = dot(t.sideB, q) / det;
            if (u < 0 || v < 0 || u + v > 1 || far < 1e-4 || far >= nearest) continue;
            nearest = far;
            found = i;
            if (shadow) return found;
        }
    }
    return found;
}

static Hit trace(Vec o, Vec d) {
    thread_local std::vector<float> start;
    start.resize(boxes.size());
    Hit h;
    const float nearest = distances(all, o, d, start.data());
    for (size_t i = 0; nearest < 1e29f && i < boxes.size(); ++i) {
        if (start[i] > nearest) continue;
        double t;
        Vec n;
        if (hitBox(boxes[i], o, d, 1e30, t, n)) {
            h = {t, n, boxes[i].color, boxes[i].glow};
            break;
        }
    }
    const int model = hitTriangle(o, d, h.t, false);
    if (model >= 0) {
        const Triangle& t = triangles[size_t(model)];
        const Vec n = unit(cross(t.sideA, t.sideB));
        h.normal = n * (dot(n, d) > 0 ? -1.0 : 1.0);
        h.color = paints[size_t(t.paint)].color;
        h.glow = paints[size_t(t.paint)].glow;
    }
    return h;
}

static bool blocked(Vec o, Vec d, double distance) {
    thread_local std::vector<float> start;
    start.resize(boxes.size());
    if (distances(solid, o, d, start.data()) < float(distance - 0.02)) return true;
    double nearest = distance - 0.02;
    return hitTriangle(o, d, nearest, true) >= 0;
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
        if (!h.any()) return total + through * sky(d) * Pi;
        through = through * h.color;
        p = p + d * h.t + h.normal * 0.02;
        n = h.normal;
        total = total + through * direct(p, n, rnd);
    }
    return total;
}

static Vec seen(Vec o, Vec d, Random& rnd) {
    const Hit h = trace(o, d);
    if (!h.any()) return sky(d);
    return h.glow + h.color * arriving(o + d * h.t + h.normal * 0.02, h.normal, rnd) * (1 / Pi);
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
    bool round = false;  // a door viewer: straight lines bend, and the picture is a disk "fov" across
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
        } else if (word == "mesh") {
            Paint p;
            size_t count;
            p.color = readVec();
            p.glow = readVec();
            std::cin >> p.blocksLight >> count;
            for (size_t i = 0; i < count; ++i) {
                const Vec a = readVec(), b = readVec(), c = readVec();
                triangles.push_back({a, b - a, c - a, int(paints.size())});
            }
            paints.push_back(p);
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
        } else if (word == "camera" || word == "peephole") {
            round = word == "peephole";
            eye = readVec();
            std::cin >> yaw >> pitch >> fov >> width >> height;
        } else if (word == "samples") {
            std::cin >> samples;
        } else {
            std::cerr << "Unknown word in the scene: " << word << "\n";
            return 1;
        }
    }

    if (!triangles.empty()) pack(0, int(triangles.size()));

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
                        const double u = 2 * (column + rnd.next()) / columns - 1;
                        const double v = (1 - 2 * (row + rnd.next()) / rows) * rows / columns;
                        Vec way = forward + right * (u * half) + up * (v * half);
                        if (round) {  // the angle from the middle grows evenly toward the rim
                            const double r = std::sqrt(u * u + v * v), angle = r * fov * Pi / 360;
                            if (r > 1) continue;
                            if (r > 1e-9) way = forward * std::cos(angle) + (right * u + up * v) * (std::sin(angle) / r);
                        }
                        Vec light = seen(eye, unit(way), rnd);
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
