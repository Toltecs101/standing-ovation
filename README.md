# Standing Ovation

One person claps behind you in an empty opera house.

[![Two doors with frosted windows at the entrance to the theater](Cover.jpg)](https://raw.githubusercontent.com/Toltecs101/standing-ovation/main/Standing-Ovation-Mobile.mp4)

**[Watch or download the film](https://raw.githubusercontent.com/Toltecs101/standing-ovation/main/Standing-Ovation-Mobile.mp4)**  ·  **[Read the prompt](PROMPT.md)**  ·  **[Shot breakdown](DIRECTION.md)**

42 seconds · 24 fps · stereo · no dialogue

Contains a sudden scare, loud sound and rapid first-person camera movement. Start at a comfortable volume. On a second viewing, watch the right-hand window.

## Behind the film

The camera walks through a set of digital projections built from seven original AI-generated texture sources. Hinged doors open onto a separate room with individual rows of seats. The darker the room gets, the more the sound tells you where to look.

The performer has a porcelain face mesh, a hinged lower face, a pleated paper collar and a costume driven by the same suspension motion as its wrists and shoulders. Each member of the audience has its own height, clap phase, head tilt and turn time. A separate ray-traced insert gets close enough to see the clockwork inside a brass call bell.

The original score and effects come from a seeded stereo synthesizer. The chime, footsteps, breath, clapping crowd and voice all run on the same 42-second clock as the picture. The edit uses no footage, music or audio samples from the reference.

## Render a copy

The production build runs on 64-bit Linux with Python 3.11 or newer, a C++17 compiler named g++, OpenMP, the Embree 4 runtime (`libembree4.so.4`), and FFmpeg with libx264 and AAC. It uses the CPU. Allow a few gigabytes of working memory. From a copy of this repository, with the system dependencies installed, run

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python render.py
```

The result is `Standing-Ovation.mp4` at 1920 × 1080. The bell shot resolves to 1600 × 900 before final assembly. The smaller 1280 × 720 viewing copy is included here. For a fast 720p preview with single-sample rendering, run

```sh
QUICK=1 WIDTH=1280 MOVIE=preview.mp4 python render.py
```

Pass times in seconds to render individual stills. These land in `check/` with frame numbers for filenames.

```sh
python render.py 3.25 15.5 21 27.5
```

## Change the film

| File | Controls |
| --- | --- |
| [theatre.cpp](theatre.cpp) | Shot timing, camera paths, set geometry, practical lights and audience |
| [puppet.hpp](puppet.hpp) | The face, eyes, strings, jointed hands and costume |
| [engine.hpp](engine.hpp) | CPU rasterizer, perspective-correct interpolation, depth, texture filtering, dust and light sprites |
| [bell.cpp](bell.cpp) and [shoot.py](shoot.py) | Bell geometry, motion, lighting, ray tracing and lens blur |
| [sound.py](sound.py) | Stereo synthesis, cues, acoustic space and dynamics |
| [render.py](render.py) | Multisampling, color response, halation, grain, title and MP4 export |
| [Art.zip](Art.zip) | Seven texture maps and the title matte |

The renderer reads the zip directly. To override a texture, put a file of the same name and dimensions in an `assets/` folder. The title matte uses Cormorant Garamond Regular. To change it, edit [type.py](type.py) and pass the path to a local copy of that font as its first argument. Regenerate the cached mix with `python sound.py` and the bell insert with `python shoot.py` after changing their source.
