#pragma once
#include <vector>
#include <algorithm>
#include <random>
#include <numeric>
#include "Food.hpp"
#include "Agent.hpp"
#include <limits>
#include <cstdint>
#include <stdexcept>
#include <cmath>

class World
{
    InputManager config;
    std::vector<Food> foods;
    std::vector<Agent> agents;
    Map map;

    std::mt19937 rng;

    // Stats for the UI
    float best_fitness_history = 0.0f;
    float avg_fitness_history = 0.0f;
    size_t total_food_eaten_history = 0;
    float avg_food_eaten_history = 0.0f;
    float survival_rate_history = 0.0f;
    float avg_survival_time_history = 0.0f;
    Genome best_genome_history;
    size_t elite_count_current = 0;

public:
    World(const InputManager &cfg, std::uint32_t seed)
        : config(cfg), rng(seed) {}

    const std::vector<Food> &get_foods() const { return foods; }
    const std::vector<Agent> &get_agents() const { return agents; }

    float get_best_fitness() const { return best_fitness_history; }
    float get_avg_fitness() const { return avg_fitness_history; }
    size_t get_elite_count() const { return elite_count_current; }
    size_t get_total_food_eaten() const { return total_food_eaten_history; }
    float get_avg_food_eaten() const { return avg_food_eaten_history; }
    float get_survival_rate() const { return survival_rate_history; }
    float get_avg_survival_time() const { return avg_survival_time_history; }
    const Genome &get_best_genome() const { return best_genome_history; }

    void init(size_t pop_size, size_t food_amount, float map_w, float map_h)
    {
        if (pop_size == 0)
        {
            throw std::invalid_argument("Population size must be greater than zero");
        }
        if (food_amount == 0)
        {
            throw std::invalid_argument("Food amount must be greater than zero");
        }
        if (!std::isfinite(map_w) || !std::isfinite(map_h))
        {
            throw std::invalid_argument("Map dimensions must be finite");
        }
        constexpr float minimum_map_dimension = 10.0f;
        if (map_w < minimum_map_dimension || map_h < minimum_map_dimension)
        {
            throw std::invalid_argument("Map dimensions are too small for agents and food");
        }

        map.width = map_w;
        map.height = map_h;

        foods.clear();
        foods.resize(food_amount);
        for (auto &food : foods)
        {
            food.is_eaten = true;
            food.respawn(map, rng);
        }

        agents.clear();
        size_t weights_count = config.get_required_weights_count();

        for (size_t i = 0; i < pop_size; ++i)
        {
            Genome random_genome = Genome::create_random(weights_count, rng);
            Agent new_agent(config, random_genome);
            new_agent.reset(get_random_position(new_agent.radius_value()), get_random_heading());
            agents.push_back(new_agent);
        }

        // There is no elite in the first generation — all 50 agents are random and equal
        elite_count_current = 0;
    }

    void init_with_genome(const Genome &genome, size_t food_amount, float map_w, float map_h)
    {
        if (food_amount == 0)
        {
            throw std::invalid_argument("Food amount must be greater than zero");
        }
        if (!std::isfinite(map_w) || !std::isfinite(map_h))
        {
            throw std::invalid_argument("Map dimensions must be finite");
        }
        constexpr float minimum_map_dimension = 10.0f;
        if (map_w < minimum_map_dimension || map_h < minimum_map_dimension)
        {
            throw std::invalid_argument("Map dimensions are too small for agents and food");
        }

        map.width = map_w;
        map.height = map_h;
        foods.clear();
        foods.resize(food_amount);
        for (auto &food : foods)
        {
            food.is_eaten = true;
            food.respawn(map, rng);
        }

        agents.clear();
        Agent agent(config, genome);
        agent.reset(get_random_position(agent.radius_value()), get_random_heading());
        agents.push_back(agent);
        elite_count_current = 0;
    }

