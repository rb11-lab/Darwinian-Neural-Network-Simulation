#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <stdexcept>

// Хранит геном/веса
struct Genome
{
    std::vector<float> weights;

    static Genome create_random(size_t size, std::mt19937 &gen)
    {
        Genome genome;
        genome.weights.resize(size);

        // Потокобезопасная локальная инициализация для генерации
        std::uniform_real_distribution<float> dis(-1.0f, 1.0f);

        for (size_t i = 0; i < size; ++i)
        {
            genome.weights[i] = dis(gen);
        }

        return genome;
    }

    void mutate(float mutation_rate, float mutation_strength, std::mt19937 &gen)
    {
        if (!std::isfinite(mutation_rate) || !std::isfinite(mutation_strength))
        {
            throw std::invalid_argument("Mutation parameters must be finite");
        }
        if (mutation_rate < 0.0f || mutation_rate > 1.0f)
        {
            throw std::invalid_argument("Mutation rate must be between 0 and 1");
        }
        if (mutation_strength < 0.0f)
        {
            throw std::invalid_argument("Mutation strength cannot be negative");
        }
        if (mutation_strength == 0.0f)
        {
            return;
        }

        std::uniform_real_distribution<float> dis_rate(0.0f, 1.0f);
        std::normal_distribution<float> dis_mutate(0.0f, mutation_strength);

        for (float &weight : weights)
        {
            if (dis_rate(gen) < mutation_rate)
            {
                weight += dis_mutate(gen);
            }
        }
    }

    static Genome crossover(const Genome &parentA, const Genome &parentB, std::mt19937 &gen)
    {
        if (parentA.weights.size() != parentB.weights.size())
        {
            throw std::invalid_argument("Parent genome sizes must match");
        }

        Genome child;
        child.weights.resize(parentA.weights.size());

        std::uniform_int_distribution<int> coin(0, 1);

        for (size_t i = 0; i < child.weights.size(); ++i)
        {
            child.weights[i] = coin(gen) ? parentA.weights[i] : parentB.weights[i];
        }
        return child;
    }
};
