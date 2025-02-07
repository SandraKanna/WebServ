# Usa una imagen base de Linux (Ubuntu 22.04)
FROM ubuntu:18.04

# Establece el directorio de trabajo dentro del contenedor
WORKDIR /webserv

# Instala paquetes necesarios para compilar, debuggear y ejecutar webserv
RUN apt-get update && apt-get install -y \
    g++ \
    make \
    cmake \
    netcat \
    curl \
    vim \
    bash-completion \
    dumb-init \
    && rm -rf /var/lib/apt/lists/*

# Copia el código fuente de webserv al contenedor
COPY . /webserv

# Expone el puerto 8080 para acceder al servidor web desde el host
EXPOSE 8080

# Usa dumb-init como proceso PID 1 y abre el contenedor con Bash
ENTRYPOINT ["/usr/bin/dumb-init", "--"]
CMD ["bash"]
