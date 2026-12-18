# WamrInterrupt

WamrInterrupt is a proof of concept (POC) for adding interrupt-controller-like
execution behavior to applications running in the
[WebAssembly Micro Runtime (WAMR)](https://github.com/bytecodealliance/wasm-micro-runtime).

The project provides a native C library that coordinates the execution of a
main WebAssembly function and registered interrupt handlers. It explores
preemption, interrupt masking, and worker-stack management using Linux
threads and POSIX signals.

> [!WARNING]
> **GNU/Linux only.** The implementation relies on Linux/POSIX facilities and
> is not intended to be portable to other operating systems in its current form.
>
> This is a proof of concept, not a production-ready interrupt controller or a
> hard-real-time system.

## Features

- **Preemption:** suspend the currently running worker so that another
  interrupt handler can execute.
- **Priority-based scheduling:** arbitrate interrupt requests and defer
  requests that cannot run immediately.
- **Interrupt masking:** expose operations for disabling and enabling
  interrupt delivery.
- **Worker management:** execute the main WebAssembly function and interrupt
  handlers through managed worker threads.
- **Configurable worker depth:** choose the worker capacity when initializing
  the dispatcher.
- **Diagnostics:** provide logging and worker-status inspection helpers.

The implementation uses an SPSC request queue, a priority min-heap for
waiting requests, dynamically managed worker storage, atomics, pthreads, and
POSIX signals to coordinate execution.

## Architecture

At a high level, callers register WebAssembly functions against interrupt
lines and trigger those lines through the dispatcher. Requests are passed to
the dispatcher, which coordinates execution according to the current worker
state and the request scheduling logic. The main WebAssembly function and
interrupt handlers are managed separately.

## Requirements

The build scripts use the following tools:

- GNU/Linux on **x86-64** (the WAMR build is configured for Linux/X86_64).
- A C compiler; the build configuration defaults to `clang`
- CMake
- Git, including support for submodules.
- Python, `tar`, and `curl` for parts of the test/toolchain setup.
- `clang-tidy` is optional; when it is unavailable, the library build skips
  the static-analysis check.
- The test board build downloads the WASI SDK configured in
  `BuildDependencies/user/fake_board.h` (currently version `34`) and builds
  WAMR's `wamrc` compiler if it is not already present.

The build scripts may download dependencies during the first build. An
internet connection is therefore needed for an initial setup unless the
required dependencies are already available locally.

## Build the library

To Build the Poc you just need to use `nob`. To use it you can compile it first:

```sh
gcc nob.c -o nob
./nob -h
```

Or run it directly:
```sh
./nob.c -h
```

The root builder bootstraps itself when invoked. With no arguments, it builds
WAMR, compiles the virtual interrupt sources, links the shared library
`libvi.so`, and copies that library to the repository root.

To see all the options run 
```sh
./nob -h 
# OR
./nob --help
# OR
./nob.c -h 
# OR
./nob.c --help
```
## Run the test/demo

The test harness builds a small simulated board as a WebAssembly reactor,
compiles it to AOT with WAMR's `wamrc`, builds a native launcher, and runs the
launcher against the generated AOT module.

From the repository root:

```sh
cd tests
gcc nob.c -o nob
./nob -r
```

To see all the options run:
```sh
./nob -h
```
The demo board exports `board_main` and several functions used as interrupt
handlers. The native launcher:
1. loads the AOT module
2. initializes WAMR,
3. registers host functions
4. creates the virtual interrupt dispatcher
5. assigns the handlers to interrupt lines
6. starts the board
7. triggers example interrupt requests Runtime

Logs are written using the project's logger.
The launcher reports the log file name when execution starts.

The first test build can take longer because it may download the WASI SDK and
build `wamrc`.

## Public API

The public interface is declared in `src/virtual_interrupt/virtual_interrupt.h`.

## Implementation notes and limitations

- The dispatcher is coupled to WAMR function/module handles and is not a
  general-purpose interrupt controller independent of WAMR.
- The current WAMR build configuration targets Linux x86-64 and AOT execution.
- The implementation uses POSIX signals and pthreads for worker coordination;
  signal availability and process/thread behavior are therefore relevant to
  integration.
- This project is a POC. Its scheduling and synchronization behavior should
  be reviewed and stress-tested before being used in applications with
  reliability, safety, or real-time requirements.
- The API currently exposes enable/disable operations, but callers should
  verify their behavior against the implementation revision they are using
  before relying on interrupt re-enablement.

## Third-party components

WAMR is included as a Git submodule:

```text
ThirdParty/wamr/wasm-micro-runtime
```

The project also carries `ThirdParty/wamr/wamrc_build.patch`, used by the
test build when preparing WAMR's AOT compiler. See the upstream
[WAMR repository](https://github.com/bytecodealliance/wasm-micro-runtime)
for its source, documentation, and licensing information.
