/**
 * @file system.hpp
 * @brief Manages and executes ECS systems
 */

#pragma once
#include "component.hpp"
#include <vector>
#include <memory>

/**
 * @brief Base interface for all update systems
 *
 * Systems operate on components every frame.
 * They should not store state — just read/write components.
 */
class ISystem
{
public:
    virtual ~ISystem() = default;

    /// Called once per frame
    virtual void Update(ComponentManager &manager, float delta_time) = 0;
};

/**
 * @brief Stores systems and runs them each frame in order
 */
class SystemManager
{
public:
    /// Order of systems defines execution order
    std::vector<std::unique_ptr<ISystem>> registered_systems;

    /// Run all systems for one frame
    void Update(ComponentManager &manager, float delta_time)
    {
        for (auto &system : registered_systems)
        {
            system->Update(manager, delta_time);
        }
    }

    /**
     * @brief Create & register a system of type SystemType
     *
     * Example:
     *      RegisterSystem<MovementSystem>();
     *      RegisterSystem<RenderSystem>(window);
     */
    template <typename SystemType, typename... Args>
    void RegisterSystem(Args &&...args)
    {
        registered_systems.push_back(
            std::make_unique<SystemType>(std::forward<Args>(args)...));
    }

    /**
     * @brief Register a pre-constructed system
     */
    void RegisterSystem(std::unique_ptr<ISystem> system)
    {
        registered_systems.push_back(std::move(system));
    }
};
