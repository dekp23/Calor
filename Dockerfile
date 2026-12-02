# Calor in a container: an optional way to run Calor on any machine with
# Docker. (The Raspberry Pi deployment uses systemd instead; see deploy/.)
#
#   docker compose up -d                  # build and start on port 8080
#   docker build -t calor .               # or build the image by itself
#
# Stage 1 compiles Calor and runs the test suite; the image is only
# produced if every test passes. Stage 2 is a slim runtime with the server,
# the USDA importer and the web files.

# Base image for both stages. Any Debian or Ubuntu release with the same
# package names works: docker build --build-arg BASE=ubuntu:24.04 .
ARG BASE=debian:bookworm-slim

FROM ${BASE} AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake libsqlite3-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY include include
COPY src src
COPY tests tests
COPY bench bench
COPY third_party third_party
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j"$(nproc)" --target calor calor-import-usda test_core test_tracker test_usda \
 && ctest --test-dir build --output-on-failure

FROM ${BASE}
RUN apt-get update \
 && apt-get install -y --no-install-recommends libsqlite3-0 \
 && rm -rf /var/lib/apt/lists/*
# Run as an unprivileged user; /data holds the database (mount a volume there).
RUN useradd --system --uid 10001 --home-dir /app --shell /usr/sbin/nologin calor \
 && mkdir -p /data \
 && chown calor:calor /data
COPY --from=build /src/build/calor /src/build/calor-import-usda /usr/local/bin/
COPY web /app/web
WORKDIR /app
USER calor
VOLUME /data
EXPOSE 8080
CMD ["calor", "--db", "/data/calor.db", "--web", "/app/web", "--host", "0.0.0.0", "--port", "8080"]
