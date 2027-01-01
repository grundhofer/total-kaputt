# Baukasten N64: Compiler mips64-elf, libdragon (Zweig preview) und Tiny3D.
# Kontext ist ketten/n64/ (Quellen und .deb liegen dort, siehe einrichten.sh).
FROM ubuntu:22.04
ENV N64_INST=/n64 PATH=/n64/bin:/opt/libdragon/bin:$PATH DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates g++ gcc git make python3 xxd libpng-dev zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*
COPY laden/gcc-toolchain-mips64-arm64.deb /tmp/gcc.deb
RUN apt-get install -y /tmp/gcc.deb && rm /tmp/gcc.deb \
    && if [ -d /opt/libdragon ] && [ ! -e /n64 ]; then ln -s /opt/libdragon /n64; fi \
    && /n64/bin/mips64-elf-gcc --version
COPY quellen/libdragon /quellen/libdragon
RUN cd /quellen/libdragon && make clean && make -j8 libdragon tools \
    && make install tools-install
COPY quellen/tiny3d /quellen/tiny3d
RUN cd /quellen/tiny3d && make clean && make -j8 && make install \
    && make -C tools/gltf_importer -j8 && make -C tools/gltf_importer install
WORKDIR /arbeit
