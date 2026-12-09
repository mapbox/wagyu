## Building and Testing

### Requirements

* Git
* make
* CMake 3.14 or later
* A C++14 compiler, e.g. clang++ or g++
* For the fixture tests, the fuzzer and the benchmarks: Boost and RapidJSON
* For the benchmarks: Boost.Filesystem and Google Benchmark

On Ubuntu, install the optional dependencies with:

```
sudo apt-get install libboost-dev libboost-filesystem-dev rapidjson-dev libbenchmark-dev
```

On macOS, with Homebrew:

```
brew install boost rapidjson google-benchmark
```

CMake downloads [mapbox/geometry.hpp](https://github.com/mapbox/geometry.hpp) and [Catch](https://github.com/catchorg/Catch2) when it configures the build. Targets whose dependencies aren't installed are skipped.

### Steps

1. Clone the waygu repo using git and initialize the git submodules.

```
git clone https://github.com/mapbox/wagyu.git
cd wagyu
git submodule update --init
```

This will install the [test fixtures](https://github.com/mapnik/geometry-test-data).

2. Build the library and its tests.

```
make
```

3. Run the tests.

```
make test
```

This runs the Catch unit tests and, if it was built, the `fixture-tester` executable with all of the geometry tests. The fixture tests print something like:

```
./tests/run-geometry-tests.sh ./fixture-tester
 ✓ 2900/2900  ✗ 0/2900
```

 `run-geometry-tests.sh` is feeding `fixture-tester` all of the input polyjson polygons we have in the test fixtures. The `✓` shows how many fixtures passed, and the `✗` shows how many fixtures failed.

 That's it, you have now built and tested `wagyu`!

### Including in External Project

You may want to use wagyu in your own project. Since wagyu is a header-only library, all you have to do is include `mapbox/geometry/polygon.hpp` and `mapbox/geometry/wagyu/wagyu.hpp`. `polygon.hpp` is the polygon portion of the Mapbox geometry library, a boost-compliant polygon geometry container.

#### Enabling interruptions

If you need support for interruptions within wagyu, you'll need to define `USE_WAGYU_INTERRUPT` before including `mapbox/geometry/wagyu/wagyu.hpp`. This will expose 3 functions:
  - mapbox::geometry::wagyu::interrupt_reset: Resets any pending interruption call.
  - mapbox::geometry::wagyu::interrupt_request: Requests the library to be interrupted.
  - mapbox::geometry::wagyu::interrupt_check: Called internally to verify if an interruption is requested. Once the library notices a new request, the environment will be reset and a `std::runtime_error` thrown.

### Debugging

`wagyu` has many `DEBUG` flags [throughout the code](https://github.com/mapbox/wagyu/blob/79d85c720c8fb9ab37d0b677ccf12f83d1015ad7/include/mapbox/geometry/wagyu/local_minimum.hpp#L56-L113) that will help you make sense of the library and what it is doing. To see log messages during execution of the code:

```
make debug
```

