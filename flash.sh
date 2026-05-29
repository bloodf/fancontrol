#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="${ROOT_DIR}/data"
ENV_NAME="esp32c3"
UPLOAD_PORT="${UPLOAD_PORT:-${PORT:-}}"
WIFI_SSID="${WIFI_SSID:-}"
WIFI_PASSWORD="${WIFI_PASSWORD:-${WIFI_PASS:-}}"
MQTT_HOST="${MQTT_HOST:-}"
MQTT_PORT="${MQTT_PORT:-1883}"
MQTT_USER="${MQTT_USER:-}"
MQTT_PASSWORD="${MQTT_PASSWORD:-${MQTT_PASS:-}}"
MQTT_CLIENT_ID="${MQTT_CLIENT_ID:-}"

usage() {
  cat <<'EOF'
Usage:
  ./flash.sh [options]

Options:
  --ssid VALUE              WiFi SSID to provision into LittleFS.
  --password VALUE          WiFi password. Empty is allowed for open WiFi.
  --port VALUE              Serial upload port, for example /dev/cu.usbmodem1101.
  --env VALUE               PlatformIO environment. Default: esp32c3.
  --mqtt-host VALUE         MQTT broker host for Home Assistant auto-discovery.
  --mqtt-port VALUE         MQTT broker port. Default: 1883.
  --mqtt-user VALUE         MQTT username.
  --mqtt-password VALUE     MQTT password.
  --mqtt-client-id VALUE    MQTT client id. Empty lets firmware derive one.
  -h, --help                Show this help.

Environment variables with the same names are also supported:
  WIFI_SSID, WIFI_PASSWORD, UPLOAD_PORT, MQTT_HOST, MQTT_PORT,
  MQTT_USER, MQTT_PASSWORD, MQTT_CLIENT_ID

The script uploads firmware first, then uploads LittleFS web/config files.
WiFi and MQTT config files are written only temporarily before uploadfs and
are restored/removed locally after the upload finishes.
EOF
}

die() {
  echo "error: $*" >&2
  exit 1
}

json_escape() {
  local value="$1"
  value="${value//\\/\\\\}"
  value="${value//\"/\\\"}"
  value="${value//$'\n'/\\n}"
  value="${value//$'\r'/\\r}"
  printf '%s' "$value"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --ssid)
      [[ $# -ge 2 ]] || die "--ssid needs a value"
      WIFI_SSID="$2"; shift 2 ;;
    --password|--pass)
      [[ $# -ge 2 ]] || die "--password needs a value"
      WIFI_PASSWORD="$2"; shift 2 ;;
    --port)
      [[ $# -ge 2 ]] || die "--port needs a value"
      UPLOAD_PORT="$2"; shift 2 ;;
    --env)
      [[ $# -ge 2 ]] || die "--env needs a value"
      ENV_NAME="$2"; shift 2 ;;
    --mqtt-host|--ha-host)
      [[ $# -ge 2 ]] || die "--mqtt-host needs a value"
      MQTT_HOST="$2"; shift 2 ;;
    --mqtt-port|--ha-port)
      [[ $# -ge 2 ]] || die "--mqtt-port needs a value"
      MQTT_PORT="$2"; shift 2 ;;
    --mqtt-user|--ha-user)
      [[ $# -ge 2 ]] || die "--mqtt-user needs a value"
      MQTT_USER="$2"; shift 2 ;;
    --mqtt-password|--mqtt-pass|--ha-password|--ha-pass)
      [[ $# -ge 2 ]] || die "--mqtt-password needs a value"
      MQTT_PASSWORD="$2"; shift 2 ;;
    --mqtt-client-id)
      [[ $# -ge 2 ]] || die "--mqtt-client-id needs a value"
      MQTT_CLIENT_ID="$2"; shift 2 ;;
    -h|--help)
      usage; exit 0 ;;
    *)
      die "unknown option: $1" ;;
  esac
done

if [[ -z "${WIFI_SSID}" && -n "${WIFI_PASSWORD}" ]]; then
  die "--password was provided without --ssid"
fi
if [[ ! "${MQTT_PORT}" =~ ^[0-9]+$ ]]; then
  die "--mqtt-port must be numeric"
fi

PIO_BIN="${PIO_BIN:-pio}"
if ! command -v "${PIO_BIN}" >/dev/null 2>&1; then
  if [[ -x "${HOME}/.platformio/penv/bin/pio" ]]; then
    PIO_BIN="${HOME}/.platformio/penv/bin/pio"
  else
    die "PlatformIO CLI not found. Set PIO_BIN=/path/to/pio"
  fi
fi

mkdir -p "${DATA_DIR}"

WIFI_FILE="${DATA_DIR}/wifi.json"
MQTT_FILE="${DATA_DIR}/mqtt.json"
WIFI_BACKUP=""
MQTT_BACKUP=""
WIFI_HAD_FILE=0
MQTT_HAD_FILE=0

cleanup() {
  if [[ -n "${WIFI_BACKUP}" ]]; then
    if [[ "${WIFI_HAD_FILE}" == "1" ]]; then cp "${WIFI_BACKUP}" "${WIFI_FILE}"; else rm -f "${WIFI_FILE}"; fi
    rm -f "${WIFI_BACKUP}"
  fi
  if [[ -n "${MQTT_BACKUP}" ]]; then
    if [[ "${MQTT_HAD_FILE}" == "1" ]]; then cp "${MQTT_BACKUP}" "${MQTT_FILE}"; else rm -f "${MQTT_FILE}"; fi
    rm -f "${MQTT_BACKUP}"
  fi
}
trap cleanup EXIT

backup_file() {
  local file="$1"
  local var_name="$2"
  local had_name="$3"
  local backup
  backup="$(mktemp)"
  if [[ -f "${file}" ]]; then
    cp "${file}" "${backup}"
    printf -v "${had_name}" '1'
  else
    : > "${backup}"
    printf -v "${had_name}" '0'
  fi
  printf -v "${var_name}" '%s' "${backup}"
}

if [[ -n "${WIFI_SSID}" ]]; then
  backup_file "${WIFI_FILE}" WIFI_BACKUP WIFI_HAD_FILE
  printf '%s\n%s\n' "${WIFI_SSID}" "${WIFI_PASSWORD}" > "${WIFI_FILE}"
fi

if [[ -n "${MQTT_HOST}" ]]; then
  backup_file "${MQTT_FILE}" MQTT_BACKUP MQTT_HAD_FILE
  cat > "${MQTT_FILE}" <<EOF
{"host":"$(json_escape "${MQTT_HOST}")","port":${MQTT_PORT},"user":"$(json_escape "${MQTT_USER}")","pass":"$(json_escape "${MQTT_PASSWORD}")","clientId":"$(json_escape "${MQTT_CLIENT_ID}")","enabled":true}
EOF
fi

PIO_ARGS=(-e "${ENV_NAME}")
if [[ -n "${UPLOAD_PORT}" ]]; then
  PIO_ARGS+=(--upload-port "${UPLOAD_PORT}")
fi

echo ">> Firmware upload (${ENV_NAME})"
"${PIO_BIN}" run "${PIO_ARGS[@]}" -t upload

echo ">> LittleFS upload: web files"
if [[ -n "${WIFI_SSID}" ]]; then echo ">> LittleFS upload: WiFi credentials included"; fi
if [[ -n "${MQTT_HOST}" ]]; then echo ">> LittleFS upload: MQTT/Home Assistant config included"; fi
"${PIO_BIN}" run "${PIO_ARGS[@]}" -t uploadfs

echo ">> Done"
