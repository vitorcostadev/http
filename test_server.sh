#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd "$SCRIPT_DIR"

SERVER_BIN="./http_server"
PORT=8080
BASE_URL="http://127.0.0.1:${PORT}"
PASSED=0
FAILED=0
SERVER_PID=""
TEST_TMP=$(mktemp -d)
BODY_FILE="${TEST_TMP}/response-body"
HEADERS_FILE="${TEST_TMP}/response-headers"
SERVER_LOG="${TEST_TMP}/server.log"

GREEN=$'\033[0;32m'
RED=$'\033[0;31m'
NC=$'\033[0m'

cleanup()
{
    if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
        echo
        echo "Stopping test server (PID: ${SERVER_PID})..."
        kill "$SERVER_PID"
        wait "$SERVER_PID" 2>/dev/null || true
    fi

    rm -f -- "$BODY_FILE" "$HEADERS_FILE" "$SERVER_LOG"
    rmdir -- "$TEST_TMP"
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

for dependency in curl nc make; do
    if ! command -v "$dependency" >/dev/null 2>&1; then
        echo "Required command not found: ${dependency}" >&2
        exit 1
    fi
done

echo "Building the server..."
make

echo "Starting the server for tests on port ${PORT}..."
"$SERVER_BIN" >"$SERVER_LOG" 2>&1 &
SERVER_PID=$!

READY=0
for _ in {1..20}; do
    if curl --silent --max-time 1 -o /dev/null "${BASE_URL}/" 2>/dev/null; then
        READY=1
        break
    fi
    if ! kill -0 "$SERVER_PID" 2>/dev/null; then
        break
    fi
    sleep 0.25
done

if [[ "$READY" -ne 1 ]]; then
    echo "Failed to start the HTTP server." >&2
    cat "$SERVER_LOG" >&2
    exit 1
fi

request_status()
{
    curl --silent --show-error --max-time 4 \
        --dump-header "$HEADERS_FILE" \
        --output "$BODY_FILE" \
        --write-out '%{http_code}' \
        "$@"
}

assert_test()
{
    local test_name="$1"
    local expected_status="$2"
    local actual_status="$3"
    local extra_check="$4"

    if [[ "$actual_status" == "$expected_status" && "$extra_check" == "1" ]]; then
        echo -e "[${GREEN}PASS${NC}] ${test_name} (HTTP ${actual_status})"
        PASSED=$((PASSED + 1))
    else
        echo -e "[${RED}FAIL${NC}] ${test_name} (expected HTTP ${expected_status}, got ${actual_status})"
        FAILED=$((FAILED + 1))
    fi
}

echo
echo "Running HTTP server acceptance tests..."

if STATUS=$(request_status "${BASE_URL}/"); then
    if grep -Eiq '^Content-Type:[[:space:]]*text/html' "$HEADERS_FILE"; then
        CHECK=1
    else
        CHECK=0
    fi
else
    STATUS=000
    CHECK=0
fi
assert_test "GET / serves the index page as HTML" 200 "$STATUS" "$CHECK"

if STATUS=$(request_status "${BASE_URL}/style.css"); then
    if grep -Eiq '^Content-Type:[[:space:]]*text/css' "$HEADERS_FILE"; then
        CHECK=1
    else
        CHECK=0
    fi
else
    STATUS=000
    CHECK=0
fi
assert_test "GET /style.css returns the CSS MIME type" 200 "$STATUS" "$CHECK"

if STATUS=$(request_status --path-as-is "${BASE_URL}/../etc/passwd"); then
    :
else
    STATUS=000
fi
assert_test "Directory traversal is rejected" 403 "$STATUS" 1

if STATUS=$(request_status "${BASE_URL}/resource-that-does-not-exist.html"); then
    if grep -q "404" "$BODY_FILE"; then
        CHECK=1
    else
        CHECK=0
    fi
else
    STATUS=000
    CHECK=0
fi
assert_test "Missing resources return the custom 404 page" 404 "$STATUS" "$CHECK"

if STATUS=$(request_status \
    --request POST \
    --header "Content-Type: application/json" \
    --data '{"test":"ok"}' \
    "${BASE_URL}/api"); then
    :
else
    STATUS=000
fi
assert_test "POST with a JSON body succeeds" 200 "$STATUS" 1

if STATUS=$(
    printf 'POST /api HTTP/1.1\r\nHost: localhost:%s\r\n\r\n' "$PORT" \
        | nc -w 2 127.0.0.1 "$PORT" \
        | awk 'NR == 1 { print $2 }'
); then
    :
else
    STATUS=000
fi
assert_test "POST without Content-Length returns 411" 411 "$STATUS" 1

if STATUS=$(request_status --request DELETE "${BASE_URL}/"); then
    :
else
    STATUS=000
fi
assert_test "Unsupported DELETE method returns 405" 405 "$STATUS" 1

echo
echo "Test summary: ${PASSED} passed, ${FAILED} failed."

if [[ "$FAILED" -eq 0 ]]; then
    echo -e "${GREEN}All acceptance tests passed.${NC}"
    exit 0
fi

echo -e "${RED}Some acceptance tests failed.${NC}"
exit 1
