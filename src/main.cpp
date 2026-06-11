#include <SFML/Graphics.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <algorithm>

const unsigned WIDTH = 800;
const unsigned HEIGHT = 600;
const int MAX_PARTICLES = 8000;

const float PI = 3.1415926535f;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct ColorF {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

enum class BlendMode {
    Additive,
    Alpha
};

struct Particle {
    Vec2 pos;
    Vec2 vel;
    Vec2 accel;

    float age = 1.0f;
    float life = 1.0f;

    ColorF startColor;
    ColorF endColor;

    float startSize = 1.0f;
    float endSize = 1.0f;

    bool alive() const {
        return age < life;
    }
};

struct Preset {
    std::string name;

    Vec2 position;

    float particlesPerSecond = 100.0f;

    float minLife = 1.0f;
    float maxLife = 2.0f;

    float minSpeed = 50.0f;
    float maxSpeed = 100.0f;

    float angleMin = 0.0f;
    float angleMax = 2.0f * PI;

    Vec2 acceleration;

    float drag = 0.0f;

    ColorF startColor;
    ColorF endColor;

    float startSize = 2.0f;
    float endSize = 1.0f;

    BlendMode blendMode = BlendMode::Alpha;
};

float clamp01(float x) {
    return std::max(0.0f, std::min(1.0f, x));
}

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

ColorF lerpColor(ColorF a, ColorF b, float t) {
    return {
        lerp(a.r, b.r, t),
        lerp(a.g, b.g, t),
        lerp(a.b, b.b, t),
        lerp(a.a, b.a, t)
    };
}

float randRange(std::mt19937& rng, float a, float b) {
    std::uniform_real_distribution<float> dist(a, b);
    return dist(rng);
}

struct ParticleSystem {
    std::array<Particle, MAX_PARTICLES> particles;

    Particle* spawn() {
        for (auto& p : particles) {
            if (!p.alive()) {
                return &p;
            }
        }

        return nullptr;
    }

    int activeCount() const {
        int count = 0;

        for (const auto& p : particles) {
            if (p.alive()) {
                count++;
            }
        }

        return count;
    }
};

void emitParticle(Particle& p, const Preset& preset, std::mt19937& rng) {
    float angle = randRange(rng, preset.angleMin, preset.angleMax);
    float speed = randRange(rng, preset.minSpeed, preset.maxSpeed);

    float jitterX = randRange(rng, -8.0f, 8.0f);
    float jitterY = randRange(rng, -4.0f, 4.0f);

    p.pos = {preset.position.x + jitterX, preset.position.y + jitterY};

    p.vel = {
        std::cos(angle) * speed,
        std::sin(angle) * speed
    };

    p.accel = preset.acceleration;

    p.age = 0.0f;
    p.life = randRange(rng, preset.minLife, preset.maxLife);

    p.startColor = preset.startColor;
    p.endColor = preset.endColor;

    p.startSize = preset.startSize;
    p.endSize = preset.endSize;
}

void updateEmitter(
    ParticleSystem& system,
    const Preset& preset,
    std::mt19937& rng,
    float dt,
    float& accumulator
) {
    accumulator += preset.particlesPerSecond * dt;

    while (accumulator >= 1.0f) {
        Particle* p = system.spawn();

        if (p != nullptr) {
            emitParticle(*p, preset, rng);
        }

        accumulator -= 1.0f;
    }
}

void fireworkBurst(
    ParticleSystem& system,
    Preset preset,
    std::mt19937& rng,
    Vec2 position,
    int count
) {
    preset.position = position;

    for (int i = 0; i < count; i++) {
        Particle* p = system.spawn();

        if (p != nullptr) {
            emitParticle(*p, preset, rng);
        }
    }
}

void updateParticles(ParticleSystem& system, float dt, const Preset& preset) {
    if (dt > 0.033f) {
        dt = 0.033f;
    }

    for (auto& p : system.particles) {
        if (!p.alive()) {
            continue;
        }

        p.vel.x += p.accel.x * dt;
        p.vel.y += p.accel.y * dt;

        float dragFactor = 1.0f - preset.drag * dt;

        if (dragFactor < 0.0f) {
            dragFactor = 0.0f;
        }

        p.vel.x *= dragFactor;
        p.vel.y *= dragFactor;

        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;

        p.age += dt;
    }
}

void clearBuffer(std::vector<std::uint8_t>& pixels) {
    for (unsigned i = 0; i < WIDTH * HEIGHT; i++) {
        pixels[i * 4 + 0] = 5;
        pixels[i * 4 + 1] = 5;
        pixels[i * 4 + 2] = 10;
        pixels[i * 4 + 3] = 255;
    }
}

void drawPixel(
    std::vector<std::uint8_t>& pixels,
    int x,
    int y,
    ColorF src,
    BlendMode mode
) {
    if (x < 0 || y < 0 || x >= static_cast<int>(WIDTH) || y >= static_cast<int>(HEIGHT)) {
        return;
    }

    int index = (y * WIDTH + x) * 4;

    float dstR = pixels[index + 0] / 255.0f;
    float dstG = pixels[index + 1] / 255.0f;
    float dstB = pixels[index + 2] / 255.0f;

    float outR;
    float outG;
    float outB;

    if (mode == BlendMode::Additive) {
        outR = clamp01(dstR + src.r * src.a);
        outG = clamp01(dstG + src.g * src.a);
        outB = clamp01(dstB + src.b * src.a);
    } else {
        outR = src.r * src.a + dstR * (1.0f - src.a);
        outG = src.g * src.a + dstG * (1.0f - src.a);
        outB = src.b * src.a + dstB * (1.0f - src.a);
    }

    pixels[index + 0] = static_cast<std::uint8_t>(outR * 255.0f);
    pixels[index + 1] = static_cast<std::uint8_t>(outG * 255.0f);
    pixels[index + 2] = static_cast<std::uint8_t>(outB * 255.0f);
    pixels[index + 3] = 255;
}

void drawCircle(
    std::vector<std::uint8_t>& pixels,
    Vec2 pos,
    float radius,
    ColorF color,
    BlendMode mode
) {
    int minX = static_cast<int>(pos.x - radius);
    int maxX = static_cast<int>(pos.x + radius);
    int minY = static_cast<int>(pos.y - radius);
    int maxY = static_cast<int>(pos.y + radius);

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            float dx = x - pos.x;
            float dy = y - pos.y;
            float dist2 = dx * dx + dy * dy;

            if (dist2 > radius * radius) {
                continue;
            }

            float dist = std::sqrt(dist2);
            float fade = 1.0f - dist / radius;

            ColorF c = color;
            c.a *= fade;

            drawPixel(pixels, x, y, c, mode);
        }
    }
}

