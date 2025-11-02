#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>
#include "../include/ecs-lite/ECS.hpp"

// ============================================================================
// COMPONENT DEFINITIONS
// ============================================================================

struct Transform
{
    float x, y;
    float rotation;
};

struct RigidBody
{
    float vx, vy;
    float mass;
};

struct Health
{
    int current;
    int max;
};

struct Sprite
{
    std::string texture;
    int width, height;
};

// Tag components
struct Player
{
};
struct Enemy
{
};
struct Projectile
{
};

// ============================================================================
// SYSTEM DEFINITIONS
// ============================================================================

class InputSystem : public ISystem
{
public:
    void Update(ComponentManager &manager, float dt) override
    {
        // Simulate player input (in real game, read keyboard/mouse)
        auto &transforms = manager.GetAllComponents<Transform>();

        for (auto &[entity_id, transform] : transforms)
        {
            if (manager.HasComponent<Player>(entity_id) &&
                manager.HasComponent<RigidBody>(entity_id))
            {
                auto &rb = manager.GetComponent<RigidBody>(entity_id);

                // Simulate: Move right slowly
                rb.vx = 30.0f;
                rb.vy = 0.0f;

                std::cout << "[Input] Player velocity set to ("
                          << rb.vx << ", " << rb.vy << ")\n";
            }
        }
    }
};

class AISystem : public ISystem
{
private:
    float time_accumulated = 0.0f;

public:
    void Update(ComponentManager &manager, float dt) override
    {
        time_accumulated += dt;

        auto &transforms = manager.GetAllComponents<Transform>();

        for (auto &[entity_id, transform] : transforms)
        {
            if (manager.HasComponent<Enemy>(entity_id) &&
                manager.HasComponent<RigidBody>(entity_id))
            {
                auto &rb = manager.GetComponent<RigidBody>(entity_id);

                // Simple AI: Move in a circle
                rb.vx = std::cos(time_accumulated) * 50.0f;
                rb.vy = std::sin(time_accumulated) * 50.0f;

                std::cout << "[AI] Enemy " << entity_id
                          << " velocity: (" << rb.vx << ", " << rb.vy << ")\n";
            }
        }
    }
};

class PhysicsSystem : public ISystem
{
public:
    void Update(ComponentManager &manager, float dt) override
    {
        const float GRAVITY = 98.0f; // Pixels per second^2

        auto &rigidbodies = manager.GetAllComponents<RigidBody>();

        for (auto &[entity_id, rb] : rigidbodies)
        {
            // Apply gravity to projectiles
            if (manager.HasComponent<Projectile>(entity_id))
            {
                rb.vy += GRAVITY * dt;
            }

            // Apply velocity to transform
            if (manager.HasComponent<Transform>(entity_id))
            {
                auto &transform = manager.GetComponent<Transform>(entity_id);
                transform.x += rb.vx * dt;
                transform.y += rb.vy * dt;

                std::cout << "[Physics] Entity " << entity_id
                          << " moved to (" << transform.x << ", " << transform.y << ")\n";
            }
        }
    }
};

class CollisionSystem : public ISystem
{
public:
    void Update(ComponentManager &manager, float dt) override
    {
        auto &transforms = manager.GetAllComponents<Transform>();
        std::vector<uint32_t> entities;

        // Gather all entities with transforms
        for (auto &[entity_id, _] : transforms)
        {
            entities.push_back(entity_id);
        }

        // Check collisions between all pairs
        for (size_t i = 0; i < entities.size(); ++i)
        {
            for (size_t j = i + 1; j < entities.size(); ++j)
            {
                uint32_t entity_a = entities[i];
                uint32_t entity_b = entities[j];

                auto &transform_a = manager.GetComponent<Transform>(entity_a);
                auto &transform_b = manager.GetComponent<Transform>(entity_b);

                // Simple circle collision (radius 20)
                float dx = transform_a.x - transform_b.x;
                float dy = transform_a.y - transform_b.y;
                float distance_sq = dx * dx + dy * dy;

                if (distance_sq < 1600.0f) // 40^2 (two 20-radius circles)
                {
                    std::cout << "[Collision] Entity " << entity_a
                              << " collided with Entity " << entity_b << "!\n";

                    // Damage both entities if they have health
                    if (manager.HasComponent<Health>(entity_a))
                    {
                        auto &health = manager.GetComponent<Health>(entity_a);
                        health.current -= 10;
                        std::cout << "  Entity " << entity_a
                                  << " health: " << health.current << "/" << health.max << "\n";
                    }

                    if (manager.HasComponent<Health>(entity_b))
                    {
                        auto &health = manager.GetComponent<Health>(entity_b);
                        health.current -= 10;
                        std::cout << "  Entity " << entity_b
                                  << " health: " << health.current << "/" << health.max << "\n";
                    }
                }
            }
        }
    }
};

