#pragma once
#include "../sim/PhysicsEngine.hpp"
#include "NEAT.hpp"
#include <atomic>
#include <thread>
#include <algorithm>
#include <vector>

class NeatTrainer {
public:
    std::atomic<bool> running{false};
    std::atomic<bool> finished{false};
    std::atomic<int> currentGen{0};
    std::atomic<int> totalGens{1000};
    std::atomic<int> totalAttempts{0};
    std::atomic<float> bestPercent{0.f};

    Genome bestGenome;
    std::thread worker;

    static NeatTrainer& get() {
        static NeatTrainer inst;
        return inst;
    }

    void stop() {
        running = false;
        if (worker.joinable()) worker.join();
    }

    void start(LevelData lvl, int popSize, int generations, bool loadSaved) {
        stop();
        running = true;
        finished = false;
        currentGen = 0;
        totalGens = generations;
        totalAttempts = 0;
        bestPercent = 0.f;

        worker = std::thread([this, lvl = std::move(lvl), popSize, generations, loadSaved]() {
            std::mt19937 rng(std::random_device{}());
            std::vector<Genome> pop;
            pop.reserve(popSize);

            Genome saved;
            bool hasSaved = loadSaved && Genome::load(geode::Mod::get()->getSaveDir() / "brain.json", saved);

            for (int i = 0; i < popSize; ++i) {
                if (hasSaved) {
                    Genome g = saved;
                    if (i > 0) g.mutate(rng);
                    pop.push_back(std::move(g));
                } else {
                    pop.push_back(Genome::randomInit(Sim::TOTAL_INPUTS, 12, rng));
                }
            }

            for (int gen = 1; gen <= generations && running; ++gen) {
                currentGen = gen;

                // Avalia todos os clones da geracao
                for (auto& g : pop) {
                    if (!running) break;
                    PlayerState p;
                    int ticks = 0;
                    bool action = false;

                    while (p.alive && p.x < lvl.endX && ticks < 240 * 120) {
                        // IA decide a cada 4 ticks (60 Hz) para velocidade absurda
                        if (ticks % 4 == 0) {
                            auto vis = Sim::buildVision(lvl, p);
                            action = g.evaluate(vis) > 0.5f;
                        }
                        Sim::step(lvl, p, action);
                        ticks++;
                    }
                    g.fitness = p.x;
                    totalAttempts++;
                }

                std::sort(pop.begin(), pop.end(), [](const Genome& a, const Genome& b) {
                    return a.fitness > b.fitness;
                });

                bestGenome = pop[0];
                float pct = std::min(100.f, (bestGenome.fitness / lvl.endX) * 100.f);
                bestPercent = pct;

                if (pct >= 100.f) break; // Zerou a fase!

                // Selecao (top 20%) e reproducao
                int eliteCount = std::max(2, popSize / 5);
                std::vector<Genome> nextPop;
                nextPop.reserve(popSize);
                for (int i = 0; i < eliteCount; ++i) nextPop.push_back(pop[i]);
                while ((int)nextPop.size() < popSize) {
                    Genome child = pop[rng() % eliteCount];
                    child.mutate(rng);
                    nextPop.push_back(std::move(child));
                }
                pop = std::move(nextPop);
            }

            bestGenome.save(geode::Mod::get()->getSaveDir() / "brain.json");
            running = false;
            finished = true;
        });
    }
};
