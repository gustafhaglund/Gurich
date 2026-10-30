FROM debian:trixie-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    pkg-config \
    libusb-1.0-0-dev \
    libcups2-dev \
    libjbig-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace

CMD ["make", "dist-local"]