class HealthSystem : public ISystem
{
public:
    void Update(ComponentManager &manager, float dt) override
    {
        auto &healths = manager.GetAllComponents<Health>();
        std::vector<uint32_t> dead_entities;

        for (auto &[entity_id, health] : healths)
        {
            if (health.current <= 0)
            {
                std::cout << "[Health] Entity " << entity_id << " has died!\n";
                dead_entities.push_back(entity_id);
            }
        }

        // Remove dead entities
        for (uint32_t entity_id : dead_entities)
        {
            manager.RemoveEntity(entity_id);
            std::cout << "[Health] Entity " << entity_id << " removed from world.\n";
        }
    }
};

class RenderSystem : public ISystem
{
public:
    void Update(ComponentManager &manager, float dt) override
    {
        std::cout << "\n========== RENDER FRAME ==========\n";

        auto &transforms = manager.GetAllComponents<Transform>();

        for (auto &[entity_id, transform] : transforms)
        {
            std::string entity_type = "Unknown";

            if (manager.HasComponent<Player>(entity_id))
                entity_type = "Player";
            else if (manager.HasComponent<Enemy>(entity_id))
                entity_type = "Enemy";
            else if (manager.HasComponent<Projectile>(entity_id))
                entity_type = "Projectile";

            std::cout << "[Render] " << entity_type << " (ID:" << entity_id << ") at ("
                      << transform.x << ", " << transform.y << ")";

            if (manager.HasComponent<Sprite>(entity_id))
            {
                auto &sprite = manager.GetComponent<Sprite>(entity_id);
                std::cout << " [" << sprite.texture << "]";
            }

            if (manager.HasComponent<Health>(entity_id))
            {
                auto &health = manager.GetComponent<Health>(entity_id);
                std::cout << " HP:" << health.current << "/" << health.max;
            }

            std::cout << "\n";
        }

        std::cout << "==================================\n\n";
    }
};

int main()
{
    // Create component manager and system manager
    ComponentManager component_manager;
    SystemManager system_manager;

    // Register all systems in execution order
    std::cout << "[Setup] Registering systems...\n";
    system_manager.RegisterSystem<InputSystem>();
    system_manager.RegisterSystem<AISystem>();
    system_manager.RegisterSystem<PhysicsSystem>();
    system_manager.RegisterSystem<CollisionSystem>();
    system_manager.RegisterSystem<HealthSystem>();
    system_manager.RegisterSystem<RenderSystem>();
    std::cout << "[Setup] Systems registered!\n\n";

    // Create entities
    std::cout << "[Setup] Creating entities...\n";

    // Player entity
    Entity player;
    std::cout << "  Created Player (ID: " << player.get_id() << ")\n";
    component_manager.AddComponent(player, Transform{100.0f, 100.0f, 0.0f});
    component_manager.AddComponent(player, RigidBody{0.0f, 0.0f, 1.0f});
    component_manager.AddComponent(player, Health{100, 100});
    component_manager.AddComponent(player, Sprite{"player.png", 32, 32});
    component_manager.AddComponent(player, Player{});

    // Enemy entity
    Entity enemy;
    std::cout << "  Created Enemy (ID: " << enemy.get_id() << ")\n";
    component_manager.AddComponent(enemy, Transform{200.0f, 100.0f, 0.0f});
    component_manager.AddComponent(enemy, RigidBody{0.0f, 0.0f, 1.0f});
    component_manager.AddComponent(enemy, Health{50, 50});
    component_manager.AddComponent(enemy, Sprite{"enemy.png", 32, 32});
    component_manager.AddComponent(enemy, Enemy{});

    // Projectile entity (with gravity)
    Entity projectile;
    std::cout << "  Created Projectile (ID: " << projectile.get_id() << ")\n";
    component_manager.AddComponent(projectile, Transform{150.0f, 50.0f, 0.0f});
    component_manager.AddComponent(projectile, RigidBody{0.0f, -50.0f, 0.1f});
    component_manager.AddComponent(projectile, Sprite{"bullet.png", 8, 8});
    component_manager.AddComponent(projectile, Projectile{});

    // Static object (no rigidbody, won't move)
    Entity obstacle;
    std::cout << "  Created Obstacle (ID: " << obstacle.get_id() << ")\n";
    component_manager.AddComponent(obstacle, Transform{250.0f, 150.0f, 0.0f});
    component_manager.AddComponent(obstacle, Sprite{"rock.png", 64, 64});

    std::cout << "[Setup] All entities created!\n\n";

    // Game loop simulation
    std::cout << "    STARTING GAME LOOP\n";

    const float dt = 0.5f; // 0.5 seconds per frame (slow for demonstration)
    const int num_frames = 5;

    for (int frame = 0; frame < num_frames; ++frame)
    {
        std::cout << "FRAME " << frame + 1 << " (dt=" << dt << "s)\n";
        // Update all systems
        system_manager.Update(component_manager, dt);

        // Simulate frame delay
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    return 0;
}