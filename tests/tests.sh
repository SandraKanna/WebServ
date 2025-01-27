#!/bin/bash

SERVER1="http://localhost:8080" # Adresse de votre serveur HTTP
SERVER2="http://localhost:4242" # Adresse du serveur Nginx
ENDPOINTS=("index.html" "form.html" "upload.html" "team.html")

compare_responses() {
    local endpoint=$1

    echo "Comparing responses for endpoint: $endpoint"
    echo "--------------------------------------------"

    # Requête vers le premier serveur
    RESPONSE1=$(curl -s -o /tmp/server1_response -D - "${SERVER1}/${endpoint}")
    STATUS1=$(head -n 1 /tmp/server1_response)
    HEADERS1=$(grep -v "^$" /tmp/server1_response)

    # Requête vers le second serveur
    RESPONSE2=$(curl -s -o /tmp/server2_response -D - "${SERVER2}/${endpoint}")
    STATUS2=$(head -n 1 /tmp/server2_response)
    HEADERS2=$(grep -v "^$" /tmp/server2_response)

    echo "Server 1 (HTTP):"
    echo "$STATUS1"
    echo "Headers:"
    echo "$HEADERS1"
    echo ""

    echo "Server 2 (Nginx):"
    echo "$STATUS2"
    echo "Headers:"
    echo "$HEADERS2"
    echo ""

    # Comparaison des contenus
    diff <(tail -n +2 /tmp/server1_response) <(tail -n +2 /tmp/server2_response) > /tmp/diff_output
    if [ -s /tmp/diff_output ]; then
        echo "Differences in content:"
        cat /tmp/diff_output
    else
        echo "Content is identical."
    fi

    echo "============================================"
    rm /tmp/server1_response /tmp/server2_response
}

# Parcours de tous les endpoints
for endpoint in "${ENDPOINTS[@]}"; do
    compare_responses "$endpoint"
done
