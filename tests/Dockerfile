FROM nginx:latest

# Installation du site web
RUN rm -rf /usr/share/nginx/html/*
COPY siteWeb.tar.gz /usr/share/nginx/html/
RUN cd /usr/share/nginx/html/ && tar --no-same-owner -xzf siteWeb.tar.gz && rm siteWeb.tar.gz

# Ajout de la configuration Nginx personnalisée
COPY nginx.conf /etc/nginx/nginx.conf

# Exposition du port 1313
EXPOSE 1313

CMD ["nginx", "-g", "daemon off;"]
