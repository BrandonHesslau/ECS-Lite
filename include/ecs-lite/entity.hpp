/**
 * @file entity.hpp
 * @brief Lightweight ECS entity handle with ID recycling
 */

#pragma once
#include <stack>
#include <cstdint>

/**
 * @brief Entity is just a uint32_t ID; data lives in components
 *
 * Notes:
 * - IDs are auto-assigned; destroyed IDs are recycled.
 * - Copying an Entity copies the same ID (shared handle).
 *   If that’s not what you want, delete the copy ops.
 */
class Entity
{
public:
    /// Generate a unique ID (reuses recycled IDs when available)
    Entity() : id(generate_next_id()) {}

    /// The stable identifier for this entity
    uint32_t get_id() const { return id; }

    // Copies share the same ID. Consider deleting these if undesired.
    Entity(const Entity &) = default;
    Entity &operator=(const Entity &) = default;

    /// Return this ID to the recycle pool
    ~Entity() { _recycled_ids.push(id); }

private:
    /// Pool of destroyed IDs
    inline static std::stack<uint32_t> _recycled_ids{};

    uint32_t id{};

    /// Allocate next ID: pop recycled or increment counter
    static uint32_t generate_next_id()
    {
        if (!_recycled_ids.empty())
        {
            uint32_t reused = _recycled_ids.top();
            _recycled_ids.pop();
            return reused;
        }
        static uint32_t current_id = 0;
        return current_id++;
    }
};
