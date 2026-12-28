# Do NOT fork the project

Contributors work from branches in the shared repository. Clone the project rather than creating a fork.

# Development Setup

This guide walks through setting up your development environment for the
ASGC Game Jam 2026 project

## Requirements

Install the following before cloning the repository

- [Git](https://git-scm.com/install/)
- [Git LFS](https://git-lfs.com/)
- Unreal Engine 5.8.4
- Windows: [Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/) with the Unreal C++ toolchain, or [Rider](https://www.jetbrains.com/rider/download/) with the required compiler installed
- macOS: Xcode compatible with the installed engine, and optionally Rider. The project targets Windows and macOS.
  - [Setting up Visual Studio](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine)
  - [Setting up Rider](https://tomlooman.com/setup-unreal-engine-cpp-rider/)

Verify Git LFS is installed

```bash
git lfs version
```

If needed, initialize Git LFS

```bash
git lfs install
```

## Clone the Repository

Clone the repository

```bash
git clone https://github.com/ASGC-Game-Jam/asgc-gamejam-2026.git
cd asgc-gamejam-2026
```

The GitHub repository contains Git LFS pointers. The committed `.lfsconfig` points asset downloads and locking to the separate project Gitea server. Git LFS should automatically download the project assets
If it doesn't, run

```bash
git lfs pull
```

If Git prompts for Git LFS credentials

1. Log into [Gitea](https://asgc.freemyip.com/) using **Sign in with GitHub**
2. Go to **Settings → Account**
3. Set a local Gitea password
4. Retry using
   - **Username** Your Gitea username (typically the same as your GitHub username)
   - **Password** Your Gitea password

> **Note**
>
> We have not been able to consistently reproduce this issue, but some users have
> reported that Git LFS authentication fails until a local Gitea password has
> been configured

## Enable Git LFS Lock Verification

Enable lock verification for this repository

```bash
git config lfs.locksverify true
```

Verify it is enabled

```bash
git config --get lfs.locksverify
```

Expected output

```text
true
```

## Open the Project

Open [`ProjectAtlantis.uproject`](../ProjectAtlantis.uproject).

If Unreal prompts you to build the project files, select **Yes**

The first launch may take several minutes while Unreal generates project files,
compiles shaders, and prepares the project

## Connect Unreal revision control

On Windows, build `ProjectAtlantisEditor` in Development Editor / Win64 and confirm **Git LFS 2** is enabled in Plugins. Connect **Revision Control >
Git** to the existing repository, enable **Uses Git LFS 2 File Locking workflow**,
and set the owner name to your Gitea identity. Do not initialize a new repository.
GitHub credentials are used for the source repository; Gitea credentials are used for the LFS endpoint. Keep both local and out of commits, screenshots, and logs.
The plugin uses your installed Git LFS, with no bundled executable. Verify
`git lfs version` with the Git executable configured in Unreal and restart the
editor after installing or updating Git LFS.

Before editing, refresh asset status and **Check Out** the selected assets in the
Content Browser, then verify ownership. Auto-checkout is not enabled and new
files must be explicitly added with `git add`. Commit/push using Git to retain
locks through PR merge, or use asset-specific Check In with the patched plugin:
editor Check In and push now retain locks regardless of **Keep Files Checked Out**.
Release locks explicitly after merge; the plugin does not monitor PR status.

## Refresh IDE Projects After an Engine Upgrade

Rider and Visual Studio can retain generated build paths for the previous
engine even when `ProjectAtlantis.uproject` has the correct engine association.
After switching to Unreal 5.8, regenerate both project formats from the
repository root using the new engine:

```powershell
$UnrealBuild = 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat'
& $UnrealBuild -projectfiles "-project=$PWD\ProjectAtlantis.uproject" -game -engine -Rider
& $UnrealBuild -projectfiles "-project=$PWD\ProjectAtlantis.uproject" -game -engine -2022
```

Run the two generators separately. Reload the project in Rider, or close and
reopen `ProjectAtlantis.uproject` (native Unreal project) or `ProjectAtlantis.sln`
(MSBuild solution). Build **Development Editor / Win64**.

Errors saying `BuildSettingsVersion.V7` or `EngineIncludeOrderVersion.Unreal5_8`
do not exist indicate that the old engine's UnrealBuildTool is being invoked.
Check that `Intermediate/ProjectFiles/UECommon.props` points to `UE_5.8`.
Use the .NET SDK bundled with the matching engine installation.

## Verify Your Setup

Before making changes, verify that

- The project opens without errors
- The project compiles successfully
- You can launch the editor
- You can load the default map
- Git LFS assets downloaded successfully

If you plan to edit shared binary assets, verify the lock server is reachable

```bash
git lfs locks
```

If anything fails, ask for help before continuing

## Next Steps

Once your environment is working

- Read [CONTRIBUTING.md](../CONTRIBUTING.md)
- Pull the latest changes from `main`
- Create a feature branch
- Check Out shared binary assets in Unreal before editing (or use CLI locking without the plugin)
- Start building

## In Case You Enabled 2FA on Gitea

If you enabled 2FA on Gitea, plain username/password Git authentication stops
working. See [Gitea 2FA.md](./Tools%20and%20Testing/Gitea%202FA.md) for how to set up an access
token instead, for both Bash (WSL) and PowerShell.
