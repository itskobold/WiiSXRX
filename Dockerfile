FROM debian:12

ARG TARGETARCH

ENV DEBIAN_FRONTEND=noninteractive
ENV DEVKITPRO=/opt/devkitpro
ENV DEVKITPPC=${DEVKITPRO}/devkitPPC
ENV PATH=${DEVKITPRO}/tools/bin:${DEVKITPPC}/bin:${PATH}

# Install host build utilities needed for unpacking devkitPro packages and building WiiSXRX
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        git \
        make \
        xz-utils \
        zstd \
    && rm -rf /var/lib/apt/lists/*

# Install pinned modern devkitPPC toolchain + Wii/GC libraries and tools
# Packages are official devkitPro pacman archives mirrored on wii.leseratte10.de
RUN set -eux; \
    case "${TARGETARCH:-$(dpkg --print-architecture)}" in \
        arm64) DKP_ARCH="linux_aarch64" ;; \
        amd64) DKP_ARCH="linux_x86_64" ;; \
        *) echo "Unsupported TARGETARCH: ${TARGETARCH}" >&2; exit 1 ;; \
    esac; \
    MIRROR="https://wii.leseratte10.de/devkitPro"; \
    install_pkg() { \
        echo "Installing $1 ..."; \
        curl -fsSL "$1" | tar --zstd -x -C / --exclude='.BUILDINFO' --exclude='.MTREE' --exclude='.PKGINFO'; \
    }; \
    install_pkg "${MIRROR}/devkitPPC/r47%20%282025-05-25%29/devkitPPC-r47.1-1-${DKP_ARCH}.pkg.tar.zst"; \
    install_pkg "${MIRROR}/devkitPPC/devkitppc-rules/devkitppc-rules-1.2.1-1-any.pkg.tar.zst"; \
    install_pkg "${MIRROR}/libogc/libogc_2.11.0%20%282025-05-25%29/libogc-2.11.0-1-any.pkg.tar.zst"; \
    install_pkg "${MIRROR}/libfat/libfat_2.1.0/libfat-ogc-2.1.0-1-any.pkg.tar.zst"; \
    install_pkg "${MIRROR}/portlibs/ppc-zlib-1.3.1-1-any.pkg.tar.zst"; \
    install_pkg "${MIRROR}/other-stuff/gamecube-tools/gamecube-tools-1.0.7-1-${DKP_ARCH}.pkg.tar.zst"; \
    install_pkg "${MIRROR}/other-stuff/general-tools/general-tools-1.4.4-1-${DKP_ARCH}.pkg.tar.zst"

# Build and install FIX94's libwupc (Wii U Pro Controller) and libwiidrc (Wii U GamePad)
RUN set -eux; \
    mkdir -p /tmp/deps "${DEVKITPRO}/portlibs/ppc/include" "${DEVKITPRO}/portlibs/ppc/lib"; \
    \
    git clone https://github.com/FIX94/libwupc.git /tmp/deps/libwupc; \
    git -C /tmp/deps/libwupc checkout 24145b35dbc2c1950f6f48079d577acc7efb0c4d; \
    mkdir -p /tmp/deps/libwupc/lib; \
    make -C /tmp/deps/libwupc; \
    cp -r /tmp/deps/libwupc/include/* "${DEVKITPRO}/portlibs/ppc/include/"; \
    cp /tmp/deps/libwupc/lib/libwupc.a "${DEVKITPRO}/portlibs/ppc/lib/"; \
    \
    git clone https://github.com/FIX94/libwiidrc.git /tmp/deps/libwiidrc; \
    git -C /tmp/deps/libwiidrc checkout 4e156201db17231ec6664d66e478151a859f8c5b; \
    mkdir -p /tmp/deps/libwiidrc/lib; \
    make -C /tmp/deps/libwiidrc; \
    cp -r /tmp/deps/libwiidrc/include/* "${DEVKITPRO}/portlibs/ppc/include/"; \
    cp /tmp/deps/libwiidrc/lib/libwiidrc.a "${DEVKITPRO}/portlibs/ppc/lib/"; \
    \
    rm -rf /tmp/deps

WORKDIR /src
