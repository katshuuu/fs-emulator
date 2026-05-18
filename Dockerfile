# syntax=docker/dockerfile:1

# -----------------------------------------------------------------------------
# Stage 1: build and run Catch2 tests in a clean Debian environment
# -----------------------------------------------------------------------------
FROM debian:bookworm-slim AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libcatch2-dev \
    libfltk1.3-dev \
    libgl1-mesa-dev \
    libfontconfig1-dev \
    libx11-dev \
    libxft-dev \
    libxinerama-dev \
    libxfixes-dev \
    libxcursor-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src

COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/
COPY tests/ tests/
COPY docker/ docker/

RUN cmake -S . -B /tmp/build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTING=ON \
        -DBUILD_GUI=ON \
    && cmake --build /tmp/build \
    && ctest --test-dir /tmp/build --output-on-failure

# -----------------------------------------------------------------------------
# Stage 2: minimal runtime image (no compiler, no build tree)
# -----------------------------------------------------------------------------
FROM debian:bookworm-slim AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    libgcc-s1 \
    libfltk1.3 \
    libgl1 \
    libfontconfig1 \
    libx11-6 \
    libxft2 \
    libxinerama1 \
    libxcursor1 \
    libxfixes3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /data

COPY --from=builder /tmp/build/fsemu /usr/local/bin/fsemu
COPY --from=builder /tmp/build/fs_unit_tests /usr/local/bin/fs_unit_tests
COPY --from=builder /tmp/build/fsemu_gui /usr/local/bin/fsemu_gui
COPY docker/entrypoint.sh /usr/local/bin/entrypoint.sh

RUN chmod +x /usr/local/bin/entrypoint.sh

ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
CMD []
