/**
 * @file component.hpp
 * @brief ECS component storage and management
 */

#pragma once
#include <unordered_map>
#include <vector>
#include <typeindex>
#include <memory>
#include <stdexcept>
#include "entity.hpp"

/**
 * @brief Base interface so different component types can be stored together
 */
class IComponentArray
{
public:
    virtual ~IComponentArray() = default;

    /// Remove component belonging to an entity (no-op if missing)
    virtual void RemoveEntity(uint32_t entity_id) = 0;
};

/**
 * @brief Stores components of one type T indexed by entity ID
 */
template <typename T>
class ComponentArray : public IComponentArray
{
private:
    std::unordered_map<uint32_t, T> entity_to_component;

public:
    /// Add or replace a component for an entity
    void Add(uint32_t entity_id, T component)
    {
        entity_to_component[entity_id] = component;
    }

    /// Get a component or throw if missing
    T &Get(uint32_t entity_id)
    {
        auto it = entity_to_component.find(entity_id);
        if (it == entity_to_component.end())
        {
            throw std::runtime_error("Component not found for entity");
        }
        return it->second;
    }

    /// Check if component exists for entity
    bool Has(uint32_t entity_id) const
    {
        return entity_to_component.find(entity_id) != entity_to_component.end();
    }

    /// Remove one instance
    void Remove(uint32_t entity_id)
    {
        entity_to_component.erase(entity_id);
    }

    /// Implement IComponentArray erase
    void RemoveEntity(uint32_t entity_id) override
    {
        Remove(entity_id);
    }

    /// Iterate over all components of this type
    auto &GetAll()
    {
        return entity_to_component;
    }

    const auto &GetAll() const
    {
        return entity_to_component;
    }
};

/**
 * @brief Manages component arrays for all types
 *
 * Uses runtime type lookup (std::type_index) to store and retrieve arrays.
 * New component types are automatically registered on first access.
 */
class ComponentManager
{
private:
    std::unordered_map<std::type_index, std::shared_ptr<IComponentArray>> component_arrays;

    /// Get storage for type T, creating if needed
    template <typename T>
    std::shared_ptr<ComponentArray<T>> GetComponentArray()
    {
        auto type = std::type_index(typeid(T));

        auto it = component_arrays.find(type);
        if (it == component_arrays.end())
        {
            // lazy registration
            auto arr = std::make_shared<ComponentArray<T>>();
            component_arrays[type] = arr;
            return arr;
        }
        return std::static_pointer_cast<ComponentArray<T>>(it->second);
    }

public:
    /// Optional explicit registration (mostly for awareness/debugging)
    template <typename T>
    void RegisterComponent()
    {
        auto type = std::type_index(typeid(T));
        if (!component_arrays.count(type))
        {
            component_arrays[type] = std::make_shared<ComponentArray<T>>();
        }
    }

    // Convenience wrappers: accept Entity or raw ID
    template <typename T>
    void AddComponent(Entity e, T component)
    {
        AddComponent<T>(e.get_id(), component);
    }

    template <typename T>
    void AddComponent(uint32_t entity_id, T component)
    {
        GetComponentArray<T>()->Add(entity_id, component);
    }

    template <typename T>
    T &GetComponent(Entity e)
    {
        return GetComponent<T>(e.get_id());
    }

    template <typename T>
    T &GetComponent(uint32_t entity_id)
    {
        return GetComponentArray<T>()->Get(entity_id);
    }

    template <typename T>
    bool HasComponent(Entity e)
    {
        return HasComponent<T>(e.get_id());
    }

    template <typename T>
    bool HasComponent(uint32_t entity_id)
    {
        return GetComponentArray<T>()->Has(entity_id);
    }

    template <typename T>
    void RemoveComponent(Entity e)
    {
        RemoveComponent<T>(e.get_id());
    }

    template <typename T>
    void RemoveComponent(uint32_t entity_id)
    {
        GetComponentArray<T>()->Remove(entity_id);
    }

    /// Used by systems to iterate all entities with component T
    template <typename T>
    auto &GetAllComponents()
    {
        return GetComponentArray<T>()->GetAll();
    }

    /// Remove an entity from all component types
    void RemoveEntity(Entity e)
    {
        RemoveEntity(e.get_id());
    }

    /// Called when destroying an entity
    void RemoveEntity(uint32_t entity_id)
    {
        for (auto &[_, array] : component_arrays)
        {
            array->RemoveEntity(entity_id);
        }
    }
};
