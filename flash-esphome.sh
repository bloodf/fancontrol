#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CONFIG="${ROOT_DIR}/esphome/fancontrol.yaml"
SECRETS="${ROOT_DIR}/esphome/secrets.yaml"
UPLOAD_PORT="${UPLOAD_PORT:-${PORT:-}}"
WIFI_SSID="${WIFI_SSID:-}"
WIFI_PASSWORD="${WIFI_PASSWORD:-${WIFI_PASS:-}}"
FALLBACK_AP_PASSWORD="${FALLBACK_AP_PASSWORD:-fancontrol123}"

usage() {
  cat <<'EOF'
Usage:
  ./flash-esphome.sh [options]

Options:
  --ssid VALUE       WiFi SSID compiled into ESPHome firmware.
  --password VALUE   WiFi password compiled into ESPHome firmware.
  --port VALUE       Serial upload port, for example /dev/cu.usbmodem1101.
  --config VALUE     ESPHome YAML config path. Default: esphome/fancontrol.yaml.
  -h, --help         Show this help.

Environment variables are also supported:
  WIFI_SSID, WIFI_PASSWORD, FALLBACK_AP_PASSWORD, UPLOAD_PORT

This flashes the ESPHome Native API firmware. It replaces the PlatformIO
firmware currently on the device, but can be reversed by running ./flash.sh.
EOF
}

die() {
  echo "error: $*" >&2
  exit 1
}

yaml_escape() {
  local value="$1"
  value="${value//\\/\\\\}"
  value="${value//\"/\\\"}"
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
    --config)
      [[ $# -ge 2 ]] || die "--config needs a value"
      CONFIG="$2"; shift 2 ;;
    -h|--help)
      usage; exit 0 ;;
    *)
      die "unknown option: $1" ;;
  esac
done

if [[ -z "${WIFI_SSID}" && -n "${WIFI_PASSWORD}" ]]; then
  die "--password was provided without --ssid"
fi
if [[ ! -f "${CONFIG}" ]]; then
  die "config not found: ${CONFIG}"
fi

ESPHOME_BIN="${ESPHOME_BIN:-}"
if [[ -z "${ESPHOME_BIN}" ]]; then
  if command -v esphome >/dev/null 2>&1; then
    ESPHOME_BIN="esphome"
  elif command -v uvx >/dev/null 2>&1; then
    ESPHOME_BIN="uvx --with pip esphome"
  elif [[ -x "${HOME}/.platformio/penv/bin/uvx" ]]; then
    ESPHOME_BIN="${HOME}/.platformio/penv/bin/uvx --with pip esphome"
  else
    die "ESPHome not found. Install esphome or set ESPHOME_BIN."
  fi
fi

SECRETS_BACKUP=""
SECRETS_HAD_FILE=0
cleanup() {
  if [[ -n "${SECRETS_BACKUP}" ]]; then
    if [[ "${SECRETS_HAD_FILE}" == "1" ]]; then
      cp "${SECRETS_BACKUP}" "${SECRETS}"
    else
      rm -f "${SECRETS}"
    fi
    rm -f "${SECRETS_BACKUP}"
  fi
}
trap cleanup EXIT

if [[ -n "${WIFI_SSID}" ]]; then
  SECRETS_BACKUP="$(mktemp)"
  if [[ -f "${SECRETS}" ]]; then
    cp "${SECRETS}" "${SECRETS_BACKUP}"
    SECRETS_HAD_FILE=1
  else
    : > "${SECRETS_BACKUP}"
  fi
  cat > "${SECRETS}" <<EOF
wifi_ssid: "$(yaml_escape "${WIFI_SSID}")"
wifi_password: "$(yaml_escape "${WIFI_PASSWORD}")"
fallback_ap_password: "$(yaml_escape "${FALLBACK_AP_PASSWORD}")"
EOF
elif [[ ! -f "${SECRETS}" ]]; then
  die "missing ${SECRETS}. Pass --ssid/--password or copy esphome/secrets.example.yaml."
fi

RUN_ARGS=("${CONFIG}")
if [[ -n "${UPLOAD_PORT}" ]]; then
  RUN_ARGS+=(--device "${UPLOAD_PORT}")
fi

echo ">> Flashing ESPHome Native API firmware"
# shellcheck disable=SC2086
${ESPHOME_BIN} run "${RUN_ARGS[@]}"
