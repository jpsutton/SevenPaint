# Checking a download

Every release file comes with a GPG signature, and the release includes a
signed `SHA256SUMS`. The release key is
[`packaging/sevenpaint-signing-key.asc`](../packaging/sevenpaint-signing-key.asc),
fingerprint `B62D A8DF 7387 C03A 7EC7  39D3 81A9 A985 E693 46B5`.

```bash
gpg --import sevenpaint-signing-key.asc
```

```bash
gpg --verify SHA256SUMS.sig SHA256SUMS && sha256sum --check --ignore-missing SHA256SUMS
```

`SevenPaint.app` and `SevenPaint.exe` are also code-signed with
[`packaging/sevenpaint-codesign.crt`](../packaging/sevenpaint-codesign.crt), a
self-signed certificate for "SevenPaint (jpsutton)" with SHA-256 fingerprint
`F8:65:AB:1A:F2:92:83:1B:68:F6:69:3F:05:DA:2E:C5:AD:2C:7D:91:4F:49:4B:B7:BB:A7:05:AB:83:26:67:02`.
