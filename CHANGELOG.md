# Changelog

All notable changes to ZZF are listed here, newest first. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- Project documents: README, install and uninstall guides, compatibility, contributing, security, accessibility and support pages.
- An FPS measuring tool, `tools/measure_fps.py`, and the FPS baseline without ZZF: three scenes at 30 and 60 FPS on three installs ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)).
- A check that refuses game data in the repository, with tests, and a CI workflow that runs it with lint, type checks, tests and a secret scan.
