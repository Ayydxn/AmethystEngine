# AGENTS.md

Instructions for AI coding agents working on **Friday Night Funkin' - Amethyst Engine**, a C++ rewrite of the original [Friday Night Funkin'](https://github.com/FunkinCrew/Funkin).

Always follow the [contribution guidelines](CONTRIBUTING.md), and read the [engine architecture outline](Docs/EngineArchitecture.md) before making potentially large changes. The [building documentation](Docs/Building.md) covers project setup and building from source. Scripts are Batch files (`.bat`) on Windows and Bash scripts (`.sh`) elsewhere, so run the one that matches your OS. Unless you need to build and run the game to test things, you don't need the original game assets, so run the `GenerateProjectFiles` script instead of `Setup`.

## Working Rules

- Do **ONLY** what was asked and nothing more. No drive-by refactors, renames or reformatting.
- Always ask before adding a new dependency, changing the Premake build scripts or making an architectural change.
- If you notice an unrelated bug, report it instead of fixing it automatically.
- Never say something builds or works unless you built or ran it successfully. If there is anything you could not check, say so and what it was.
- **NEVER** under any circumstances commit the original game assets.
- Do not open a pull request until a human has read and understood the changes, and always disclose AI assistance in it.
