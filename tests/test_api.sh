#!/bin/bash
# CGMiner API Test Suite

HOST=${1:-127.0.0.1}
PORT=${2:-4028}
PASS=0
FAIL=0

echo "========================================"
echo "🧪 CGMiner API Test Suite"
echo "========================================"

test_command() {
    local cmd=$1
    local expected=$2
    
    echo -n "Testing '$cmd'... "
    response=$(echo "{\"command\":\"$cmd\"}" | nc -w 2 $HOST $PORT 2>/dev/null)
    
    if echo "$response" | grep -q "$expected"; then
        echo "✅ PASS"
        ((PASS++))
    else
        echo "❌ FAIL"
        ((FAIL++))
    fi
}

sleep 2

test_command "summary" "SUMMARY"
test_command "stats" "STATS"
test_command "pools" "POOLS"
test_command "version" "VERSION"
test_command "devs" "DEVS"

echo "========================================"
echo "📊 Test Results: $PASS passed, $FAIL failed"
echo "========================================"

[ $FAIL -eq 0 ] && exit 0 || exit 1
