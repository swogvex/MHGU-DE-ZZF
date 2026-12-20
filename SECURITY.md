# Security policy

## Supported versions

| Version | Supported |
|---|:-:|
| Latest release | ✅ |
| Older releases | ❌ Update first |

## What ZZF touches

| Part | What it does | Risk we guard against |
|---|---|---|
| Forge plugin (C17) | Runs inside the game through MHGU Recomp | Crashes, memory errors, broken saves |
| Converters (Python) | Read your own game and Frontier files and write ZZF's data on your PC | Files that are damaged or crafted to attack the tool |
| Save file | Keeps what ZZF adds in its own file | Loss of progress |

ZZF never asks for passwords, keys or accounts, never downloads game files, and has no online service of its own. ZZF's planned installer will download only the published release files of the mods ZZF carries (Magnet Spike + Tonfa by 403JT), at a pinned version checked by SHA-256. Online play goes through MHGU Recomp.

## Report a vulnerability

Please **do not** open a public issue. Use GitHub's [private vulnerability report](https://github.com/swogvex/MHGU-ZZF/security/advisories/new) and include:

1. What is affected (plugin, a converter, the save) and the ZZF version.
2. The steps that show the problem.
3. What an attacker could do with it.

You will get an answer within 7 days. Fixes ship in a new release, and reporters are credited unless they prefer not to be.

## Our own safeguards

- CI refuses game data and scans for leaked secrets on every push.
- GitHub Actions are pinned to exact commits and run with read-only permissions.
- Converters check sizes, offsets and paths before trusting a file, and never write outside their output folder.
- Saves are backed up before any tool touches them.
