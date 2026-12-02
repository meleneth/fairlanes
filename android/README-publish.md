# Independent Android deployment

Run on the development machine from the repository root:

```bash
bash android/publish-apk.sh
```

Builds and signs an ARM64 APK in local Docker, uploads the finished APK, and
rebuilds only the existing remote Nginx serving image. Does not invoke the WASM
build or ordinary deployment script. Both deployments share the existing
fairlanes-staging web service; the ordinary rsync excludes /mobile/ so it does
not delete published APKs.

Download: https://whirred.io/fairlanes-staging/mobile/fairlanes.apk

Requires SSH/SCP access, local Docker, unzip, curl, sha256sum and the existing
remote dist/fairlanes deployment. The public URL must route to fairlanes-staging.
The script verifies the public APK checksum. Install from the browser or file
manager on Android, allowing installation from that source when prompted.
Keep the local debug signing identity for future updates. This is a public
development build, not a production release.
