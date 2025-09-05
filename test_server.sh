#!/bin/bash

echo "Testing server endpoints..."

echo -e "\n1. Testing GET / (should return home.html):"
curl -s http://localhost/ | head -20

echo -e "\n\n2. Testing GET /data (should return JSON):"
curl -s http://localhost/data

echo -e "\n\n3. Testing POST /api/v1/ingest/dht:"
curl -s -X POST http://localhost/api/v1/ingest/dht \
  -H "Content-Type: application/json" \
  -d '{"temperature": 23.5, "humidity": 65.2}'

echo -e "\n\n4. Testing GET /data again (should show updated values):"
curl -s http://localhost/data

echo -e "\n\n5. Testing invalid endpoint (should return 404):"
curl -s -w "HTTP Status: %{http_code}\n" http://localhost/invalid

echo -e "\nDone!"
