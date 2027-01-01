# Credits

**Lumbra** — a C++ puzzle-platformer about painting your way through heavy days.

| Role | Who |
|---|---|
| Design, code, levels | The Lumbra authors |
| Development assistance | AI pair-programming, used as a coding mentor |

## Third-party software and assets

| Item | Author | Licence | How it is used |
|---|---|---|---|
| [raylib 5.5](https://www.raylib.com) | Ramon Santamaria and contributors | zlib/libpng | Window, input, drawing, audio, Android glue (fetched by CMake, not stored in the repo) |
| [doctest 2.4.12](https://github.com/doctest/doctest) | Viktor Kirilov | MIT | Unit tests (fetched by CMake) |
| Comfortaa Bold font | Johan Aakerlund | SIL Open Font License 1.1 (`assets/fonts/OFL.txt`) | All in-game text |

## Original content

Everything else is original and made for Lumbra:

- **Art:** every character, tile, pattern, background and icon is drawn in code
  (`src/platform/Art.cpp`, `src/platform/WorldRenderer.cpp`, `tools/make_icon.py`).
  No image files were downloaded.
- **Sound and music:** synthesised in code (`src/core/Synth.cpp`). The music
  uses Karplus–Strong plucked strings in a pentatonic scale, loosely inspired
  by the adungu (Ugandan bow harp). The village's sounds use a balafon-like
  voice (West African wooden xylophone with buzzing gourds). No audio files
  were downloaded.
- **Village homes:** drawn in code (`Art::drawVillageHome`). Their geometric
  wall bands are inspired by the painted earth houses of Tiébélé (Kassena
  people, Burkina Faso), and the wooden beams by Sahelian mud-brick
  buildings. They are loose, respectful inspirations, not copies of any
  particular building or design.
- **Levels:** hand-made text files in `assets/levels/`.

No CC0 or other downloaded art or audio assets are used.

## Inspiration

The story arc is inspired by *Duru* by Twisted Ramble Games. Lumbra is an
independent project. It is not affiliated with or endorsed by Twisted Ramble
Games, and it uses none of Duru's names, character designs, art, scenes,
levels or code.

## Characters

| Character | Who they are |
|---|---|
| Kato | the hero: a young pangolin, a food gatherer and a keen painter |
| Nakato | Kato's twin |
| Mukisa | a hare who listens |
| Apio | a cheerful hedgehog, who means well |
| Wanjala | a quiet bushbaby |
| Mzee Okello | the teacher, an old tortoise |
| Umbra | a drifting cloak of smoke with two ember eyes |

Jjajja, Opio and Akello are extra villagers, ready for new levels.
