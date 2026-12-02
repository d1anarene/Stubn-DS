# Stubn DS toolchain image: the official BlocksDS image plus CMake.
#
# Built automatically by `make ds-docker`. The BlocksDS version is pinned so
# every developer and CI build the same ROM; bump it deliberately (see
# DECISIONS.md) and note it in ROADMAP.md.
ARG BLOCKSDS_IMAGE=skylyrac/blocksds:slim-v1.25.0
FROM ${BLOCKSDS_IMAGE}

# The slim image has no CMake. Use HTTPS mirrors (works behind strict proxies).
RUN sed -i 's|http://|https://|g' /etc/apt/sources.list.d/ubuntu.sources \
    && apt-get update \
    && apt-get install -y --no-install-recommends cmake \
    && rm -rf /var/lib/apt/lists/*
