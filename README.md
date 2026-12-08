# game-programming-project2

## Power Runner

This game is a simple platformer where you collect batteries avoid enemies and their projectiles and try to make it through the door and to the reactor at the end after collecting the core, there is one checkpoint in the second level and there are breakable platforms so don't stand in one place too long. UPDATE - 3 levels now so the third level can show off camera tricks. UPDATE - the game now runs on Box2D physics and there is a 4th level, the Physics Lab, where you can spawn, push, launch, spin and delete crates, and stack them to reach the last battery.

![Level 1](https://github.com/Grum4799/game-programming-project2/blob/main/docs/1stSS.png?raw=true)
![Level 2](https://github.com/Grum4799/game-programming-project2/blob/main/docs/2ndSS.png?raw=true)
![Level 3](https://github.com/Grum4799/game-programming-project2/blob/main/docs/3rdSS.png?raw=true)
![Level 4](https://github.com/Grum4799/game-programming-project2/blob/main/docs/4thSS.png?raw=true)

## Controls
- **A / D** or **Left / Right** - move
- **Space**, **W** or **Up** - jump
- **Left click** - spawn a crate at the mouse
- **Right click** - delete the crate, drone or energy ball under the mouse
- **F** (hold) - push nearby crates away (force)
- **E** - launch nearby crates upward (linear velocity)
- **R** - spin nearby crates (angular velocity)
- **Q** - turn the laser on or off (raycast, on by default in level 4)
- **1 - 4** - jump straight to a level
- **Esc** - quit

## Building and Running
Command Line instructions
```
cmake --preset windows
cmake --build --preset windows
```
Then just go to your build/Debug folder inside of the project and run PowerRunner.exe

## AI Assistance
ai was used to help debug and understand the concepts that were used in the game along with some explanations of more specific things
the work is mine however

## How the engine works
Every object in the game is a `GameObject`, and its behavior comes from the components attached to it. Objects are built from JSON. `assets/prefabs.json` lists the components for each kind of object, and the level files place those objects and change their values. A factory (`ComponentFactory`) uses a map of component names to functions to create each component and add it to the object. The engine also owns a static Box2D world that steps every frame with deltaTime, and every Body component owns a Box2D body whose userData points back to its `GameObject`.

## Changes
Textures now load at startup from a JSON file (assets.json) into a map, so any texture can be looked up by name. A new View class follows the player and stops at the level edges, and sprites are drawn relative to it, shown off in a new level 3 that’s three screens wide (level 2 now ends at an exit door that leads into it). The game loop also aims for a target frame rate you can change (60 FPS by default), waiting only for the time left in each frame, and all movement and physics use deltaTime so they behave the same at any frame rate.

Box2D (2.4.1) now handles all the physics. Platforms and walls are static bodies, the player, crates and energy balls are dynamic bodies, and drones and pickups are kinematic, with each body's userData storing its `GameObject` so it can be found during contacts, queries and raycasts. A contact listener tells components when bodies start and stop touching, which is how hazards, batteries, checkpoints and the goal work now, and crates flash orange when they hit something. Crates can be added and removed while playing, pushed with forces, launched with linear velocity and spun with angular velocity, an AABB query finds what's under the mouse or near the player (drawn as a yellow box), and a raycast laser from the player to the mouse stops at the first thing it hits. Level 3 now ends at an exit door that leads into level 4, the Physics Lab, which has walls, a ramp, crate stacks and a battery that's too high to jump to without stacking crates.

## Components
| Component | What it does |
|---|---|
| **Body** | Creates the object's Box2D body (static, dynamic or kinematic), keeps its position, velocity and angle in sync, and can apply forces, impulses and velocities |
| **Sprite** | Draws the object's image, flips it to face the direction it is moving, and tiles it for platforms, walls and the rotated ramp |
| **Controller** | Reads keyboard input to move the player with linear velocity and jump with an impulse |
| **Health** | Gives the player 3 lives, respawns them at the checkpoint when hit, and restarts the level when all lives are gone |
| **PatrolChase** | Enemy AI that patrols back and forth and chases the player when they get close |
| **Shooter** | Makes enemies shoot energy balls at the player. The balls are created during gameplay |
| **Projectile** | Removes an energy ball when it hits a wall or after a few seconds |
| **Hazard** | Hurts the player while they are in contact (enemies and energy balls) |
| **Breakable** | Makes a platform shake, break after being stood on too long, and come back later |
| **Pickup** | Batteries and the power core, which are collected on contact |
| **Goal** | The exit door and reactor, which unlock once enough power is collected |
| **Checkpoint** | Sets where the player respawns when the player touches it |
| **PhysicsTools** | Lets the player spawn and delete crates, push, launch and spin them, and fire the raycast laser |
| **ImpactFlash** | Makes crates flash orange when the contact listener reports a hit |
