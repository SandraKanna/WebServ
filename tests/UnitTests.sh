#!/bin/bash

# Script de test HTTP utilisant curl et telnet
# Teste différentes requêtes GET, POST et DELETE (cas valides et invalides)

# Configuration
SERVER_HOST="localhost"
SERVER_PORT="8080"
BASE_URL="http://${SERVER_HOST}:${SERVER_PORT}"
TIMEOUT=5
TOTAL_TESTS=0
PASSED_TESTS=0
USER_AGENT="Mozilla/5.0 (Windows NT 10.0; Win64; x64)"
COOKIE_FILE=$(mktemp)
USERNAME="user"
PASSWORD="1234"
LOGIN_URL="/cgi-bin/login.php"

# Couleurs pour l'affichage
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[0;33m'
RESET='\033[0m'

# Fonction pour afficher les résultats
print_result() {
    local description=$1
    local method=$2
    local url=$3
    local expected_status=$4
    local actual_status=$5
    local time=$6
    local success=$7
    
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
    
    if [ "$success" = true ]; then
        printf "${GREEN}✅ RÉUSSI${RESET}"
        PASSED_TESTS=$((PASSED_TESTS + 1))
    else
        printf "${RED}❌ ÉCHEC${RESET}"
    fi
    
    printf " | %-40s | %-6s | %-40s | %3s / %3s | %6s ms\n" \
           "$description" "$method" "$url" "$actual_status" "$expected_status" "$time"
}

# Fonction pour tester avec curl
test_with_curl() {
    local method=$1
    local endpoint=$2
    local expected_status=$3
    local description=$4
    local data=$5
    local headers=$6
    local use_cookie=$7
    
    local url="${BASE_URL}${endpoint}"
    local start_time=$(date +%s.%N)
    local response_file=$(mktemp)
    local headers_file=$(mktemp)
    
    # Construction de la commande curl
    cmd="curl -s -o ${response_file} -D ${headers_file} -X ${method} -m ${TIMEOUT} -A '${USER_AGENT}'"
    
    # Ajouter le cookie si nécessaire
    if [ "$use_cookie" = true ] && [ -s "$COOKIE_FILE" ] && grep -q "PHPSESSID" "$COOKIE_FILE"; then
        cmd="${cmd} -b ${COOKIE_FILE}"
    fi

    # Ajouter les en-têtes si fournis
    if [ ! -z "$headers" ]; then
        IFS=';' read -ra HEADER_ARRAY <<< "$headers"
        for header in "${HEADER_ARRAY[@]}"; do
            cmd="${cmd} -H \"${header}\""
        done
    fi
    
    # Ajouter les données si fournies
    if [ ! -z "$data" ]; then
        cmd="${cmd} -d '${data}'"
    fi
    
    # Finaliser la commande
    cmd="${cmd} '${url}'"
    
    # Exécuter la commande
    eval $cmd
    
    # Calcul du temps d'exécution
    local end_time=$(date +%s.%N)
    local time_ms=$(echo "($end_time - $start_time) * 1000" | bc | awk '{printf "%.2f", $0}')
    
    # Récupérer le code HTTP
    local actual_status=$(grep -i "^HTTP" ${headers_file} | tail -n 1 | awk '{print $2}')
    
    # Vérifier le résultat
    if [ "$actual_status" = "$expected_status" ]; then
        local success=true
    else
        local success=false
    fi
    
    # Afficher le résultat
    print_result "$description" "$method" "$url" "$expected_status" "$actual_status" "$time_ms" "$success"
    
    # Nettoyage
    rm ${response_file} ${headers_file}
}

# Fonction pour tester avec telnet
test_with_telnet() {
    local method=$1
    local endpoint=$2
    local expected_status=$3
    local description=$4
    local data=$5
    local use_cookie=$6
    
    local url="${BASE_URL}${endpoint}"
    local start_time=$(date +%s.%N)
    local response_file=$(mktemp)
    
    # Préparer la requête HTTP
    local telnet_cmd=""
    telnet_cmd="${method} ${endpoint} HTTP/1.1\r\n"
    telnet_cmd="${telnet_cmd}Host: ${SERVER_HOST}\r\n"
    telnet_cmd="${telnet_cmd}User-Agent: ${USER_AGENT}\r\n"
    
    # Ajouter le cookie si nécessaire
    if [ "$use_cookie" = true ] && [ -s "$COOKIE_FILE" ] && grep -q "PHPSESSID" "$COOKIE_FILE"; then
        local session_id=$(grep "PHPSESSID" "$COOKIE_FILE" | awk '{print $7}')
        telnet_cmd="${telnet_cmd}Cookie: PHPSESSID=${session_id}\r\n"
    fi

    # Ajouter les données pour POST si nécessaire
    if [ "$method" = "POST" ] && [ ! -z "$data" ]; then
        telnet_cmd="${telnet_cmd}Content-Length: ${#data}\r\n"
        telnet_cmd="${telnet_cmd}\r\n"
        telnet_cmd="${telnet_cmd}${data}\r\n"
    else
        telnet_cmd="${telnet_cmd}\r\n"
    fi
    
    # Exécuter la commande telnet avec un timeout
    {
        echo -e "$telnet_cmd" | timeout $TIMEOUT telnet $SERVER_HOST $SERVER_PORT > $response_file 2>/dev/null
    } || {
        print_result "$description" "$method" "$url" "$expected_status" "ERROR" "N/A" false
        rm $response_file
        return
    }
    
    # Calcul du temps d'exécution
    local end_time=$(date +%s.%N)
    local time_ms=$(echo "($end_time - $start_time) * 1000" | bc | awk '{printf "%.2f", $0}')
    
    # Récupérer le code HTTP
    local actual_status=$(grep -i "^HTTP" $response_file | head -n 1 | awk '{print $2}')
    
    # Vérifier le résultat
    if [ "$actual_status" = "$expected_status" ]; then
        local success=true
    else
        local success=false
    fi
    
    # Afficher le résultat
    print_result "$description" "$method" "$url" "$expected_status" "$actual_status" "$time_ms" "$success"
    
    # Nettoyage
    rm $response_file
}

# Fonction pour se connecter et récupérer le cookie
login_and_get_cookie() {
    echo "Tentative de connexion pour récupérer le cookie..."
    
    # Construction de la commande curl pour se connecter
    login_cmd="curl -s -c ${COOKIE_FILE} -X POST \
            -d 'username=${USERNAME}&password=${PASSWORD}' \
            '${BASE_URL}${LOGIN_URL}'"
    
    # Exécuter la commande
    eval $login_cmd
    
    # Vérifier si le cookie a été récupéré
    if grep -q "PHPSESSID" "$COOKIE_FILE" 2>/dev/null; then
        local session_id=$(grep "PHPSESSID" "$COOKIE_FILE" | awk '{print $7}')
        echo -e "${GREEN}Connexion réussie, session ID: $session_id${RESET}"
        return 0
    else
        echo -e "${RED}Échec de la connexion, aucun cookie récupéré.${RESET}"
        return 1
    fi
}

# Fonction principale
main() {
    login_and_get_cookie

    echo -e "${YELLOW}SCRIPT DE TEST HTTP - UTILISANT CURL ET TELNET${RESET}"
    echo "Serveur testé: $BASE_URL"
    echo "=========================================================="
    echo
    
    echo -e "${YELLOW}TESTS AVEC CURL${RESET}"
    echo "--------------------------------------------------------"
    printf "%-11s | %-40s | %-6s | %-40s | %-9s | %-8s\n" \
           "RÉSULTAT" "DESCRIPTION" "MÉTHODE" "URL" "STATUS" "TEMPS"
    echo "--------------------------------------------------------"
    
    # Tests GET
    test_with_curl "GET" "/" 301 "GET valide sur la racine" "" "" false
    test_with_curl "GET" "/team.html" 200 "GET sur une ressource existante" "" "" false
    test_with_curl "GET" "/999" 404 "GET sur une ressource inexistante" "" "" false
    test_with_curl "GET" "/style.css" 200 "Fichier CSS principal" "" "" false
    test_with_curl "GET" "/favicon.ico" 200 "Image du logo" "" "" false
    test_with_curl "GET" "/upload.html" 301 "GET sur endpoint protégé sans auth" "" "" false
    
    echo
    echo -e "${YELLOW}TESTS DE FORMULAIRE PRÉNOM (POST)${RESET}"
    echo "--------------------------------------------------------"
    printf "%-11s | %-40s | %-6s | %-40s | %-9s | %-8s\n" \
           "RÉSULTAT" "DESCRIPTION" "MÉTHODE" "URL" "STATUS" "TEMPS"
    echo "--------------------------------------------------------"
    
    # Test du formulaire de prénom
    test_with_curl "GET" "/form.html" 200 "Page formulaire prénom" "" "" false
    test_with_curl "POST" "/cgi-bin/process.py" 200 "Soumission prénom valide" "firstname=Maurice" "" false
    test_with_curl "POST" "/cgi-bin/process.py" 200 "Soumission prénom vide" "firstname=" "" false
    
    echo
    echo -e "${YELLOW}TESTS TÉLÉCHARGEMENT ET UPLOAD DE FICHIERS${RESET}"
    echo "--------------------------------------------------------"
    printf "%-11s | %-40s | %-6s | %-40s | %-9s | %-8s\n" \
           "RÉSULTAT" "DESCRIPTION" "MÉTHODE" "URL" "STATUS" "TEMPS"
    echo "--------------------------------------------------------"
    
     # Test de down et upload de fichier
    test_with_curl "GET" "/images/DreamTeam42_logo.png" 200 "Page gestion fichiers" "" "" true
    test_with_curl "POST" "/medias/" 200 "Upload fichier existant" "-F 'file=@LOAD_IMG.jpg'" "-H 'Content-Type: multipart/form-data'" true
    test_with_curl "POST" "/upload.html" 403 "Upload fichier inexistant" "file=@LOAD.jpg" "Content-Type: multipart/form-data" true

    echo
    echo -e "${YELLOW}TESTS SUPPRESSION DE FICHIER (DELETE)${RESET}"
    echo "--------------------------------------------------------"
    printf "%-11s | %-40s | %-6s | %-40s | %-9s | %-8s\n" \
           "RÉSULTAT" "DESCRIPTION" "MÉTHODE" "URL" "STATUS" "TEMPS"
    echo "--------------------------------------------------------"
    
    # Test de suppression de fichier
    test_with_curl "GET" "/upload.html" 200 "Page gestion fichiers" "" "" true
    test_with_curl "DELETE" "/medias/LOAD_PNG.jpg" 200 "Suppression fichier existant" "" "" true
    test_with_curl "DELETE" "/medias/FILE999.jpg" 403 "Suppression fichier inexistant" "" "" true
    
    
    echo
    echo -e "${YELLOW}TESTS AVEC TELNET${RESET}"
    echo "--------------------------------------------------------"
    printf "%-11s | %-40s | %-6s | %-40s | %-9s | %-8s\n" \
           "RÉSULTAT" "DESCRIPTION" "MÉTHODE" "URL" "STATUS" "TEMPS"
    echo "--------------------------------------------------------"
    
    # Tests avec telnet
   
    echo -e "\nTest avec telnet" | tee -a $LOG_FILE
    
    test_with_telnet "GET" "/" 301 "Telnet - GET sur la racine" "" false
    test_with_telnet "GET" "/team.html" 200 "Telnet - GET sur ressource existante" "" false
    test_with_telnet "POST" "/cgi-bin/process.py" 200 "Telnet - POST avec données" "firstname=Pierre" "" false
    
    # Résumé
    echo
    echo "=========================================================="
    echo -e "RÉSUMÉ: ${GREEN}${PASSED_TESTS}/${TOTAL_TESTS}${RESET} tests réussis ($(echo "scale=1; ${PASSED_TESTS}*100/${TOTAL_TESTS}" | bc)% de succès)"

    # Nettoyage
    if [ -f "$COOKIE_FILE" ]; then
        rm "$COOKIE_FILE"
    fi

    # Test de charge avec Siege
    echo -e "${YELLOW}TEST DE CHARGE AVEC SIEGE${RESET}"
    echo "--------------------------------------------------------"
    echo "Lancement de Siege pour tester la charge du serveur..."
    echo "Appuyez sur CTRL+C pour arrêter le test."
    echo "========================================================="
    echo
    echo "Résultats de Siege:"
    echo "========================================================="
    siege -c 100 -t 1M $BASE_URL
    echo "========================================================="
    echo
    echo "Test de charge terminé."

}

# Lancer les tests
main