# Mega Super Fighter Challenge
for the [Picocomputer 6502](https://picocomputer.github.io/)

Download the latest pacakge: [2025.12.11/v0.91](https://github.com/jasonfrowe/RPMegaFighter/releases/download/v0.91/rpmegafighter_v091.zip)  

<!-- rp6502
preset: llvm-mos/Release
publish: rpmegafighter.zip
frames: 300
-->
[![Gameplay](images/gameplay.gif)](https://jasonfrowe.github.io/RPMegaFighter/rpmegafighter/)

▶ **[Play it in your browser](https://jasonfrowe.github.io/RPMegaFighter/rpmegafighter/)**

## Overview
Dive into an epic space battle where you are the
last hope against an overwhelming armada of
alien ships. In Mega Super Fighter Challenge,
your mission is to destroy as many enemy ships
as possible before they can obliterate you. The
first player to reach 100 points triumphs in this
high-intensity space shooter.
Each level brings new challenges and new power-
ups.

Choose **START** to begin the game.

## Controls

| Action | Gamepad | Keyboard |
|---|---|---|
| **Turn** | Stick or D-pad, left and right | Left, Right |
| **Thrust** | Stick or D-pad, up | Up |
| **Reverse engines** | Stick or D-pad, down | Down |
| **Main gun** | A | Space |
| **Spread gun** (slow, limited range) | X | C |
| **Pause** | Start | Enter or Esc |

The menus work with either: up and down, then the main gun or Start. **Pause** has *Resume*, *End game* and *Quit*;
the title has *Quit* too. A minute on the title without a button shows a demo.

### Controller Configuration
If the default controls do not suit your gamepad, you can remap them using the included helper program.

1.  Run `gamepad_mapper.rp6502`.
2.  Follow the on-screen prompts to press the specific buttons you wish to map to game actions.
3.  Your settings are automatically saved to a file named `JOYSTICK.DAT`.
4.  Run `rpmegafighter.rp6502`. The game will detect and load your custom configuration automatically.

**To reset to default controls:** Simply delete the `JOYSTICK.DAT` file from your storage.

## Points Strategy
**Scoring Points:**
- Basic Enemy Ships: **1 point**.
- Small Asteroid: **2 points**.
- Medium Asteroid: **7 points**.
- Large Asteroid: **15 points**.

**Losing Points (Enemy Score):**
- If the enemy shoots you, the enemy gets **1 point**.
- If you crash into an enemy ship, the enemy gets **2 points**.

## Asteroid Hazards
The battlefield is cluttered with dangerous space debris. You must blast them apart to clear a path.

- **Large Asteroids:** Massive rotating rocks that require sustained fire to destroy. When broken, they split into two medium asteroids. 
  - **WARNING:** Crashing into a large asteroid results in **Immediate Game Over**.
- **Medium Asteroids:** Faster remnants. They split into two small rocks when destroyed. 
  - *Penalty:* Crashing into these removes **20 points** from your score.
- **Small Asteroids:** Fast-moving debris. 
  - *Penalty:* Crashing into these removes **10 points** from your score.

## Heads Up Display

The line at the top has your points on the left, in blue, and the enemy's on
the right, in yellow: a number each, and a bar that grows towards the middle.
When one side gets close to 100 its bar turns red, as that side is about to win.
Between them are the game score and the level.
Try to get the best score possible to impress your
friends.

## Enemies

**Basic Fighter**
Harmless on its own, but can be overwhelming in
large numbers. Fires a single shot towards the
player. Moves in diagonal patterns across the 
screen towards your fighter craft.

**Your Space Fighter**
Your fighter is equipped with all the tools necessary to
survive wave after wave of enemies.
Use the **A** button to fire your automatic primary
weapon. With its high rate of fire, it is very effective against
fighters at close and far range.

The **X** button fires a spread shot of 3 projectiles.
It is very effective against close-by enemies and
enemies travelling in packs. It has a much slower
rate of fire.

Look for **Power Ups** that appear after destroying enemies. 
These power ups will enhance your weapon system to deal
with the horde of enemies.

## Levels
As you progress through levels, the difficulty
increases. Enemy ships become faster and more
numerous, requiring superior piloting skills and
strategic shooting. The ultimate challenge awaits
in later levels with powerful alien commanders
that demand precision and quick reflexes.

## Game Over
If your spaceship is destroyed or you run out of
lives, the game ends. However, fear not! You can
restart and continue your battle against the ever-
growing hordes of enemies in hopes of achieving
victory.

## Technical Details
- **Platform:** [Picocomputer 6502](https://picocomputer.github.io/)
- **Developer:** Jason Rowe
  - email: jason@jasonrowe.org
- **Release Date:** Alpha - 2025-12-03

## Build Option: ENABLE_INPUT_TEST

The project includes a small, optional interactive input test (`init_input_system_test()`) that helps exercise and verify gamepad/button mappings at startup. This test is not compiled into the default build.

- Default: `ENABLE_INPUT_TEST` is **OFF**.
- When enabled, the test is compiled into the `rpmegafighter` binary and runs once at startup; it prints mapped action press/release events for player 0 and exits when the PAUSE/START action is pressed.

To enable the test for a local build, configure CMake with the option enabled and then build:

```bash
cmake --preset llvm-mos/Release -DENABLE_INPUT_TEST=ON
cmake --build --preset llvm-mos/Release
```

To disable the test, omit the option (the default) or explicitly set it to `OFF`:

```bash
cmake --preset llvm-mos/Release -DENABLE_INPUT_TEST=OFF
cmake --build --preset llvm-mos/Release
```

The CMake option is implemented as `ENABLE_INPUT_TEST` and adds the `INPUT_TEST` compile definition to the `rpmegafighter` target when ON.
