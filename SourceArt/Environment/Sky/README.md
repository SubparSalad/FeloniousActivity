# The night sky's sources

The real sky, from free data. Raw downloads stay outside the repository in `~/Dev/sky-sources`; `python3 Tools/sky/fetch.py` gets them again.

| What | From | Licence and credit |
| --- | --- | --- |
| Milky Way (`milkyway_2020_8k.exr`) | [NASA Deep Star Maps 2020](https://svs.gsfc.nasa.gov/4851) | Free to use with credit: NASA/Goddard Space Flight Center Scientific Visualization Studio. Gaia DR2: ESA/Gaia/DPAC. |
| Moon colour and height | [NASA CGI Moon Kit](https://svs.gsfc.nasa.gov/4720) | Free to use with credit: NASA's Scientific Visualization Studio |
| Star positions and colours, constellation lines | [d3-celestial](https://github.com/ofrohn/d3-celestial) | BSD 3-Clause, © Olaf Frohn. Its licence is `d3-celestial-License.txt` here and goes into packaged builds. |
| Clouds, the three made-up constellations | Made by `Tools/sky/` | Ours |

The game's credits screen should thank NASA, ESA/Gaia and Olaf Frohn.
