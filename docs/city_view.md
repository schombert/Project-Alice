# City view

Float over a province as a town, in the spirit of the old Total War settlement view.
Work happens on the branch `city-view`.

## State

- Done: a scene (`in_game_city_view`) that replaces the map, a button in the province window header, mouse and keyboard control, four times of day, shadows, water, trees, city walls. The town follows the province's population and fort level while the game runs.
- Copenhagen (province 372) has a town file in `assets/city`. Every other province on land gets an invented town.
- In the browser prototype but not here yet: ships, trains, factories with smoke, turning windmill sails, place names, street level.

## Code

- `src/city/city_gl.*` draws a town. It knows nothing about the game: it gets a town file, four pictures, a camera and a `look` (year, walls, time, hour).
- `src/city/city_scene.*` connects it to the game: scene properties, input, and the numbers read from the province.
- `src/city/city_gen.*` invents a town when there is no town file. It knows nothing about the game or the graphics, and returns the same bytes and pictures a baked town would have.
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

## Copenhagen

The five `372` files were made from the browser prototype "Victoria 2 city view", which is in `tools/city_bake/prototype`, by running its own code for houses, towers and windmills and saving the result. The pictures are its WebP pictures saved as PNG without loss.

- 44 parts, 1.79 million vertices, 787,000 triangles and 16,940 trees. About 77 MB in all, of which `372.city` is 60 MB. GitHub rejects files over 100 MB.
- The windmills on the ramparts are part of the houses, so their sails stand still.
- Sources, licences and what is reconstructed or invented: `assets/city/CREDITS.md`. Keep that file with the town files.

Without `372.city` Copenhagen gets an invented town. If `372.city` is there but a picture is missing, the city view does not open, and the console says why.

To make the files again after a change in the prototype, with Node and with Python and Pillow:

    cd tools/city_bake
    npm install
    node bake.mjs prototype ../../assets/city
    python pictures.py prototype ../../assets/city

`bake.mjs` finds its code in `app.js` by the section headings, and stops if one of them is gone.

To look at the prototype, run `npx http-server prototype` in the same folder and open the address it gives. It fetches three.js, earcut and its fonts from the internet.

## Population to size

`year_of` in `city_scene.cpp` turns townspeople (everyone but farmers, labourers and slaves, times four) into the year the real Copenhagen was that big.

Invented towns use `city_gen::year_of` instead: there a "year" is only a scale of size, from 800 to 1.5 million townspeople.

## Invented towns

`site_of` in `city_scene.cpp` describes the province: culture group (seven ways of building), terrain, religion, rivers and the direction of the sea. The province id is the seed, so a province always gets the same town and nothing is saved.

Roads and a market come first, then streets that divide the land into blocks, then houses along the blocks. Each block carries the number of townspeople it takes before the town reaches it; over half the houses are later replaced by taller ones. Northern, southern and new world towns get ramparts and a moat, the others a stone wall.

It takes about half a second and 20 to 60 MB while a town is opened. To check it without the game, or to write a town to disk:

    c++ -std=c++20 -O2 -I src/city tools/city_gen/city_gen_test.cpp src/city/city_gen.cpp -o city_gen_test
    city_gen_test check 1 60

## Building

Pushing to `city-view` builds a Windows package in Actions. It reuses the last build, so small changes are quick.
