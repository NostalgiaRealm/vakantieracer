# Selectable numbers and the tables they index

From the decompiled code, the data of the three editions, and runs of the port with a memory check. There are no updates or add-ons.

**No number a player can select goes past its table in the port.**

| number | values | tables | room |
|---|---|---|---|
| car in a race | 0-4, and 5 for the Ferrari | `g_carData`, `g_aiCarData` | 20 |
| vehicle in the data (cars, police, traffic) | as listed in the ini files | `g_carList` | 250 |
| character in the menu | 0-4 | `FCharacters`, garage, save | 5 |
| driver of a quick race with the Ferrari | `QRState.ExtraCar`, never used as a character | none | |
| stage | 0-5 | `g_stages`, `g_waitScreens` | 30 |
| stage in a save | 0-5 for each character, 6 when all are won | 5 records of 21 bytes | 5 |
| result of a race | 0-4 | `FResults`, standings | 5 |
| player | 0-4 | `SaveGame0` to `SaveGame4`, the list | 5 |
| upgrade | 4 parts | 4 bytes for each character | 4 |
| view | 0-12 | the `switch` in `SetView` | |
| skid mark | as long as the car slides | `m_vertices`, looked at before each step | the mark ends |

The Ferrari is the added car. It is apart everywhere: the menu passes `CAR=5` to the race and never uses 5 for a character; `FillRankResults` names `Characters[5]` only in an assertion that Delphi's release build leaves out and the port does not reach.

## What was run

`MEMORY_CHECK=ON bash tools/build-engine.sh` makes a program that reports every access outside a table. `tools/checks/tables.mjs` drives 40 seconds and finishes with it:

- Dutch: six stages with each of the six cars;
- English and German: six stages, each with another car.

| found | now |
|---|---|
| Every value that a bonus script gives to the game was written 4 bytes past its place: the script library and the game were compiled with another size for it. In the original too | one size for both |
| `FindTraffic` looked at the place behind the last of the traffic before it compared the number | compares first |
| Behind the last piece of road `FindChunk` gave the number after it, which the camera and the drawing then used; the camera of the finish looked three pieces ahead | the last piece |

After that: no report.

The menu is Delphi compiled to JavaScript. `python3 tools/build-menu.py --range` makes one that stops with an error at every index outside an array or a text (its check of the range of whole numbers has to be taken out: the original was built without it, and colors go past it). With that menu all five characters won all six stages in each of the three languages: no error.
