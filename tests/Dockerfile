FROM nginx:latest

# Installation du site web
RUN rm -rf /usr/share/nginx/html/*
COPY siteWeb.tar.gz /tmp/
RUN tar -xzf /tmp/siteWeb.tar.gz -C /usr/share/nginx/html && rm /tmp/siteWeb.tar.gz

# Ajout de la configuration Nginx personnalisée
COPY nginx.conf /etc/nginx/nginx.conf

# Exposition du port 4242
EXPOSE 4242

CMD ["nginx", "-g", "daemon off;"]
