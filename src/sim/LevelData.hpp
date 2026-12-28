#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <unordered_map>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <string>

enum class ObjType { Empty = 0, Solid = 1, Hazard = 2, PadYellow = 3, OrbYellow = 4, PortalShip = 5, PortalCube = 6 };

struct SimObject {
    int id;
    float x, y;
    float w = 30.f, h = 30.f;
    ObjType type = ObjType::Empty;
};

struct LevelData {
    std::unordered_map<int, std::vector<SimObject>> grid; // chave = floor(x / 30)
    float endX = 3000.f;

    static ObjType classify(int id) {
        // Espinhos comuns (Stereo Madness e 1.0+)
        if (id == 8 || id == 39 || id == 103 || id == 9 || id == 61) return ObjType::Hazard;
        // Pads e Orbs
        if (id == 35) return ObjType::PadYellow;
        if (id == 36) return ObjType::OrbYellow;
        // Portais
        if (id == 13) return ObjType::PortalShip;
        if (id == 12) return ObjType::PortalCube;
        // Blocos solidos padrao
        if (id == 1 || id == 2 || id == 3 || id == 4 || id == 5 || id == 6 || id == 7 || id == 40)
            return ObjType::Solid;
        return ObjType::Empty;
    }

    static LevelData fromLevel(GJGameLevel* level) {
        LevelData data;
        std::string raw = level->m_levelString;
        if (raw.empty()) return data;

        // Descomprime caso esteja em Base64+Gzip (fases online/principais)
        std::string decoded = raw;
        if (raw.rfind("kS", 0) != 0 && raw.rfind("kA", 0) != 0) {
            decoded = cocos2d::ZipUtils::decompressString(raw, true, 0);
        }

        std::stringstream ss(decoded);
        std::string token;
        bool first = true;
        float maxX = 1000.f;

        while (std::getline(ss, token, ';')) {
            if (first) { first = false; continue; } // pula header kA...
            if (token.empty()) continue;

            SimObject obj{};
            std::stringstream oss(token);
            std::string k, v;
            while (std::getline(oss, k, ',') && std::getline(oss, v, ',')) {
                int key = std::atoi(k.c_str());
                if (key == 1) obj.id = std::atoi(v.c_str());
                else if (key == 2) obj.x = std::atof(v.c_str());
                else if (key == 3) obj.y = std::atof(v.c_str());
            }

            obj.type = classify(obj.id);
            if (obj.type != ObjType::Empty) {
                if (obj.type == ObjType::Hazard) { obj.w = 12.f; obj.h = 12.f; } // hitbox reduzida do GD
                int col = static_cast<int>(std::floor(obj.x / 30.f));
                data.grid[col].push_back(obj);
                if (obj.x > maxX) maxX = obj.x;
            }
        }
        data.endX = maxX + 300.f;
        return data;
    }
};