void renderParticles(
    const ParticleSystem& system,
    std::vector<std::uint8_t>& pixels,
    const Preset& preset
) {
    for (const auto& p : system.particles) {
        if (!p.alive()) {
            continue;
        }

        float t = clamp01(p.age / p.life);

        ColorF color = lerpColor(p.startColor, p.endColor, t);
        float size = lerp(p.startSize, p.endSize, t);

        drawCircle(pixels, p.pos, size, color, preset.blendMode);
    }
}

Preset makeFirePreset() {
    Preset p;

    p.name = "Fire";
    p.position = {WIDTH / 2.0f, HEIGHT - 80.0f};

    p.particlesPerSecond = 900.0f;

    p.minLife = 0.4f;
    p.maxLife = 1.0f;

    p.minSpeed = 50.0f;
    p.maxSpeed = 170.0f;

    p.angleMin = -2.2f;
    p.angleMax = -0.9f;

    p.acceleration = {0.0f, -30.0f};
    p.drag = 0.7f;

    p.startColor = {1.0f, 0.85f, 0.1f, 0.9f};
    p.endColor = {0.25f, 0.0f, 0.0f, 0.0f};

    p.startSize = 5.0f;
    p.endSize = 1.0f;

    p.blendMode = BlendMode::Additive;

    return p;
}

