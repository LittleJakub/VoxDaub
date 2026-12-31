# Contributing to VoxDaub

Thanks for your interest in improving VoxDaub! This project follows the
[Contributor Covenant](CODE_OF_CONDUCT.md), and all participation is expected to be respectful.
VoxDaub is a fork of [Bleu Vox](https://github.com/LlomenYT/bleu-vox) by skinboy.pro; changes stay under
the AGPL-3.0 licence (see [Licence](#licence)).

## Report a bug or ask for a feature

- Search [existing issues](../../issues) first.
- Open a [bug report](../../issues/new?template=bug_report.yml) with your OS, DAW and version, exact steps,
  expected vs. actual behaviour, and a screenshot if possible.
- Open a [feature request](../../issues/new?template=feature_request.yml) for ideas.
- Security problems: do **not** open a public issue — follow [SECURITY.md](SECURITY.md).

## Development setup

Requirements: CMake ≥ 3.22, Visual Studio 2022 Build Tools (C++ workload on Windows) or Xcode command line
tools (macOS), and the JUCE 8 submodule.

```sh
git clone --recurse-submodules https://github.com/LittleJakub/VoxDaub.git
cd VoxDaub
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target VoxDaub_VST3 VoxDaub_Standalone VoxDaubTests
build\VoxDaubTests_artefacts\Release\VoxDaubTests.exe snapshots
```

The offline test harness must print `ALL TESTS PASSED` before a pull request is submitted. It also writes
the UI snapshots used in the README — if your change alters the UI, attach or commit the regenerated
images into `docs/screenshots/`.

## Code style

- C++17, 4-space indentation, JUCE naming conventions already used in `Source/`.
- Keep differences focused: one logical change per pull request, no drive-by reformatting.
- Brush list, colours and parameters live in `Source/Effects.cpp`; DSP in `Source/DSP.cpp`; theme and
  logo in `Source/Theme.cpp`; layout in `Source/PluginEditor.cpp`; canvas in `Source/Canvas.cpp`.
- Update `CHANGELOG.md` under `[Unreleased]` (Keep a Changelog format: Added / Changed / Fixed / Removed).
- Keep the AGPL-3.0 licence and the upstream credit to Bleu Vox / skinboy.pro intact.

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org/):

```
feat(effects): add gate mode to Chop
fix(ui): stop the stems label from clipping
docs: regenerate README screenshots
```

## Pull requests

- Fill in the [pull request template](.github/PULL_REQUEST_TEMPLATE.md).
- Describe what changed and how you tested it (DAW, OS, test harness result).
- By contributing you agree your work is licensed under AGPL-3.0.

## Licence

VoxDaub is licensed under the GNU Affero General Public License v3.0 — see [LICENSE](LICENSE).
