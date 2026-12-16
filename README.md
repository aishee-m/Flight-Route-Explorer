# Flight Route Explorer ap

A C++ flight-network explorer that compares the fewest-stop route with the shortest-distance route and renders the network as a world map.

![Dallas to Mumbai route comparison. BFS chooses DFW to AMS to BOM with one stop and 14,759.6 km. Dijkstra chooses DFW to ORD to DEL to BOM with two stops and 14,450.2 km.](docs/images/route-comparison.png)

## One trip, two objectives

Airports are vertices in a directed graph. Each nonstop connection is an edge, so a flight from A to B only gives the graph an A → B connection. The routing algorithms answer different questions about the same graph.

| Objective | Algorithm | What it minimizes |
| --- | --- | --- |
| Fewest stops | Breadth-first search | Number of flight legs. When several paths use the same number of legs, the search visits neighbors in airport-code order. |
| Shortest distance | Dijkstra’s algorithm | Sum of the great-circle distances of the flight legs. Edges are weighted in meters and the CLI reports totals in kilometers. |

In the included historical snapshot, Dallas/Fort Worth to Mumbai comes out about **309 km shorter** via Chicago and Delhi, with one more connection than the fewest-stop route via Amsterdam.

## Build and run

You’ll need CMake and a C++14 compiler. Run the executable from the repository root so it can find the files in `data/`.

### Windows

Open the Visual Studio x64 Native Tools Command Prompt with the C++ build tools available.

```bat
cmake -E make_directory build
cd build
cmake -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
ctest --output-on-failure
cd ..
build\flightmap.exe compare DFW BOM
build\flightmap.exe map
```

### Linux and macOS

```sh
cmake -E make_directory build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
ctest --output-on-failure
cd ..
./build/flightmap compare DFW BOM
./build/flightmap map
```

The comparison prints both itineraries, leg counts, intermediate stops, and total distances.

```text
Fewest stops: DFW -> AMS -> BOM | 2 legs | 1 stop | 14759.6 km
Shortest distance: DFW -> ORD -> DEL -> BOM | 3 legs | 2 stops | 14450.2 km
```

Run `flightmap` with no arguments for the interactive menu. Use `flightmap --help` to see how to pass alternate CSV files and set the PNG output path. The default map filename is `output-worldmap.png`.

## Network visualization

![Airports in yellow and directed route connections in magenta on a world map.](docs/images/route-network.png)

This preview uses the bundled airport catalog and the course team’s sample route file. The PNG plots airports in yellow and connections in magenta. Lines wrap at the antimeridian. They are straight segments in the projection, while the distance calculation uses latitude and longitude on a sphere.

To reproduce the preview, run this from the repository root. On Windows, replace `./build/flightmap` with `build\flightmap.exe`.

```sh
./build/flightmap map output-worldmap.png data/airports.txt tests/fixtures/routelarge.txt
```

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src/) | CLI, CSV loading, route algorithms, and PNG rendering |
| [`data/`](data/) | Bundled OpenFlights tables and the map background |
| [`tests/`](tests/) | Routing regressions, a synthetic antimeridian fixture, and sample course data |
| [`third_party/`](third_party/) | Course-supplied PNG and color utilities with their source notices |
| [`docs/images/`](docs/images/) | Verified route comparison and sample network image |
| [`docs/archive/`](docs/archive/) | Original course report, screenshots, and sample maps |

## From course project to portfolio

The original CS 225 team project loaded the OpenFlights data into a graph, implemented BFS and Dijkstra, and visualized the network as a PNG. The portfolio edition retains that workflow and replaces map-pixel edge weights with great-circle distance. Dijkstra now uses a min-priority queue, and both algorithms return the same route structure so the CLI can compare their results directly.

The regression fixture puts two competing routes across the antimeridian. It checks that BFS and Dijkstra choose different paths when the objectives disagree, that edges stay directed, and that an origin-to-origin query returns zero legs.

[![Architecture diagram of aishee-m/flight-route-explorer](https://gitdiagram.com/aishee-m/flight-route-explorer/diagram.png)](https://gitdiagram.com/aishee-m/flight-route-explorer?utm_source=readme&utm_medium=picture)

## Credits and data

**Original CS 225 team:** Aishee Mondal, Sanjana Pingali, Jeep Kaewla, and Sreenidhi Vijayaraghavan. The team developed the project collaboratively in a shared terminal. The original presentation and report cover the course implementation, including its pixel-based distance metric. [Team presentation](https://www.youtube.com/watch?v=app6GvAOswA) · [Course report](docs/archive/RESULTS.pdf)

The bundled airport and route tables come from OpenFlights. Its route feed ended in 2014, so the comparison demonstrates graph algorithms on historical connections. OpenFlights lists the database under the Open Database License and the individual contents under the Database Contents License. [OpenFlights data and licensing](https://openflights.org/data#license)

The project also uses CS 225 graph and image support code and LodePNG. The supplied archive did not identify the source or license of the map background.
