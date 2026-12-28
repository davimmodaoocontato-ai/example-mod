#pragma once
#include "LevelData.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>

struct PlayerState {
    float x = 0.f;
    float y = 15.f;
    float velY = 0.f;
    bool onGround = true;
    bool isShip = false;
    bool alive = true;
    bool holding = false;
};

namespace Sim {
    constexpr float DT = 1.f / 240.f;
    constexpr float SPEED_1X = 311.58f; // unidades/seg (velocidade normal GD)
    constexpr float CUBE_GRAVITY = -2600.f;
    constexpr float CUBE_JUMP = 620.f;
    constexpr float SHIP_GRAVITY = -950.f;
    constexpr float SHIP_THRUST = 1150.f;
    constexpr float CEILING_Y = 300.f;

    // 10 colunas a frente x 7 linhas de altura + 5 sensores = 75 inputs
    constexpr int VISION_COLS = 10;
    constexpr int VISION_ROWS = 7;
    constexpr int TOTAL_INPUTS = VISION_COLS * VISION_ROWS + 5;

    inline std::vector<float> buildVision(const LevelData& lvl, const PlayerState& p) {
        std::vector<float> in(TOTAL_INPUTS, 0.f);
        int baseCol = static_cast<int>(std::floor(p.x / 30.f));
        int baseRow = static_cast<int>(std::floor(p.y / 30.f));

        for (int c = 0; c < VISION_COLS; ++c) {
            auto it = lvl.grid.find(baseCol + c);
            if (it == lvl.grid.end()) continue;
            for (const auto& obj : it->second) {
                int r = static_cast<int>(std::floor(obj.y / 30.f)) - baseRow + (VISION_ROWS / 2);
                if (r >= 0 && r < VISION_ROWS) {
                    int idx = c * VISION_ROWS + r;
                    if (obj.type == ObjType::Hazard) in[idx] = -1.f;
                    else if (obj.type == ObjType::Solid && in[idx] == 0.f) in[idx] = 1.f;
                    else if (obj.type >= ObjType::PadYellow && in[idx] == 0.f) in[idx] = 0.5f;
                }
            }
        }

        int base = VISION_COLS * VISION_ROWS;
        in[base + 0] = std::clamp(p.velY / 800.f, -1.f, 1.f);
        in[base + 1] = p.onGround ? 1.f : 0.f;
        in[base + 2] = p.isShip ? 1.f : 0.f;
        in[base + 3] = std::clamp(p.y / CEILING_Y, 0.f, 1.f);
        in[base + 4] = std::clamp((CEILING_Y - p.y) / CEILING_Y, 0.f, 1.f);
        return in;
    }

    inline void step(const LevelData& lvl, PlayerState& p, bool holdInput) {
        if (!p.alive) return;
        bool justPressed = holdInput && !p.holding;
        p.holding = holdInput;

        p.x += SPEED_1X * DT;

        if (!p.isShip) {
            if (p.holding && p.onGround) {
                p.velY = CUBE_JUMP;
                p.onGround = false;
            }
            p.velY += CUBE_GRAVITY * DT;
            p.velY = std::max(p.velY, -900.f);
        } else {
            p.velY += (p.holding ? SHIP_THRUST : SHIP_GRAVITY) * DT;
            p.velY = std::clamp(p.velY, -450.f, 450.f);
        }

        float prevY = p.y;
        p.y += p.velY * DT;
        p.onGround = false;

        // Chao e teto
        if (p.y <= 15.f) { p.y = 15.f; p.velY = 0.f; p.onGround = true; }
        if (p.isShip && p.y >= CEILING_Y) { p.y = CEILING_Y; p.velY = 0.f; }

        // Colisoes nas colunas proximas
        int col = static_cast<int>(std::floor(p.x / 30.f));
        for (int c = col - 1; c <= col + 1; ++c) {
            auto it = lvl.grid.find(c);
            if (it == lvl.grid.end()) continue;
            for (const auto& obj : it->second) {
                bool overlap = std::abs(p.x - obj.x) < (15.f + obj.w * 0.5f) &&
                               std::abs(p.y - obj.y) < (15.f + obj.h * 0.5f);
                if (!overlap) continue;

                if (obj.type == ObjType::Hazard) {
                    p.alive = false;
                    return;
                } else if (obj.type == ObjType::Solid) {
                    // Pouso no topo do bloco
                    if (prevY >= obj.y + obj.h * 0.5f + 8.f && p.velY <= 0.f) {
                        p.y = obj.y + obj.h * 0.5f + 15.f;
                        p.velY = 0.f;
                        p.onGround = true;
                    } else if (!p.isShip) {
                        p.alive = false; // Bateu na lateral do bloco
                        return;
                    }
                } else if (obj.type == ObjType::PadYellow) {
                    p.velY = CUBE_JUMP * 1.35f;
                    p.onGround = false;
                } else if (obj.type == ObjType::OrbYellow && justPressed) {
                    p.velY = CUBE_JUMP;
                    p.onGround = false;
                } else if (obj.type == ObjType::PortalShip) {
                    p.isShip = true;
                } else if (obj.type == ObjType::PortalCube) {
                    p.isShip = false;
                }
            }
        }
    }
}
