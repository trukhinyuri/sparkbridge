# Contributing

Start with the [build](docs/Build.md) and [architecture](docs/Design.md). Keep changes scoped to one behavior. Preserve Microsoft attribution and MS-PL terms.

1. Describe the failure and the exact stage affected. Separate Windows playback, client discovery, transport and listening results.
2. Build both targets and run the offline suite. Include a regression test for changes to format selection, packaging or diagnostics.
3. For kernel changes explain buffer ownership, synchronization, IRQL constraints, teardown and recovery. Record hardware tests or explicitly mark them pending.
4. Submit a pull request with build numbers and a short redacted result. Never commit lab credentials, binary packages, machine-specific paths or private logs.

Please follow [SECURITY.md](SECURITY.md) for sensitive findings.
