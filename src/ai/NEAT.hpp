#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <random>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iterator>

struct Connection {
    int in;
    int out;
    float weight;
    bool enabled = true;
};

struct Genome {
    int numInputs = 75;
    int numHidden = 12;
    std::vector<Connection> conns;
    float fitness = 0.f;

    static Genome randomInit(int inputs, int hidden, std::mt19937& rng) {
        Genome g;
        g.numInputs = inputs;
        g.numHidden = hidden;
        std::uniform_real_distribution<float> wDist(-1.f, 1.f);
        std::uniform_real_distribution<float> pDist(0.f, 1.f);

        int outNode = inputs + hidden;
        // Conexoes esparsas iniciais (estilo NEAT)
        for (int i = 0; i < inputs; ++i) {
            for (int h = 0; h < hidden; ++h) {
                if (pDist(rng) < 0.15f)
                    g.conns.push_back({i, inputs + h, wDist(rng), true});
            }
        }
        for (int h = 0; h < hidden; ++h) {
            g.conns.push_back({inputs + h, outNode, wDist(rng), true});
        }
        return g;
    }

    float evaluate(const std::vector<float>& inputs) const {
        int outNode = numInputs + numHidden;
        std::vector<float> vals(outNode + 1, 0.f);
        for (int i = 0; i < numInputs && i < (int)inputs.size(); ++i) vals[i] = inputs[i];

        for (const auto& c : conns) {
            if (!c.enabled) continue;
            if (c.out < outNode) vals[c.out] += vals[c.in] * c.weight;
        }
        for (int h = numInputs; h < outNode; ++h) vals[h] = std::tanh(vals[h]);

        for (const auto& c : conns) {
            if (c.enabled && c.out == outNode) vals[outNode] += vals[c.in] * c.weight;
        }
        return 1.f / (1.f + std::exp(-vals[outNode]));
    }

    void mutate(std::mt19937& rng) {
        std::uniform_real_distribution<float> p(0.f, 1.f);
        std::normal_distribution<float> delta(0.f, 0.35f);
        std::uniform_real_distribution<float> wDist(-2.f, 2.f);

        for (auto& c : conns) {
            if (p(rng) < 0.8f) {
                if (p(rng) < 0.9f) c.weight += delta(rng);
                else c.weight = wDist(rng);
            }
        }
        // Mutacao estrutural: adiciona nova conexao
        if (p(rng) < 0.12f) {
            int inN = rng() % numInputs;
            int outN = numInputs + (rng() % (numHidden + 1));
            conns.push_back({inN, outN, wDist(rng), true});
        }
    }

    void save(const std::filesystem::path& path) const {
        if (!path.parent_path().empty()) {
            std::filesystem::create_directories(path.parent_path());
        }
        matjson::Value root = matjson::makeObject({
            {"inputs", numInputs},
            {"hidden", numHidden}
        });
        std::vector<matjson::Value> arr;
        for (const auto& c : conns) {
            arr.push_back(matjson::makeObject({
                {"i", c.in}, {"o", c.out}, {"w", c.weight}, {"e", c.enabled}
            }));
        }
        root["conns"] = arr;
        std::ofstream(path) << root.dump();
    }

    static bool load(const std::filesystem::path& path, Genome& out) {
        if (!std::filesystem::exists(path)) return false;
        std::ifstream f(path);
        std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto res = matjson::parse(content);
        if (!res) return false;
        auto root = res.unwrap();
        out.numInputs = root["inputs"].asInt().unwrapOr(75);
        out.numHidden = root["hidden"].asInt().unwrapOr(12);
        out.conns.clear();
        auto arrRes = root["conns"].asArray();
        if (!arrRes) return false;
        for (const auto& item : arrRes.unwrap()) {
            out.conns.push_back({
                (int)item["i"].asInt().unwrapOr(0),
                (int)item["o"].asInt().unwrapOr(0),
                (float)item["w"].asDouble().unwrapOr(0.0),
                item["e"].asBool().unwrapOr(true)
            });
        }
        return !out.conns.empty();
    }
};
