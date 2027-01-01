#pragma once
#include <vector>
#include "NeuralNetwork.hpp"
#include "Food.hpp"
#include <cmath>
#include <stdexcept>

class Agent
{
    Vec2 pos = {0.0f, 0.0f};
    float heading = 0.0f;
    float max_turn_speed = 0.6f;
    float max_speed = 9.8f;
    float max_energy = 100.0f;
    float energy = 100.0f;
    float fitness = 0.0f;
    size_t food_eaten = 0;
    float survival_time = 0.0f;
    float agent_radius = 5.0f;
    bool is_alive = true;

    std::vector<float> inputs;
    NeuralNetwork brain;

public:
    bool is_alive_value() const { return is_alive; }
    Vec2 pos_value() const { return pos; }
    float radius_value() const { return agent_radius; }
    float fitness_value() const { return fitness; }
    float energy_value() const { return energy; }
    size_t food_eaten_value() const { return food_eaten; }
    float survival_time_value() const { return survival_time; }

    void add_energy(float value) { energy = std::min(max_energy, energy + value); }
    void add_fitness(float value) { fitness += value; }
    void add_food_eaten() { ++food_eaten; }

    void reset(const Vec2 &new_pos, float initial_heading)
    {
        pos = new_pos;
        heading = initial_heading;
        energy = max_energy;
        fitness = 0.0f;
        food_eaten = 0;
        survival_time = 0.0f;
        is_alive = true;
    }

    const Genome &get_genome() const { return brain.get_genome(); }
    float get_heading() const { return heading; }

    Agent(const InputManager &config, const Genome &g)
        : brain(config, g)
    {
        if (config.input_nodes != 3 || config.output_nodes != 2)
        {
            throw std::invalid_argument("Agent requires exactly 3 input and 2 output neurons");
        }
    }

    std::vector<float> get_inputs(const Vec2 &posF)
    {
        float delta_x = posF.x - pos.x;
        float delta_y = posF.y - pos.y;
        float dis_to_food = sqrtf(delta_x * delta_x + delta_y * delta_y);

        float alpha_food = std::atan2(delta_y, delta_x);
        constexpr float pi = 3.14159265f;
        float relative_degree = std::remainder(alpha_food - heading, 2.0f * pi);

        float clean_degree = relative_degree / pi;
        float current_energy = energy / max_energy;

        float norm_dist = 1.0f - std::min(1.0f, dis_to_food / 400.0f);

        return {clean_degree, norm_dist, current_energy};
    }

    void update(float dt, const Vec2 &closest_food_pos, const Map &map)
    {
        if (!is_alive)
        {
            return;
        }

        survival_time += dt;

        // Remember the distance before the step
        float prev_dx = closest_food_pos.x - pos.x;
        float prev_dy = closest_food_pos.y - pos.y;
        float prev_dist = std::sqrt(prev_dx * prev_dx + prev_dy * prev_dy);

        inputs = get_inputs(closest_food_pos);
        std::vector<float> outputs = brain.feed_forwards(inputs);

        heading += outputs[1] * max_turn_speed * dt;

        pos.x += std::cos(heading) * outputs[0] * max_speed * dt;
        pos.y += std::sin(heading) * outputs[0] * max_speed * dt;

        pos.x = std::max(agent_radius, std::min(pos.x, map.width - agent_radius));
        pos.y = std::max(agent_radius, std::min(pos.y, map.height - agent_radius));

        // Distance after the step
        float new_dx = closest_food_pos.x - pos.x;
        float new_dy = closest_food_pos.y - pos.y;
        float new_dist = std::sqrt(new_dx * new_dx + new_dy * new_dy);

        // --- SHAPED REWARD (continuous reinforcement) ---
        // 1. Reward for getting closer to food
        float dist_reward = (prev_dist - new_dist) * 0.1f;

        // 2. Symmetric reward: approaching adds fitness, moving away subtracts it
        fitness += dist_reward * 0.05f;

        // Penalty for steering (per second, independent of timestep)
        fitness -= std::abs(outputs[1]) * 0.06f * dt;

        // Energy cost: base metabolism + turning + movement speed
        energy -= (2.0f + std::abs(outputs[1]) * 2.0f + std::abs(outputs[0]) * 1.5f) * dt;

        if (energy <= 0.0f)
        {
            energy = 0.0f;
            is_alive = false;
        }
    }
};
