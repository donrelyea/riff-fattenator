#!/usr/bin/env bash
# Sign and notarize Riff Fattenator macOS artefacts.
# Required secrets (GitHub Actions):
#   MACOS_CERT_P12_BASE64, MACOS_CERT_PASSWORD,
#   APPLE_API_KEY_P8_BASE64, APPLE_API_KEY_ID, APPLE_API_ISSUER_ID, APPLE_TEAM_ID
# If secrets are missing, ad-hoc sign and continue so CI can still upload builds.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ARTEFACTS="${1:-$ROOT/build/RiffFattenator_artefacts/Release}"
VST3="$ARTEFACTS/VST3/Riff Fattenator.vst3"
AU="$ARTEFACTS/AU/Riff Fattenator.component"
APP="$ARTEFACTS/Standalone/Riff Fattenator.app"

have_secrets=1
for v in MACOS_CERT_P12_BASE64 MACOS_CERT_PASSWORD APPLE_API_KEY_P8_BASE64 APPLE_API_KEY_ID APPLE_API_ISSUER_ID APPLE_TEAM_ID; do
  if [[ -z "${!v:-}" ]]; then
    have_secrets=0
  fi
done

sign_adhoc() {
  echo "NOTICE: macOS signing secrets are not configured on this repository."
  echo "NOTICE: Continuing with ad-hoc signing so CI can still build, test, run pluginval, and upload artefacts."
  for bundle in "$VST3" "$AU" "$APP"; do
    if [[ -e "$bundle" ]]; then
      codesign --force --deep --sign - "$bundle" || true
    fi
  done
}

if [[ "$have_secrets" -eq 0 ]]; then
  sign_adhoc
  exit 0
fi

WORKDIR="$(mktemp -d)"
cleanup() { rm -rf "$WORKDIR"; }
trap cleanup EXIT

KEYCHAIN="$WORKDIR/rf-signing.keychain-db"
KEYCHAIN_PASSWORD="$(openssl rand -base64 24)"
CERT_P12="$WORKDIR/cert.p12"
API_KEY="$WORKDIR/AuthKey.p8"

echo "$MACOS_CERT_P12_BASE64" | base64 --decode > "$CERT_P12"
echo "$APPLE_API_KEY_P8_BASE64" | base64 --decode > "$API_KEY"

security create-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security set-keychain-settings -lut 21600 "$KEYCHAIN"
security unlock-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security import "$CERT_P12" -k "$KEYCHAIN" -P "$MACOS_CERT_PASSWORD" -T /usr/bin/codesign -T /usr/bin/security
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security list-keychains -d user -s "$KEYCHAIN" login.keychain

IDENTITY="$(security find-identity -v -p codesigning "$KEYCHAIN" | awk -F'"' 'NR==1 {print $2}')"
if [[ -z "$IDENTITY" ]]; then
  echo "ERROR: No codesigning identity found after importing the certificate."
  exit 1
fi

echo "Signing with identity: $IDENTITY"
for bundle in "$VST3" "$AU" "$APP"; do
  if [[ -e "$bundle" ]]; then
    codesign --force --deep --options runtime --timestamp --sign "$IDENTITY" "$bundle"
    codesign --verify --verbose=2 "$bundle"
  fi
done

NOTARY_ZIP="$WORKDIR/Riff-Fattenator-notarize.zip"
STAGE="$WORKDIR/stage"
mkdir -p "$STAGE"
[[ -e "$VST3" ]] && ditto "$VST3" "$STAGE/Riff Fattenator.vst3"
[[ -e "$AU" ]] && ditto "$AU" "$STAGE/Riff Fattenator.component"
[[ -e "$APP" ]] && ditto "$APP" "$STAGE/Riff Fattenator.app"
ditto -c -k --keepParent "$STAGE" "$NOTARY_ZIP"

xcrun notarytool submit "$NOTARY_ZIP" \
  --key "$API_KEY" \
  --key-id "$APPLE_API_KEY_ID" \
  --issuer "$APPLE_API_ISSUER_ID" \
  --wait

for bundle in "$VST3" "$AU" "$APP"; do
  if [[ -e "$bundle" ]]; then
    xcrun stapler staple "$bundle" || true
  fi
done

echo "Signing and notarization complete."
