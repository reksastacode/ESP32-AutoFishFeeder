# Contributing

Thanks for considering a contribution to **ESP32 Auto Fish Feeder**! Bug reports, wiring improvements, documentation fixes, and new features are all welcome.

## Before You Start

- Search [existing issues](https://github.com/reksastacode/ESP32-AutoFishFeeder/issues) before opening a new one.
- For a large change, open an issue first so we can agree on the approach.
- **Never post real Wi-Fi credentials, Telegram bot tokens, or chat IDs** in an issue, PR, commit, or screenshot.

## Ways to Contribute

- Report a bug with the issue template.
- Improve the wiring diagrams, photos, or Indonesian/English documentation.
- Test the firmware on your own hardware and share the results.
- Submit a pull request for a bug fix or feature.
- Suggest a new feature in the roadmap.

## Development Setup

1. Fork and clone the repository:

   ```bash
   git clone https://github.com/<your-username>/ESP32-AutoFishFeeder.git
   cd ESP32-AutoFishFeeder
   ```

2. Install the Arduino ESP32 core and the libraries listed in [`README.md`](README.md#2-install-the-arduino-esp32-core-and-libraries).

3. Create your local configuration:

   ```bash
   cp firmware/pakan_ikan/config.example.h firmware/pakan_ikan/config.h
   ```

   Fill `config.h` with test credentials. The file is ignored by git.

4. If possible, run the bring-up sketch from [`firmware/test_bringup/`](firmware/test_bringup/README.md) before testing the main firmware.

## Branch and Commit Style

- Create a topic branch from `main`:

  ```bash
  git checkout -b fix/telegram-confirm-timeout
  ```

- Use clear commit messages in the conventional commit style when practical:

  ```text
  feat: add portion selector
  fix: prevent relay from firing when food level is invalid
  docs: clarify DS18B20 pull-up wiring
  ```

- Keep each commit focused on one change.

## Firmware Style

- Keep the existing 2-space indentation and Arduino C++ structure.
- Do not add blocking delays inside the main loop unless the timing is documented.
- Check limits before moving the servo; keep the buzzer warning before movement.
- Preserve the existing pin map unless the change is intentional and documented.
- Test on hardware when possible and include the board/core versions in your PR.
- Do not add secrets or personal data to code, comments, or logs.

## Documentation Style

- Use clear headings, short paragraphs, and tables for pin maps and parameters.
- Update both `README.md` and `README.id.md` when changing user-facing setup steps.
- Keep relative links working after moving files.
- Use SI units and state sensor limitations clearly (for example, TDS is not turbidity).

## Hardware Changes

- Update the wiring guide in [`hardware/wiring/`](hardware/wiring/) and the pin table in both READMEs.
- Include a photo or diagram when the physical layout changes.
- State the power source, measured current if known, and safety notes.
- Verify that no sensor input exceeds 3.3 V.

## Pull Request Checklist

- [ ] My change is focused and has a clear description.
- [ ] I did not commit `config.h`, Wi-Fi credentials, or Telegram tokens.
- [ ] I updated the documentation and links affected by my change.
- [ ] I tested the change on hardware, or explained what could not be tested.
- [ ] I followed the [Code of Conduct](CODE_OF_CONDUCT.md).

## Reporting a Security Issue

Do not open a public issue for a security problem. Follow [`SECURITY.md`](SECURITY.md).

## License

By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE).
