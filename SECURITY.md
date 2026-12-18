# Security Policy

## Supported Version

| Version | Supported |
| --- | --- |
| `main` | Yes |

This is a hobbyist prototype. Security fixes are applied to the `main` branch.

## Reporting a Vulnerability

Please **do not** open a public issue for a security problem.

Use [GitHub private vulnerability reporting](https://github.com/reksastacode/ESP32-AutoFishFeeder/security/advisories/new) and include:

- A short description of the issue and its impact.
- Steps to reproduce it.
- The affected file, commit, or version.
- Any suggested fix or mitigation.

You should receive a reply when the report is reviewed. Please allow time for a fix before public disclosure.

## Credential Leaks

The firmware reads four values from `firmware/pakan_ikan/config.h`:

- `WIFI_SSID`
- `WIFI_PASS`
- `BOT_TOKEN`
- `ALLOWED_CHAT_ID`

`config.h` is listed in `.gitignore` and must never be committed.

If a Telegram bot token is exposed:

1. Open [@BotFather](https://t.me/BotFather).
2. Send `/revoke` and select the bot.
3. Replace `BOT_TOKEN` in `config.h` with the new token.
4. Upload the firmware again.

If Wi-Fi credentials are exposed, change the Wi-Fi password and update `config.h`.

If a credential was committed to a public repository, removing it in a later commit is not enough. Rewrite the git history or treat the credential as permanently compromised.

## Hardening Checklist

- Keep `config.h` local and out of git.
- Set `ALLOWED_CHAT_ID` to the intended chat only; other chats are rejected by the firmware.
- Do not share Serial Monitor logs publicly unless credentials are removed.
- Use a dedicated 2.4 GHz Wi-Fi network for the device when possible.
- Keep the ESP32 and sensor boards dry and physically secure.
- Review the bot's allowed users and commands in BotFather.