    void step(float dt)
    {
        if (!std::isfinite(dt) || dt <= 0.0f)
        {
            throw std::invalid_argument("Time step must be positive and finite");
        }

        std::vector<size_t> order(agents.size());
        std::iota(order.begin(), order.end(), 0);
        std::shuffle(order.begin(), order.end(), rng);

        for (size_t idx : order)
        {
            Agent &agent = agents[idx];
            if (agent.is_alive_value())
            {
                float min_dist_sq = std::numeric_limits<float>::infinity();
                Food *closest_food = nullptr;

                for (auto &food : foods)
                {
                    if (!food.is_eaten)
                    {
                        float delta_x = agent.pos_value().x - food.pos.x;
                        float delta_y = agent.pos_value().y - food.pos.y;
                        float dist_sq = delta_x * delta_x + delta_y * delta_y;

                        if (dist_sq < min_dist_sq)
                        {
                            min_dist_sq = dist_sq;
                            closest_food = &food;
                        }
                    }
                }

                if (closest_food != nullptr)
                {
                    agent.update(dt, closest_food->pos, map);

                    float new_dx = agent.pos_value().x - closest_food->pos.x;
                    float new_dy = agent.pos_value().y - closest_food->pos.y;
                    float new_dist_sq = new_dx * new_dx + new_dy * new_dy;

                    float eat_radius = agent.radius_value() + closest_food->col_r;

                    if (agent.is_alive_value() && new_dist_sq < eat_radius * eat_radius)
                    {
                        agent.add_energy(60.0f);
                        agent.add_fitness(20.0f);
                        agent.add_food_eaten();
                        closest_food->is_eaten = true;
                        closest_food->respawn(map, rng);
                    }
                }
            }
        }
    }

    void next_generation()
    {
        if (agents.empty())
        {
            throw std::invalid_argument("Cannot create the next generation from an empty population");
        }

        // 1. Sort by performance
        std::sort(agents.begin(), agents.end(), [](const Agent &a, const Agent &b)
                  { return a.fitness_value() > b.fitness_value(); });

        // 2. Collect stats before resetting
        best_fitness_history = agents.front().fitness_value();
        float total_fit = 0.0f;
        for (const auto &a : agents)
            total_fit += a.fitness_value();
        avg_fitness_history = total_fit / agents.size();
        best_genome_history = agents.front().get_genome();

        total_food_eaten_history = 0;
        float total_survival_time = 0.0f;
        size_t surviving_agents = 0;
        for (const auto &agent : agents)
        {
            total_food_eaten_history += agent.food_eaten_value();
            total_survival_time += agent.survival_time_value();
            if (agent.is_alive_value())
            {
                ++surviving_agents;
            }
        }
        avg_food_eaten_history = static_cast<float>(total_food_eaten_history) / agents.size();
        survival_rate_history = static_cast<float>(surviving_agents) / agents.size();
        avg_survival_time_history = total_survival_time / agents.size();

        std::vector<Agent> next_agents;
        next_agents.reserve(agents.size());

        // 3. Keep the elite (top 20%) — they will be at the front of next_agents
        elite_count_current = std::max<size_t>(1, agents.size() / 5);
        for (size_t i = 0; i < elite_count_current; ++i)
        {
            Agent elite = agents[i];
            elite.reset(get_random_position(elite.radius_value()), get_random_heading());
            next_agents.push_back(elite);
        }

        // 4. Fill the population with offspring
        size_t parent_pool_size = std::max<size_t>(2, agents.size() / 2);
        std::uniform_int_distribution<size_t> dist(0, parent_pool_size - 1);

        float mutation_rate = 0.05f;
        float mutation_strength = 0.1f;

        while (next_agents.size() < agents.size())
        {
            size_t parent_a_idx = dist(rng);
            size_t parent_b_idx = dist(rng);

            Genome child_genome = Genome::crossover(
                agents[parent_a_idx].get_genome(),
                agents[parent_b_idx].get_genome(),
                rng);

            child_genome.mutate(mutation_rate, mutation_strength, rng);

            Agent child(config, child_genome);
            child.reset(get_random_position(child.radius_value()), get_random_heading());
            next_agents.push_back(child);
        }

        agents = std::move(next_agents);

        for (auto &food : foods)
        {
            food.is_eaten = true;
            food.respawn(map, rng);
        }
    }

private:
    Vec2 get_random_position(float radius)
    {
        std::uniform_real_distribution<float> dis_x(radius, map.width - radius);
        std::uniform_real_distribution<float> dis_y(radius, map.height - radius);
        return {dis_x(rng), dis_y(rng)};
    }

    float get_random_heading()
    {
        constexpr float pi = 3.14159265f;
        std::uniform_real_distribution<float> dis_angle(-pi, pi);
        return dis_angle(rng);
    }
};