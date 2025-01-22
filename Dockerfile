FROM gcc:latest

WORKDIR /usr/server

RUN apt-get update && apt-get install -y --no-install-recommends --no-install-suggests cmake

COPY . .

RUN mkdir build && cd build && cmake .. && make

EXPOSE 8080

CMD ["./build/webserv", "server.conf"]