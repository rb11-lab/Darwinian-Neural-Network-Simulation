#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "../World.hpp"

namespace {

int failures = 0;

void check(bool condition, const std::string &message)
{
    if (!condition)
    {
        std::cerr << "[FAILED] " << message << '\n';
        ++failures;
    }
}

void check_close(float actual, float expected, float tolerance, const std::string &message)
{
    check(std::fabs(actual - expected) <= tolerance,
          message + " (actual=" + std::to_string(actual) +
          ", expected=" + std::to_string(expected) + ")");
}

InputManager make_config()
{
    InputManager config;
    config.input_nodes = 3;
    config.hidden_nodes = 4;
    config.output_nodes = 2;
    return config;
}

Genome make_genome(size_t size, float value)
{
    Genome genome;
    genome.weights.assign(size, value);
    return genome;
}

bool genomes_equal(const Genome &a, const Genome &b)
{
    return a.weights == b.weights;
}

void test_neural_network_forward_pass()
{
    InputManager config = make_config();

    NeuralNetwork zero_network(config, make_genome(20, 0.0f));
    std::vector<float> zero_inputs = {1.0f, -2.0f, 0.5f};
    std::vector<float> zero_outputs = zero_network.feed_forwards(zero_inputs);
    check(zero_outputs.size() == 2, "TestNeuralNetworkForwardPass: zero network output count");
    check_close(zero_outputs[0], 0.0f, 0.00001f, "TestNeuralNetworkForwardPass: zero output 0");
    check_close(zero_outputs[1], 0.0f, 0.00001f, "TestNeuralNetworkForwardPass: zero output 1");

    Genome one_genome = make_genome(20, 0.0f);
    one_genome.weights[0] = 1.0f;
    one_genome.weights[12] = 1.0f;
    NeuralNetwork one_network(config, one_genome);
    std::vector<float> outputs = one_network.feed_forwards({1.0f, 0.0f, 0.0f});
    check(outputs.size() == 2, "TestNeuralNetworkForwardPass: nonzero network output count");
    check_close(outputs[0], std::tanh(std::tanh(1.0f)), 0.00001f,
               "TestNeuralNetworkForwardPass: nonzero output 0");
    check_close(outputs[1], 0.0f, 0.00001f,
               "TestNeuralNetworkForwardPass: nonzero output 1");
}

void test_genome_crossover()
{
    Genome parent_a = make_genome(20, 1.0f);
    Genome parent_b = make_genome(20, -1.0f);
    Genome copy_a = parent_a;
    Genome copy_b = parent_b;
    std::mt19937 rng(12345);

    Genome child = Genome::crossover(parent_a, parent_b, rng);
    check(child.weights.size() == 20, "TestGenomeCrossover: child size");
    bool valid_weights = std::all_of(child.weights.begin(), child.weights.end(),
        [](float weight) { return weight == 1.0f || weight == -1.0f; });
    check(valid_weights, "TestGenomeCrossover: every child weight comes from a parent");
    check(genomes_equal(parent_a, copy_a), "TestGenomeCrossover: parent A unchanged");
    check(genomes_equal(parent_b, copy_b), "TestGenomeCrossover: parent B unchanged");
}

void test_genome_mutation()
{
    std::mt19937 rng(9876);

    Genome no_mutation = make_genome(20, 0.25f);
    Genome no_mutation_copy = no_mutation;
    no_mutation.mutate(0.0f, 0.1f, rng);
    check(genomes_equal(no_mutation, no_mutation_copy),
          "TestGenomeMutation: zero mutation rate leaves weights unchanged");

    Genome zero_strength = make_genome(20, -0.25f);
    Genome zero_strength_copy = zero_strength;
    zero_strength.mutate(1.0f, 0.0f, rng);
    check(genomes_equal(zero_strength, zero_strength_copy),
          "TestGenomeMutation: zero mutation strength leaves weights unchanged");

    Genome mutation = make_genome(20, 0.0f);
    Genome mutation_copy = mutation;
    mutation.mutate(1.0f, 0.1f, rng);
    bool changed = false;
    for (size_t i = 0; i < mutation.weights.size(); ++i)
    {
        if (mutation.weights[i] != mutation_copy.weights[i])
        {
            changed = true;
        }
    }
    check(changed, "TestGenomeMutation: positive mutation changes at least one weight");
    check(std::all_of(mutation.weights.begin(), mutation.weights.end(),
                      [](float weight) { return std::isfinite(weight); }),
          "TestGenomeMutation: resulting weights are finite");
}

void test_agent_metabolism()
{
    InputManager config = make_config();
    Agent agent(config, make_genome(20, 0.0f));
    agent.reset({100.0f, 100.0f}, 0.0f);
    Map map;
    map.width = 400.0f;
    map.height = 400.0f;

    const Vec2 food = {300.0f, 300.0f};
    check_close(agent.energy_value(), 100.0f, 0.0001f,
                "TestAgentMetabolism: initial energy");
    check(agent.is_alive_value(), "TestAgentMetabolism: initially alive");

    for (int i = 0; i < 600; ++i)
        agent.update(1.0f / 60.0f, food, map);
    check_close(agent.energy_value(), 80.0f, 0.5f,
                "TestAgentMetabolism: energy after 10 seconds");
    check(agent.is_alive_value(), "TestAgentMetabolism: alive after 10 seconds");

    for (int i = 0; i < 1800; ++i)
        agent.update(1.0f / 60.0f, food, map);
    check_close(agent.energy_value(), 20.0f, 0.5f,
                "TestAgentMetabolism: energy after 40 seconds");
    check(agent.is_alive_value(), "TestAgentMetabolism: alive after 40 seconds");

    for (int i = 0; i < 660; ++i)
        agent.update(1.0f / 60.0f, food, map);
    check_close(agent.energy_value(), 0.0f, 0.0001f,
                "TestAgentMetabolism: energy after 51 seconds");
    check(!agent.is_alive_value(), "TestAgentMetabolism: dead after 51 seconds");
}

void test_elitism()
{
    InputManager config = make_config();
    World world(config, 2468);
    world.init(10, 20, 400.0f, 400.0f);

    for (int i = 0; i < 300; ++i)
        world.step(1.0f / 60.0f);

    std::vector<Agent> ranked(world.get_agents().begin(), world.get_agents().end());
    std::sort(ranked.begin(), ranked.end(),
              [](const Agent &a, const Agent &b) {
                  return a.fitness_value() > b.fitness_value();
              });
    std::vector<Genome> elite_genomes;
    for (size_t i = 0; i < 2; ++i)
        elite_genomes.push_back(ranked[i].get_genome());

    world.next_generation();

    check(world.get_agents().size() == 10, "TestElitism: population size remains 10");
    check(world.get_elite_count() == 2, "TestElitism: elite count is 2");
    for (size_t i = 0; i < 2; ++i)
    {
        check(genomes_equal(world.get_agents()[i].get_genome(), elite_genomes[i]),
              "TestElitism: elite genome preserved");
        check_close(world.get_agents()[i].energy_value(), 100.0f, 0.0001f,
                    "TestElitism: elite energy restored");
        check_close(world.get_agents()[i].fitness_value(), 0.0f, 0.0001f,
                    "TestElitism: elite fitness reset");
    }
}

bool worlds_match(const World &a, const World &b)
{
    const std::vector<Agent> &agents_a = a.get_agents();
    const std::vector<Agent> &agents_b = b.get_agents();
    if (agents_a.size() != agents_b.size())
        return false;

    for (size_t i = 0; i < agents_a.size(); ++i)
    {
        if (agents_a[i].pos_value().x != agents_b[i].pos_value().x ||
            agents_a[i].pos_value().y != agents_b[i].pos_value().y ||
            agents_a[i].get_heading() != agents_b[i].get_heading() ||
            agents_a[i].fitness_value() != agents_b[i].fitness_value() ||
            agents_a[i].energy_value() != agents_b[i].energy_value() ||
            !genomes_equal(agents_a[i].get_genome(), agents_b[i].get_genome()))
        {
            return false;
        }
    }

    const std::vector<Food> &foods_a = a.get_foods();
    const std::vector<Food> &foods_b = b.get_foods();
    if (foods_a.size() != foods_b.size())
        return false;
    for (size_t i = 0; i < foods_a.size(); ++i)
    {
        if (foods_a[i].pos.x != foods_b[i].pos.x ||
            foods_a[i].pos.y != foods_b[i].pos.y ||
            foods_a[i].is_eaten != foods_b[i].is_eaten)
        {
            return false;
        }
    }

    return a.get_best_fitness() == b.get_best_fitness() &&
           a.get_avg_fitness() == b.get_avg_fitness();
}

void test_deterministic_simulation()
{
    InputManager config = make_config();
    World world_a(config, 13579);
    World world_b(config, 13579);
    world_a.init(20, 30, 400.0f, 300.0f);
    world_b.init(20, 30, 400.0f, 300.0f);

    for (int i = 0; i < 200; ++i)
    {
        world_a.step(1.0f / 60.0f);
        world_b.step(1.0f / 60.0f);
    }
    world_a.next_generation();
    world_b.next_generation();

    for (int i = 0; i < 200; ++i)
    {
        world_a.step(1.0f / 60.0f);
        world_b.step(1.0f / 60.0f);
    }
    world_a.next_generation();
    world_b.next_generation();

    for (int i = 0; i < 100; ++i)
    {
        world_a.step(1.0f / 60.0f);
        world_b.step(1.0f / 60.0f);
    }

    check(worlds_match(world_a, world_b),
          "TestDeterministicSimulation: identical worlds produce identical state");
}

void test_invalid_arguments()
{
    InputManager config = make_config();

    bool wrong_weights_thrown = false;
    try
    {
        NeuralNetwork(config, make_genome(19, 0.0f));
    }
    catch (const std::invalid_argument &)
    {
        wrong_weights_thrown = true;
    }
    check(wrong_weights_thrown, "TestInvalidArguments: wrong NN weight count");

    bool wrong_inputs_thrown = false;
    try
    {
        NeuralNetwork network(config, make_genome(20, 0.0f));
        network.feed_forwards({1.0f, 0.0f});
    }
    catch (const std::invalid_argument &)
    {
        wrong_inputs_thrown = true;
    }
    check(wrong_inputs_thrown, "TestInvalidArguments: wrong NN input count");

    bool mismatch_thrown = false;
    try
    {
        std::mt19937 rng(1);
        Genome::crossover(make_genome(19, 1.0f), make_genome(20, -1.0f), rng);
    }
    catch (const std::invalid_argument &)
    {
        mismatch_thrown = true;
    }
    check(mismatch_thrown, "TestInvalidArguments: incompatible genomes");

    bool bad_mutation_thrown = false;
    try
    {
        std::mt19937 rng(2);
        Genome genome = make_genome(20, 0.0f);
        genome.mutate(-0.1f, 0.1f, rng);
    }
    catch (const std::invalid_argument &)
    {
        bad_mutation_thrown = true;
    }
    check(bad_mutation_thrown, "TestInvalidArguments: bad mutation parameters");

    bool bad_mutation_finite_thrown = false;
    try
    {
        std::mt19937 rng(3);
        Genome genome = make_genome(20, 0.0f);
        genome.mutate(std::numeric_limits<float>::quiet_NaN(), 0.1f, rng);
    }
    catch (const std::invalid_argument &)
    {
        bad_mutation_finite_thrown = true;
    }
    check(bad_mutation_finite_thrown, "TestInvalidArguments: non-finite mutation parameters");

    bool zero_population_thrown = false;
    try
    {
        World world(config, 4);
        world.init(0, 10, 400.0f, 400.0f);
    }
    catch (const std::invalid_argument &)
    {
        zero_population_thrown = true;
    }
    check(zero_population_thrown, "TestInvalidArguments: zero population");

    bool negative_timestep_thrown = false;
    try
    {
        World world(config, 5);
        world.init(10, 10, 400.0f, 400.0f);
        world.step(-1.0f / 60.0f);
    }
    catch (const std::invalid_argument &)
    {
        negative_timestep_thrown = true;
    }
    check(negative_timestep_thrown, "TestInvalidArguments: negative timestep");
}

} // namespace

int main()
{
    test_neural_network_forward_pass();
    test_genome_crossover();
    test_genome_mutation();
    test_agent_metabolism();
    test_elitism();
    test_deterministic_simulation();
    test_invalid_arguments();

    if (failures != 0)
    {
        std::cerr << failures << " test assertion(s) failed\n";
        return 1;
    }

    std::cout << "All simulation tests passed\n";
    return 0;
}
