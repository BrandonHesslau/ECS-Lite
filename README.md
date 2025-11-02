## ECS-Lite

A small, header-only **Entity-Component-System** framework written in modern C++ (C++17+).  
This project was built primarily as a **learning exercise** to better understand the fundamentals of ECS architecture, data-oriented design, and template-based component management.

### Goals

- Practice clean separation of **data (components)** and **logic (systems)**
- Explore type-safe component lookup using templates
- Experiment with minimal runtime overhead approaches
- Build a foundation that could be expanded into a real engine later

### Features

- Simple `Entity` handle with ID recycling
- Component storage and lookup with:
  - Automatic type registration
  - O(1) access by entity ID
- Systems executed in deterministic order by `SystemManager`
- Header-only, easy to integrate into other hobby projects

### Architecture Overview

| Part | Responsibility |
|------|----------------|
| **Entity** | Just a unique ID — no data or logic |
| **Components** | Plain data structs stored by type |
| **Systems** | Game logic that updates components each frame |
| **SystemManager** | Runs systems in order |
| **ComponentManager** | Adds/gets/removes components |

### 📌 Basic Example

```cpp
ComponentManager components;
SystemManager systems;

Entity player;

// Attach some data
components.AddComponent(player, Position{0, 0});
components.AddComponent(player, Velocity{1, 0});

// Register a system
systems.RegisterSystem<MovementSystem>();

// Run a frame
const float dt = 1.0f / 60.0f;
systems.Update(components, dt);
```