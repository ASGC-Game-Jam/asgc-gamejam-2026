# Gitea Two-Factor Authentication

See [development setup](../SETUP.md) for the source repository and LFS setup.

GitHub hosts the source repository. The project's Gitea server hosts LFS assets and locks. If two-factor authentication is enabled on Gitea, use a personal access token for HTTPS Git LFS authentication instead of the local account password.

1. Sign in to [Gitea](https://asgc.freemyip.com/).
2. Open [Settings > Applications](https://asgc.freemyip.com/user/settings/applications). Create a token with only the repository access needed for your contributor workflow.
3. From the project root, run `git lfs pull`. When Git prompts for Gitea credentials, enter your Gitea username and use the token as the password. Keep GitHub credentials separate.
4. Run `git lfs locks` to verify access to the lock service.

If Git keeps using an old credential, remove or update the Gitea entry in your configured credential manager, then retry. Do not paste a token into a shell command, commit, chat, screenshot, or diagnostic log. Do not print stored credentials to verify them.

## WSL and PowerShell

Run the following in each shell to identify its credential helper:

```sh
git config --show-origin --get-all credential.helper
```

A WSL setup that invokes Windows Git Credential Manager can share the Windows credential store with PowerShell. A separate Linux helper uses a different store. Use the configured helper, not a plaintext credential file, and confirm the host is `asgc.freemyip.com` for LFS operations.

If the commands fail, share the error with Tech after removing any credentials or tokens.
