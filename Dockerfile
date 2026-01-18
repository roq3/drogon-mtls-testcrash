FROM ubuntu:24.04
RUN apt update && apt install -y cmake g++ git libssl-dev libjsoncpp-dev zlib1g-dev uuid-dev libbrotli-dev
WORKDIR /app
COPY drogon /app
RUN rm -rf build && mkdir build && cd build && cmake .. && make -j$(nproc) && make install
CMD ["/bin/bash"]