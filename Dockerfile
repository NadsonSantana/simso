# syntax=docker/dockerfile:1.7

# 1. interface web (lê casos/ e back-end/docs/ no build)
FROM node:22-bookworm-slim AS frontend-builder
WORKDIR /app/front-end

COPY front-end/package*.json ./
RUN --mount=type=cache,target=/root/.npm npm ci

COPY front-end/ ./
COPY casos/ /app/casos/
COPY back-end/docs/ /app/back-end/docs/
RUN npm run build

# 2. servidor C++ e simso
FROM debian:bookworm-slim AS backend-builder
ENV DEBIAN_FRONTEND=noninteractive

RUN --mount=type=cache,target=/var/cache/apt \
    apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    cmake \
    g++ \
    git \
    make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app/back-end
COPY back-end/ ./

RUN --mount=type=cache,target=/root/.cache/cmake \
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIMSO_BUILD_TESTS=OFF \
          -DFETCHCONTENT_BASE_DIR=/root/.cache/cmake && \
    cmake --build build -j"$(nproc)" --target server simso

# 3. nginx serve a interface e repassa /simulate para o servidor
FROM nginx:1.27-bookworm AS runtime

COPY --from=frontend-builder /app/front-end/dist/ /usr/share/nginx/html/
COPY --from=backend-builder /app/back-end/build/server /usr/local/bin/server
COPY --from=backend-builder /app/back-end/build/simso /usr/local/bin/simso
COPY casos/ /casos/

RUN cat <<'CONF' >/etc/nginx/conf.d/default.conf
server {
    listen 80;
    server_name _;
    root /usr/share/nginx/html;
    index index.html;

    location ~ ^/(simulate|health)$ {
        proxy_pass http://127.0.0.1:8080;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
    }

    location / {
        try_files $uri $uri/ /index.html;
    }
}
CONF

RUN cat <<'SH' >/usr/local/bin/start.sh
#!/bin/sh
set -eu

/usr/local/bin/server 127.0.0.1 8080 &
exec nginx -g 'daemon off;'
SH

RUN chmod +x /usr/local/bin/start.sh

EXPOSE 80

CMD ["/usr/local/bin/start.sh"]
