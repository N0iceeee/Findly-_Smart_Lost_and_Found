 
FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y \
    clang \
    libcurl4-openssl-dev \
    libcjson-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY server.c .
COPY lost_found.c .

RUN clang server.c -o findly_server -lcurl -lcjson

CMD ["./findly_server"]
