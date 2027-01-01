#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "../World.hpp"

namespace
{

InputManager make_config()
{
    InputManager config;
    config.input_nodes = 3;
    config.hidden_nodes = 4;
    config.output_nodes = 2;
    return config;
}

struct EvaluationResult
{
    size_t food_eaten = 0;
    float survival_time = 0.0f;
    float fitness = 0.0f;
};

EvaluationResult evaluate(const Genome &genome, std::uint32_t seed)
{
    InputManager config = make_config();
    World world(config, seed);
    world.init_with_genome(genome, 100, 800.0f, 600.0f);

    constexpr float dt = 1.0f / 60.0f;
    constexpr int steps = 3600;
    for (int i = 0; i < steps; ++i)
    {
        world.step(dt);
    }

    EvaluationResult result;
    const Agent &agent = world.get_agents().front();
    result.food_eaten = agent.food_eaten_value();
    result.survival_time = agent.survival_time_value();
    result.fitness = agent.fitness_value();
    return result;
}

void append_evaluation_row(std::ofstream &output,
                           std::uint32_t training_seed,
                           std::uint32_t evaluation_seed,
                           const std::string &genome_type,
                           const EvaluationResult &result)
{
    output << training_seed << ','
           << evaluation_seed << ','
           << genome_type << ','
           << result.food_eaten << ','
           << std::fixed << std::setprecision(6)
           << result.survival_time << ','
           << result.fitness << '\n';
}

}

int main()
{
    constexpr size_t population = 50;
    constexpr size_t food_count = 100;
    constexpr int generations = 20;
    constexpr int steps_per_generation = 3600;
    constexpr float dt = 1.0f / 60.0f;
    const std::vector<std::uint32_t> training_seeds = {42, 123, 777};
    const std::vector<std::uint32_t> evaluation_seeds = {2027, 2028, 2029, 2030, 2031};

    std::ofstream csv("evolution_results.csv");
    if (!csv)
    {
        std::cerr << "Failed to open evolution_results.csv\n";
        return 1;
    }
    csv << "seed,generation,best_fitness,average_fitness,total_food_eaten,"
           "average_food_eaten,survival_rate,average_survival_time\n";

    std::ofstream evaluation_csv("evaluation_results.csv");
    if (!evaluation_csv)
    {
        std::cerr << "Failed to open evaluation_results.csv\n";
        return 1;
    }
    evaluation_csv << "training_seed,evaluation_seed,genome_type,"
                      "food_eaten,survival_time,fitness\n";

    InputManager config = make_config();

    for (std::uint32_t training_seed : training_seeds)
    {
        World world(config, training_seed);
        world.init(population, food_count, 800.0f, 600.0f);
        Genome initial_best;
        bool initial_best_saved = false;

        for (int generation = 1; generation <= generations; ++generation)
        {
            for (int step = 0; step < steps_per_generation; ++step)
            {
                world.step(dt);
            }

            world.next_generation();
            if (generation == 1)
            {
                initial_best = world.get_best_genome();
                initial_best_saved = true;
            }
            csv << training_seed << ','
                << generation << ','
                << world.get_best_fitness() << ','
                << world.get_avg_fitness() << ','
                << world.get_total_food_eaten() << ','
                << world.get_avg_food_eaten() << ','
                << world.get_survival_rate() << ','
                << world.get_avg_survival_time() << '\n';
        }

        if (!initial_best_saved)
        {
            std::cerr << "Failed to save the first-generation baseline\n";
            return 1;
        }

        Genome evolved_best = world.get_best_genome();

        for (std::uint32_t evaluation_seed : evaluation_seeds)
        {
            append_evaluation_row(evaluation_csv, training_seed, evaluation_seed, "baseline",
                                  evaluate(initial_best, evaluation_seed));
            append_evaluation_row(evaluation_csv, training_seed, evaluation_seed, "evolved",
                                  evaluate(evolved_best, evaluation_seed));
        }

        std::cout << "Completed training seed " << training_seed << '\n';
    }

    csv.close();
    evaluation_csv.close();
    std::cout << "Wrote evolution_results.csv and evaluation_results.csv\n";
    return 0;
}
