# City view

Float over a province as a town, in the spirit of the old Total War settlement view.
Work happens on the branch `city-view`.

## State

- Done: a scene (`in_game_city_view`) that replaces the map, a button in the province window header, mouse and keyboard control, four times of day, shadows, water, trees, city walls. The town follows the province's population and fort level while the game runs.
- Copenhagen (province 372) has town files in `assets/city`. Every other province on land gets an invented town. Another real city only needs its own files there, no code: see "Files per province".
- What the game does shows in every town, in the spirit of Rome: Total War. See "What the game changes" below.
- Copenhagen has the prototype's 19 place names, each with a dark plate. N hides and shows them. Invented towns have no names.
- In the browser prototype but not here yet: street level.

## Code

- `src/city/city_gl.*` draws a town. It knows nothing about the game: it gets a town file, four pictures, a camera and a `look` (year, walls, time, hour).
- `src/city/city_life.*` turns a plain list of facts (`happenings`) into models and smoke for the renderer, and a `layout` says where they go in this particular town. It knows nothing about the game state either, so it can be tried outside the game.
- `src/city/city_places.cpp` reads a real city's places file into such a `layout`.
- `src/city/city_scene.*` connects it to the game: scene properties, input, and `look_around`, which reads the province into `happenings`. That only runs in `on_game_state_update` and when the view opens, never while drawing.
- `src/city/city_gen.*` invents a town when there is no town file. It knows nothing about the game or the graphics, and returns the same bytes and pictures a baked town would have, plus a `plan` of the ground it kept free for what the game builds.
- Hooks: `game_scene.cpp` (`switch_scene`), `system_state.cpp` and `user_interactions.cpp` (mouse), `gui_province_window.cpp` (button), `assets/alice.gui`, `assets/alice.gfx`, `assets/localisation/en-US/alice.csv`.

## What the game changes

| In the game | In the town |
| --- | --- |
| townspeople | how far the town has grown |
| each factory in the province | its own works, by trade: mills, heavy industry with saw-tooth halls, bottle ovens, breweries, timber yards, tanks, shipyards. Grows with the level, smokes while it has workers, scaffolding while it is built or extended |
| railroad 1, 2, 3 | station and trains, more trains, a second line |
| naval base | more ships and cranes |
| ships lying in port | the same number of warships, sail or steam |
| fort 1, 2 and up | walls and moat, then outworks with guns |
| own and allied regiments here | a camp on the common to the south |
| enemy regiments, siege, occupation | a camp to the north, gun smoke, fires |
| rebels, high militancy | fires |
| blockade | no traffic, an enemy line in the Sound |
| date | snow in winter, where the province lies far enough north or south |

In Copenhagen the filled-in land waits for the game as well: the rail yards for railroad 2, the shipyard island for naval base 2, the north harbour for naval base 3, and the industrial quay for eight factory levels.

A real city's layout is read from its places file, Copenhagen's from `372_places.txt`. An invented town gets one from `set_aside` in `city_gen.cpp`.

## Place names

`layout::names` in `city_life.hpp` holds the names of a town, and a real city's come from the `name` lines in its places file. Each has a spot in metres with its height, the year it first shows, and whether it needs the walls to be up or gone. City Hall, the lakes and the ramparts are localisation keys (`alice_city_name_...`), the rest are the names themselves.

`names_layer` in `city_scene.cpp` is the interface element that lies over the town. It asks `renderer::on_screen` where each spot is, and skips names outside the picture, nearer than 40 m or farther than 3 km, and names that would cover one earlier in the list. Houses in front don't hide a name. The text is laid out once, each time the view opens.

An invented town gets names by filling in the same list. `city_gen` doesn't record where its landmarks are yet.

## Files per province, in `assets/city`

Named by the province id from the game files, here with Copenhagen's 372. A real city needs all seven. Pictures must be PNG, because JPEG reading is switched off in this project.

- `372_land.png` countryside, `372_town.png` built-up ground, `372_far.png` the wider land.
- `372_mask.png` red: year a spot is built over, minus 1740 (255 is never). Green: zone kept clear while the walls stand. Blue: moat.
- `372_zones.png` land that is only filled in when something is built there. Red: rail yards. Green: north harbour. Blue: shipyards. Alpha: industrial quay.
- `372.city` little-endian: `CITY`, then version 1, number of parts and number of blocks (7) as u32. Per part: x and z offset (f32), first index, index count, base vertex (u32). Then seven block lengths (u32) and the blocks:
  1. vertices, 28 bytes: position 4 x i16 (5 cm units), life 4 x i16, normal 4 x i8, linear colour 4 x u8, info 4 x u8
  2. indices, u32
  3. trees, 7 x i16: x and y in 1/8 m, height and radius in 1/10 m, birth year, death year, flag
  4. to 7. western and eastern earthworks: positions 3 x i16 and indices u32

