# WebServ
Project for creating an **Http Server** from scrach developped with ``C++``.

DreamTeam_42 is constituted with:
    - Sandra KANNA
    - Jurgen PETER
    - Philippe DESON

Starting of the projet: end of January

Target end : mid March at least!
------------------------------------
**Make help:**
Commandes disponibles :

	make all               - Compile le serveur HTTP en C++
	make run_http          - Lance le serveur HTTP C++
	make clean_http        - Nettoie les fichiers du serveur HTTP
	make build_nginx       - Construit le conteneur Nginx
	make run_nginx         - Lance le conteneur Nginx
	make stop_nginx        - Arrête le conteneur Nginx
	make clean_nginx       - Supprime le conteneur et l'image Nginx
	make clean             - Nettoie tout (HTTP et Nginx)
	make logs_nginx        - Affiche les logs du conteneur Nginx
	make attach_nginx      - Ouvre une session interactive dans le conteneur Nginx
	make validate_nginx    - Teste si le conteneur Nginx répond sur le port 4242
