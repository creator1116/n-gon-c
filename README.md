# n-gon — C port

Faithful C99 port of the core of [n-gon](https://landgreen.github.io/n-gon/)
(original game by Ross Landgreen). Player movement, physics, the bullet
system with 4 guns, and the gauntlet level — with the real constants and
logic, verified by 42 behavioral tests.

## Build

    make            # SDL2 build if available (apt: libsdl2-dev, needs >= 2.0.18)
    make headless   # no-dependency build of the test suite
    make test       # run the 42-check verification suite

## Play (SDL build)

A/D move · W/space jump · S crouch · mouse aim · left-click fire · ESC quit

## Continue the port

Read PORTING_GUIDE.md — it maps every JS file to its C module and gives
the closure→function-pointer recipe the remaining guns/mobs/levels follow.
