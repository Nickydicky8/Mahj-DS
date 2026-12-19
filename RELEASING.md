# Publishing a version as a GitHub Release (for other people to download)

A **Release** is a page on GitHub with a version name and downloadable files.
Unlike the files in the *Actions* tab, anyone can open it, and it does not
expire. Do this after the build for the version has turned green.

## 1. Get the ROM files from the build

1. Open https://github.com/Nickydicky8/Mahj-DS and click **Actions**.
2. Click the newest run (its name is the commit message you typed; it needs a
   green tick).
3. Scroll to **Artifacts** at the bottom and click **MahjDS-v30-ROM**. A zip
   downloads (you must be logged in to GitHub to do this).
4. Unzip it. Inside are `MahjDS-v30.nds` (DS, DS Lite, DraStic, melonDS) and
   `MahjDS-v30-DSi.nds` (DSi / 3DS).

## 2. Create the release

1. On the repository's main page, click **Releases** (right-hand column) —
   or go to https://github.com/Nickydicky8/Mahj-DS/releases — then click
   **Draft a new release** (or **Create a new release**).
2. Click **Choose a tag**, type `v30`, then click **Create new tag: v30 on
   publish**. Leave the target branch as `main`.
3. **Release title**: `Mahj DS v30`.
4. **Description**: paste a short summary, for example the first lines of the
   v30 entry in `CHANGELOG.md`, and say which file to use:
   - `MahjDS-v30.nds` for DS / DS Lite / emulators (DraStic, melonDS)
   - `MahjDS-v30-DSi.nds` for DSi / 3DS
5. Drag `MahjDS-v30.nds` and `MahjDS-v30-DSi.nds` into the box that says
   **Attach binaries by dropping them here**, and wait for both to finish
   uploading (a green bar / file names appear).
6. Tick **Set as the latest release**. (Tick **Set as a pre-release** instead
   if it is still being tested.)
7. Click **Publish release**.

The page now has a permanent link, https://github.com/Nickydicky8/Mahj-DS/releases/tag/v30,
that you can share. GitHub also adds "Source code" zips automatically.

## 3. For the next version

Repeat with the new number (`v31`). Never delete an old release unless you
want its download link to stop working.

## Notes

- The release uses the exact files the build made, so the version shown in the
  game matches the release name.
- Think about what you share publicly. The hands in the game (card_patterns.h,
  card_catalog.c and the card text) come from the National Mah Jongg League's
  annual card, and that card is protected by copyright (the game's rules are
  not, the card's list of hands is). Other apps that use it either have the
  League's agreement or ask players to own the card. This is not legal advice
  (I'm not a lawyer): before a public download, consider asking the League, or
  keep the release private and send friends the artifact zip instead.
- Optional later: the workflow can publish a release by itself whenever you
  push a tag. Ask for it if you want that; it needs a small change to the
  hidden `.github/workflows/build-nds.yml` file.
