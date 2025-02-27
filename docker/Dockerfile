FROM ubuntu:18.04

WORKDIR /webserv

RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ \
    make \
    cmake \
    netcat \
    curl \
    vim \
    zlib1g \
    zlib1g-dev \
    libssl-dev \
    python3 \
    python3-pip \
    php \
    php-cgi \
    bash-completion \
    dumb-init \
    && rm -rf /var/lib/apt/lists/*

COPY . /webserv

EXPOSE 8080 4242 8180

ENTRYPOINT ["/usr/bin/dumb-init", "--"]
CMD ["bash"]