Preset makeSmokePreset() {
    Preset p;

    p.name = "Smoke";
    p.position = {WIDTH / 2.0f, HEIGHT - 80.0f};

    p.particlesPerSecond = 250.0f;

    p.minLife = 2.0f;
    p.maxLife = 4.0f;

    p.minSpeed = 25.0f;
    p.maxSpeed = 80.0f;

    p.angleMin = -2.0f;
    p.angleMax = -1.1f;

    p.acceleration = {0.0f, -8.0f};
    p.drag = 0.35f;

    p.startColor = {0.45f, 0.45f, 0.45f, 0.35f};
    p.endColor = {0.1f, 0.1f, 0.1f, 0.0f};

    p.startSize = 7.0f;
    p.endSize = 24.0f;

    p.blendMode = BlendMode::Alpha;

    return p;
}

Preset makeFireworkPreset() {
    Preset p;

    p.name = "Firework";
    p.position = {WIDTH / 2.0f, HEIGHT / 2.0f};

    p.particlesPerSecond = 0.0f;

    p.minLife = 1.0f;
    p.maxLife = 2.2f;

    p.minSpeed = 90.0f;
    p.maxSpeed = 280.0f;

    p.angleMin = 0.0f;
    p.angleMax = 2.0f * PI;

    p.acceleration = {0.0f, 120.0f};
    p.drag = 0.25f;

    p.startColor = {1.0f, 0.6f, 0.1f, 1.0f};
    p.endColor = {0.1f, 0.0f, 0.0f, 0.0f};

    p.startSize = 3.0f;
    p.endSize = 1.0f;

    p.blendMode = BlendMode::Additive;

    return p;
}

int main() {
    sf::RenderWindow window(
        sf::VideoMode({WIDTH, HEIGHT}),
        "Particle System"
    );

    window.setFramerateLimit(60);

    sf::Texture texture(sf::Vector2u{WIDTH, HEIGHT});
    sf::Sprite sprite(texture);

    std::vector<std::uint8_t> pixels(WIDTH * HEIGHT * 4);

    ParticleSystem system;

    std::random_device rd;
    std::mt19937 rng(rd());

    std::array<Preset, 3> presets = {
        makeFirePreset(),
        makeSmokePreset(),
        makeFireworkPreset()
    };

    int currentPreset = 0;
    float emissionAccumulator = 0.0f;

    sf::Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) {
                    window.close();
                }

                if (key->code == sf::Keyboard::Key::Num1) {
                    currentPreset = 0;
                    emissionAccumulator = 0.0f;
                }

                if (key->code == sf::Keyboard::Key::Num2) {
                    currentPreset = 1;
                    emissionAccumulator = 0.0f;
                }

                if (key->code == sf::Keyboard::Key::Num3) {
                    currentPreset = 2;
                    emissionAccumulator = 0.0f;
                    fireworkBurst(system, presets[2], rng, {WIDTH / 2.0f, HEIGHT / 2.0f}, 500);
                }

                if (key->code == sf::Keyboard::Key::Space) {
                    fireworkBurst(system, presets[2], rng, {WIDTH / 2.0f, HEIGHT / 2.0f}, 500);
                }
            }
        }

        const Preset& preset = presets[currentPreset];

        if (currentPreset != 2) {
            updateEmitter(system, preset, rng, dt, emissionAccumulator);
        }

        updateParticles(system, dt, preset);

        clearBuffer(pixels);
        renderParticles(system, pixels, preset);

        texture.update(pixels.data());

        window.clear();
        window.draw(sprite);
        window.display();

        window.setTitle(
            "Particle System | 1 Fire  2 Smoke  3 Firework  Space Burst | Preset: "
            + preset.name
            + " | Active: "
            + std::to_string(system.activeCount())
        );
    }

    return 0;
}
