FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates git cmake ninja-build g++ libboost-dev nlohmann-json3-dev libssl-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY cpponly cpponly
COPY website website
RUN cmake -S cpponly -B /cpponly -G Ninja -DCMAKE_BUILD_TYPE=Release -DCPPONLY_BUILD_TESTS=OFF && cmake --build /cpponly --target only && cd website && /cpponly/only assets
RUN cmake -S website -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build /build

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends libssl3t64 && rm -rf /var/lib/apt/lists/* && useradd --system --home /app --shell /usr/sbin/nologin cpponly
WORKDIR /app
COPY --from=build /build/website /app/website
COPY website/views /app/views
COPY --from=build /src/website/public /app/public
USER cpponly
ENV APP_ENV=production APP_HOST=0.0.0.0 APP_PORT=8080
EXPOSE 8080
ENTRYPOINT ["/app/website", "/app"]
