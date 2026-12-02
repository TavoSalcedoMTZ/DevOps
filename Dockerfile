# syntax=docker/dockerfile:1

ARG UBUNTU_VERSION=24.04

FROM ubuntu:${UBUNTU_VERSION} AS build

RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake ca-certificates \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src

COPY CMakeLists.txt VERSION ./
COPY cmake ./cmake
COPY include ./include
COPY src ./src
COPY tests ./tests
COPY assets ./assets

RUN cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DARCADE_RESCUE_WITH_RAYLIB=OFF \
      -DARCADE_RESCUE_FETCH_RAYLIB=OFF \
 && cmake --build build --parallel \
 && ctest --test-dir build --output-on-failure \
 && cmake --install build --prefix /opt/arcade-rescue

FROM ubuntu:${UBUNTU_VERSION} AS runtime

ARG VERSION=dev
LABEL org.opencontainers.image.title="arcade-rescue" \
      org.opencontainers.image.description="ARCADE RESCUE (snake) - imagen headless con smoke test" \
      org.opencontainers.image.version="${VERSION}" \
      org.opencontainers.image.licenses="MIT"

COPY --from=build /opt/arcade-rescue/ /usr/local/

ENV ARCADE_RESCUE_ASSETS=/usr/local/share/arcade-rescue/assets

USER ubuntu

ENTRYPOINT ["arcade_rescue"]
CMD ["--headless", "--ticks", "300", "--seed", "7"]
