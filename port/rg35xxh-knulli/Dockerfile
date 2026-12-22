FROM ubuntu:22.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential cmake pkg-config binutils file ca-certificates git \
    libegl-dev libgles-dev libegl-mesa0 libgl1-mesa-dri libasound2-dev && \
    rm -rf /var/lib/apt/lists/*
RUN git clone --depth 1 --branch release-3.2.10 https://github.com/libsdl-org/SDL.git /tmp/SDL && \
    cmake -S /tmp/SDL -B /tmp/build -DCMAKE_BUILD_TYPE=Release \
      -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_OFFSCREEN=ON -DSDL_UNIX_CONSOLE_BUILD=ON && \
    cmake --build /tmp/build -j6 && cmake --install /tmp/build && \
    ldconfig && rm -rf /tmp/SDL /tmp/build
WORKDIR /work
