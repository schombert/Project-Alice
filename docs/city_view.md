# City view

Float over a province as a town, in the spirit of the old Total War settlement view.
Work happens on the branch `city-view`.

## State

- Done: a scene (`in_game_city_view`) that replaces the map, a button in the province window header, mouse and keyboard control, four times of day, shadows, water, trees, city walls. The town follows the province's population and fort level while the game runs.
- Only Copenhagen (province 372) has a town file.
- In the browser prototype but not here yet: ships, trains, factories with smoke, windmills, place names, street level.
- Not started: a generator that invents a town for any other province.

## Code

- `src/city/city_gl.*` draws a town. It knows nothing about the game: it gets a town file, four pictures, a camera and a `look` (year, walls, time, hour).
- `src/city/city_scene.*` connects it to the game: scene properties, input, and the numbers read from the province.
- Hooks: `game_scene.cpp` (`switch_scene`), `system_state.cpp` and `user_interactions.cpp` (mouse), `gui_province_window.cpp` (button), `assets/alice.gui`, `assets/alice.gfx`, `assets/localisation/en-US/alice.csv`.

## Files per province, in `assets/city`

Named by the province id from the game files. Pictures must be PNG, because JPEG reading is switched off in this project.

- `372_land.png` countryside, `372_town.png` built-up ground, `372_far.png` the wider land.
- `372_mask.png` red: year a spot is built over, minus 1740 (255 is never). Green: zone kept clear while the walls stand. Blue: moat.
- `372.city` little-endian: `CITY`, then version 1, number of parts and number of blocks (7) as u32. Per part: x and z offset (f32), first index, index count, base vertex (u32). Then seven block lengths (u32) and the blocks:
  1. vertices, 28 bytes: position 4 x i16 (5 cm units), life 4 x i16, normal 4 x i8, linear colour 4 x u8, info 4 x u8
  2. indices, u32
  3. trees, 7 x i16: x and y in 1/8 m, height and radius in 1/10 m, birth year, death year, flag
  4. to 7. western and eastern earthworks: positions 3 x i16 and indices u32

`life` is birth year, death year, and a flag: 1 only without walls, 2 only with walls. Everything rises and sinks from these in the shader, so changing the year costs nothing.
`info` is storey height x 10, window style (0 none, 1 house, 2 works), a random seed, and wall height x 2.

The ground is 6.8 km square with its middle at 0, 0. X is east, Z is south.

## Population to size

`year_of` in `city_scene.cpp` turns townspeople (everyone but farmers, labourers and slaves, times four) into the year the real Copenhagen was that big. The generator will need something more general.

## Building

Pushing to `city-view` builds a Windows package in Actions. It reuses the last build, so small changes are quick.
