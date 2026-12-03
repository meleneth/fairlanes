# Local Android verification

The build stays in Docker. The emulator runs on the x86-64 Linux host using KVM.
Host prerequisites: accessible /dev/kvm, Java, curl, unzip, and Android emulator runtime libraries. No Android Studio required.

```bash
bash android/emulator.sh setup
bash android/verify-emulator.sh
```

Setup installs an isolated user-owned SDK and creates an API 35 Google APIs x86-64 AVD. Review and accept SDK licenses when prompted. Verification boots the emulator, builds the x86-64 debug APK in Docker, installs it, starts the Fairlanes activity, checks startup and process liveness, and captures logcat and a screenshot under android/verification. It is a startup smoke test, not a gameplay regression.

The emulator stays running for interactive verification. Use `bash android/emulator.sh stop` when finished. Set FAIRLANES_EMULATOR_HEADLESS=1 for headless execution. Default emulator port is 5556; override FAIRLANES_EMULATOR_PORT with an unused even port.

The normal phone build remains arm64-v8a. The debug APK output path is shared; rerun the normal Docker build before installing on an ARM64 phone. No GitHub Actions are used.