- `372_places.txt` where the game puts what it builds, and how the city grew. Plain text with one thing per line, `#` starts a remark. Places are metres east and north of the middle (so north is minus Z), and a direction in radians counter-clockwise from east. Lists are used from the top.

| Line | What it is |
| --- | --- |
| `people <townspeople> <year>` | the year the real city had that many, smallest first. At least one line. |
| `works <east> <north> <direction>` | a factory |
| `yard` and the same three numbers | a shipyard on the shore, facing inland. Without any, shipyards stand among the works. |
| `quay` | a ship along a quay, facing along it |
| `crane` | on the quay, reaching out over the water |
| `navy`, `anchorage`, `blockade` | warships in port, those there is no room for, and the enemy line |
| `bastion`, `outwork` | on the wall and in front of it, facing out |
| `fire` | among the houses |
| `friends`, `foes` | camps, clear of the city at its largest |
| `rail <east> <north> <east> <north> ...` | a railway from its station outwards. The first is used from railroad 1, the rest from railroad 3. |
| `lane <east> <north> <east> <north> ...` | where trading ships sail, at most one |
| `wall_top <metres>` | height of the wall, 8.6 if left out |
| `ramparts yes` or `no` | room for guns and mills on the wall, yes if left out |
| `mills yes` or `no` | windmills on every other bastion, yes if left out |
| `name <east> <north> <up> <year> <walls> <text>` | a place name, the most important first. The year is the one it first shows, 0 for always. Walls is `always`, `with_walls` or `without_walls`. The text runs to the end of the line and is a localisation key or the name itself. |

Everything but `people` can be left out, such as quays in a city without a harbour. A mistake in the file keeps the view from opening, and the console names the line. Actions reads every places file the same way on each push that changes one (`tools/city_places`), which checks the writing but not whether a spot is a sensible one.

`life` is birth year, death year, a flag (1 only without walls, 2 only with walls), and the number of the zone a building waits for (1 to 4, 0 for none). Everything rises and sinks from these in the shader, so changing the year costs nothing.
`info` is storey height x 10, window style (0 none, 1 house, 2 works), a random seed, and wall height x 2.

The ground is 6.8 km square with its middle at 0, 0. X is east, Z is south.

## Copenhagen

The `372` files except `372_places.txt`, which is written by hand, were made from the browser prototype "Victoria 2 city view", which is in `tools/city_bake/prototype`, by running its own code for houses, towers and windmills and saving the result. The pictures are its WebP pictures saved as PNG without loss.

- 44 parts, 1.79 million vertices and 15,600 trees. About 80 MB in all, of which `372.city` is 60 MB. GitHub rejects files over 100 MB.
- The windmills on the ramparts are drawn by `city_life`, with turning sails. They stand on every other bastion while the province has a fort. The sails turn 4.9 m out from the middle of the mill, because its foot reaches 4.6 m.
- Sources, licences and what is reconstructed or invented: `assets/city/CREDITS.md`. Keep that file with the town files.

Without `372.city` Copenhagen gets an invented town. If `372.city` is there but a picture or `372_places.txt` is missing, the city view does not open, and the console says why.

To make the files again after a change in the prototype, with Node and with Python and Pillow:

    cd tools/city_bake
    npm install
    node bake.mjs prototype ../../assets/city
    python pictures.py prototype ../../assets/city

`bake.mjs` finds its code in `app.js` by the section headings, and stops if one of them is gone.

Buildings with a birth year of 3001 to 3004 in the data belong to filled-in land, so the prototype in the browser no longer shows them. The pictures and `data.json` come from a script that needs the Rezone Copenhagen data and isn't in this repository.

To look at the prototype, run `npx http-server prototype` in the same folder and open the address it gives. It fetches three.js, earcut and its fonts from the internet.

## Population to size

`town_year` in `city_scene.cpp` turns townspeople (everyone but farmers, labourers and slaves, times four) into the year the real city was that big, from the `people` lines in its places file. Before the first line and after the last the town stands still.

Invented towns use `city_gen::year_of` instead: there a "year" is only a scale of size, from 800 to 1.5 million townspeople.

## Invented towns

`site_of` in `city_scene.cpp` describes the province: culture group (seven ways of building), terrain, religion, rivers and the direction of the sea. The province id is the seed, so a province always gets the same town and nothing is saved.

Roads and a market come first, then streets that divide the land into blocks, then houses along the blocks. Each block carries the number of townspeople it takes before the town reaches it; over half the houses are later replaced by taller ones. Northern, southern and new world towns get ramparts and a moat, the others a stone wall.

It takes about half a second and 20 to 60 MB while a town is opened. To check it without the game, or to write a town to disk:

    c++ -std=c++20 -O2 -I src/city tools/city_gen/city_gen_test.cpp src/city/city_gen.cpp -o city_gen_test
    city_gen_test check 1 60

## Building

Pushing to `city-view` builds a Windows package in Actions. It reuses the last build, so small changes are quick.
