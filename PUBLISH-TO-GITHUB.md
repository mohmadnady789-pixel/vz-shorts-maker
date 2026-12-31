# Publish this local repository to GitHub

The project has been initialized locally with these branches:

- `main` — initial protected/release-only base
- `develop` — integration branch
- `feature/m0-core-cli` — current M0 implementation branch, including the No Music audio-policy amendment

No remote URL is configured and no GitHub repository has been created by this build session. The **Git repository ZIP** preserves the `.git` directory and all branches. The **source ZIP** is only a clean source snapshot. The Git bundle is also available for Git-native transfer.

## Option A — GitHub CLI (recommended)

Extract `vz-shorts-maker-repo.zip`, open PowerShell in the extracted `vz-shorts-maker` folder, and run:

```powershell
gh auth login
gh repo create vz-shorts-maker --private --source . --remote origin
git push -u origin main develop feature/m0-core-cli
```

## Option B — GitHub website

1. Create a new **private, empty** repository named `vz-shorts-maker` under `mohmadnady789-pixel`.
2. Do not initialize it with a README, license, or `.gitignore` because this local repository already has its own initial commit.
3. From the extracted Git repository ZIP folder, run:

```powershell
git remote add origin https://github.com/mohmadnady789-pixel/vz-shorts-maker.git
git push -u origin main develop feature/m0-core-cli
```

## Restore from the Git bundle instead

If you downloaded `vz-shorts-maker.bundle`, restore it with:

```powershell
git clone .\vz-shorts-maker.bundle vz-shorts-maker
git branch main refs/remotes/origin/main
git branch develop refs/remotes/origin/develop
git remote remove origin
cd vz-shorts-maker
```

Then follow Option A or B. (The bundle clone initially names the local bundle file as `origin`; remove that local remote before adding the GitHub remote.)

After push, open a pull request from `feature/m0-core-cli` into `develop`. The branch now includes the owner-approved No Music policy, StylePack audio schema migration, procedural-SFX-only M0 renderer, and MP4 audio-policy CI test. Do not merge it until the CI workflows pass and the architecture/M0 acceptance review is complete. Protect `main` and require pull requests/checks in GitHub repository settings.
