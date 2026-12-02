# FreeRTOS Space Shooter

A two-player space shooter on an **NXP LPC1769** (Cortex-M3) under **FreeRTOS**: every ship and every bullet is its own **real-time task**, and the second player's board is linked over **Ethernet**. A **host simulator** runs the same game code and the same FreeRTOS kernel on Linux, to test it without the board.

> hepia (HES-SO Geneva) · Real-Time Programming · 2024
> Team project: **Adrian Spycher** & Gaspard Le Gouic
> 🎮 [Demo](docs/demo.gif) · 🧪 [Host simulator](sim/)

<p align="center"><img src="docs/demo.gif" width="240" alt="Simulated game on the 240x320 screen: the master ship at the bottom and the slave ship at the top shoot at three enemy ships that wander in the middle and shoot back; the strip below shows each player's lives"></p>
<p align="center"><sub>Recorded in the simulator (both players are bots), not filmed on the board.</sub></p>

## The game

Two myLab2 boards (LPC1769 + 240×320 LCD) play together:

- the **master board** runs the game: the bottom ship (joystick + button A), three enemy ships that move and shoot at random, the bullets, collisions and lives (LEDs);
- the **slave board** controls the top ship: it sends its joystick and button to the master every 10 ms, and receives the full game state back to draw it.

An enemy changes colour as it is hit and dies after 9 hits; destroying one gives a life back to the player who fired. A ship that is hit disappears for 3 s. The game ends when a player has lost 3 lives.

This repository is the **master board's firmware**. The slave board ran a reference program supplied by the course, which is not included.

## How it works

One FreeRTOS task per game entity, each with a fixed period (`vTaskDelayUntil`):

| Task | Instances | Priority | Period | Role |
|---|---|---|---|---|
| `thread_vessel_slave` | 1 | 2 | on each Ethernet frame (10 ms) | moves the top ship and fires from the slave's actions |
| `thread_data_transmission` | 1 | 2 | 10 ms | sends the game state (`master_t`) to the slave board |
| `thread_vessel_master` | 1 | 1 | 12 ms | joystick and button A, lives, death and respawn, game over and restart |
| `thread_spaceship` | 3 | 1 | 25 ms | random moves (new direction every 200 ms), shooting, respawn |
| `thread_bullet` | 5 | 0 (idle) | 10 ms | moves a bullet, detects hits, updates the target |

```mermaid
flowchart LR
    ISR["Ethernet interrupt<br/>slave_info_rx()"] -->|xQueueSendToBackFromISR| Q[("slave_queue")]
    Q -->|xQueueReceive| S["thread_vessel_slave"]
    IN["joystick + button A"] --> M["thread_vessel_master"]
    S --> SP[("sprite[]<br/>shared game state")]
    M --> SP
    E["thread_spaceship x3"] --> SP
    B["thread_bullet x5"] --> SP
    SP -->|each task draws its sprites| LCD["LCD"]
    SP --> T["thread_data_transmission"]
    T -->|master_t every 10 ms| ETH["Ethernet to the slave board"]
```

The scheduler is **cooperative** (`configUSE_PREEMPTION = 0`, set by the course): a task runs until it blocks, and priorities only decide which ready task runs next. Thanks to this, the shared `sprite[]` array and the LCD need no mutex: no task can be interrupted in the middle of a drawing or an update. With a preemptive scheduler they would need one (and `configUSE_MUTEXES` would have to be enabled).

## What we wrote vs. what the course provided

- **Ours** (`firmware/src/`): all the `thread_*.c` tasks, `main.c` on the course template (task creation, Ethernet callback, `reset_sprite`), the sprite drawing in `display.c` (`display_sprite` erases only the strip the sprite left, `erase_sprite`, `display_lifes`) and the game constants and types completed in `game.h`.
- **Course**: the project skeleton, `collisions.c`, the sprites, the board library `libMyLab_lib.a` (LCD, Ethernet, UART, random numbers…) and its headers, the FreeRTOS configuration.

## Host simulator (`sim/`)

The simulator compiles the game sources from `firmware/src/` and the firmware's FreeRTOS V7.5.3 kernel unchanged, with:

- a small **FreeRTOS port for Linux** (`sim/port/`) where tasks are `ucontext` coroutines that switch only inside the kernel, like the cooperative scheduler on the board;
- **simulated time**: the idle hook advances the tick (1 tick = 1 ms), so a 10-minute game runs in about a second and every run is reproducible;
- models of the board based on the course library: the **LCD** (same window/pixel-stream interface and the same bounds check, which stops the board on an out-of-screen drawing), **GPIO inputs**, the **Ethernet** link (the slave's frames arrive as an "interrupt" every 10 ms) and the library's **random generator** (same sequence for the same seed);
- **scenarios**: two bots play through the board inputs; checks look at the game state.

```bash
cd sim
make test        # bullet_speed, restart_hold_fire, respawn_delay, + 10-minute soak games on 5 seeds
make demo.gif    # record a game (needs ffmpeg; gifsicle optional)
./build/sim list # all scenarios
```

Limits: code runs in zero simulated time (CPU load and real timing are not modelled), the LEDs are not modelled (the strip under the GIF shows the lives sent to the slave board), the text font is not the course's, and the slave board's own screen is not simulated.

## Build (firmware)

Import `firmware/` into **MCUXpresso IDE** as an existing project, with the NXP `CMSISv2p00_LPC17xx` project in the same workspace, then build and flash a myLab2 board (LPC1769). The course library `libMyLab_lib.a` is in `firmware/src/`.

## Project structure

```
├── firmware/                 MCUXpresso project of the master board
│   ├── src/                  game tasks, display, main + course library and headers
│   ├── FreeRTOS_src/         FreeRTOS V7.5.3 kernel
│   └── FreeRTOS_include/
├── sim/                      host simulator
│   ├── port/                 FreeRTOS port for Linux (ucontext)
│   ├── include/              FreeRTOS config and stand-ins for the LPC17xx headers
│   ├── hw_lcd.c, hw_board.c  LCD, GPIO, Ethernet and random generator models
│   ├── scenarios.c           bots and checks
│   └── sim.c                 simulated clock, video output, entry point
└── docs/demo.gif
```

## Tech

C · FreeRTOS · real-time tasks and priorities · queues and interrupts · NXP LPC1769 (Cortex-M3) · Ethernet · LCD · MCUXpresso · host simulation and testing · ucontext · Make

## Credits & license

Our code (the game tasks, `display.c`, `main.c`, `game.h` and the simulator) is released under the [MIT license](LICENSE). Game written with Gaspard Le Gouic.

Not covered by that license, included so the project can be read and built:

- **Course material** (hepia, Real-Time Programming, V. Pilloux and F. Vannel): project skeleton, `collisions.c`, sprites, the `MyLab_lib` board library (`libMyLab_lib.a`, debug information stripped) and its headers.
- **FreeRTOS V7.5.3** © Real Time Engineers Ltd., GPL v2 with the FreeRTOS linking exception (see the headers of its files).
- `cr_startup_lpc17.c` © Code Red Technologies (NXP), generated by the IDE.
