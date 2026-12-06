# Building Mahj DS on GitHub (no installs needed)

GitHub is a website that stores your project and can run jobs on its own
computers. We use it to turn the project's source code into `MahjDS.nds`,
the file DraStic or a DS flashcart loads. You only need a web browser, and a
computer (not a phone) is easiest for the upload step. Total time the first
time: about 15 minutes.

## Part A — One-time setup

**1. Make a free GitHub account.** Go to https://github.com/signup and
follow the prompts. The free plan is enough.

**2. Create a private repository** (a project folder on GitHub).
1. Click the **+** in the top-right corner, then **New repository**.
2. Repository name: `mahj-ds`.
3. Choose **Private** or **Public**; either works for building.
4. Leave "Add a README file" **unchecked**.
5. Click **Create repository**.

**3. Upload the project files.**
1. On your computer, unzip the newest `MahjDS-vNN.zip`. Open its `MahjDS-vNN` folder.
   Inside you'll see `Makefile`, `README.md`, and folders such as `source`,
   `cards` and `tests`.
2. On your new (empty) repository page, click the link
   **uploading an existing file**.
3. Select **everything inside** that folder (not the folder
   itself) and drag it into the browser window.
   - **Mac users:** the folder `.github` starts with a dot, so Finder hides it.
     Press **Cmd + Shift + .** (period) in Finder to show hidden files, then
     select everything again so `.github` is included.
4. Wait until every file is listed, then scroll down and click
   **Commit changes**.

**4. Check that the build recipe arrived.** On the repository's main page you
should see a folder named `.github`. If you do, skip to Part B.
If it's missing, add it by hand:
1. Click **Add file → Create new file**.
2. In the name box type exactly `.github/workflows/build-nds.yml`
   (typing the `/` characters creates the folders).
3. Copy everything in the grey box at the bottom of this guide
   ("The build recipe") and paste it into the big text area.
4. Click **Commit changes** (twice if GitHub asks again).

## Part B — Build the ROM

1. Click the **Actions** tab at the top of your repository. If GitHub asks,
   click the green button to enable workflows.
2. On the left, click **Build Mahj DS ROM**.
3. On the right, click **Run workflow**, then the green **Run workflow**
   button. (Uploading files also starts a build automatically.)
4. Wait 3–5 minutes. A yellow circle means running, a green check means
   success and a red X means it failed (see Part D).
5. Click the finished run. Scroll down to **Artifacts** and click
   **MahjDS-v29-ROM** (the version changes each release; it comes from the
   `VERSION` file). Your browser downloads a zip containing `MahjDS-v29.nds`
   (DS-only: use this one in DraStic, RetroArch and on a DS / DS Lite),
   `MahjDS-v29-DSi.nds` (for DSi / 3DS) and `FIRST_ROM_TEST.md`.

## Part C — Play it in DraStic (Android)

1. Unzip the download and copy `MahjDS-v29.nds` (or newer) to your phone: by USB cable,
   Google Drive, or emailing it to yourself. Any folder works; a folder
   named `DS ROMs` keeps things tidy.
2. Open DraStic, choose **Load new game**, browse to that folder and pick
   `MahjDS-v29.nds`.
3. Work through `FIRST_ROM_TEST.md` and tell me what you see.

In RetroArch, load `MahjDS-v29.nds` with the melonDS DS core; it starts in DS
mode, so no DSi files are needed. On a computer, standalone melonDS (version
1.0 or newer) works well. If you ever see two
white screens there, open Config > Emu settings > CPU and turn off the JIT
recompiler.

For a real DS / DS Lite later: copy `MahjDS-v29.nds` to a flashcart's SD card
(R4-style cards), or on a DSi / 3DS use TWiLight Menu++.

## Part D — If the build fails (red X)

This is normal for the very first build: the code has never been through
the real DS compiler before.
1. Click the failed run, then the job with the red X
   (for example **2 - Build the .nds ROM**).
2. Click the step with the red X to open its log.
3. Copy the last 40–60 lines of the log (or take screenshots) and paste them
   into our chat. I'll send back fixed files.

To try again after uploading fixes: Actions → the newest run starts by
itself. To repeat a run without changes: open it and click **Re-run jobs**.

## Part E — Updating to a new version later

When I send a new version, I'll list exactly which files changed. Upload
them with **Add file → Upload files**, dragging them into the matching
folder; files with the same name are replaced. Click **Commit changes** and
the build starts automatically. If a file needs deleting, open it on GitHub,
click the **…** menu, choose **Delete file**, then commit.

## The build recipe

This is the exact contents of `.github/workflows/build-nds.yml`, for
Part A step 4:

```yaml
# Builds the Mahj DS ROM on GitHub's servers. Nothing needs to be installed
# on your own computer. Start it from the "Actions" tab ("Run workflow"),
# or it runs by itself every time files are uploaded to the main branch.
name: Build Mahj DS ROM

on:
  workflow_dispatch:
  push:
    branches: [main, master]

permissions:
  contents: read

env:
  # Official BlocksDS Docker image (Nintendo DS SDK, https://blocksds.skylyrac.net).
  BLOCKSDS_IMAGE: skylyrac/blocksds:slim-latest

jobs:
  tests:
    name: 1 - Rules and card tests
    runs-on: ubuntu-latest
    steps:
      - name: Get the project files
        uses: actions/checkout@v6
      - name: Run the rules, card and simulation tests
        run: sh tests/run_host_tests.sh
      - name: Memory-safety check (AddressSanitizer + UBSan)
        run: sh tests/run_sanitizers.sh

  rom:
    name: 2 - Build the .nds ROM
    runs-on: ubuntu-latest
    needs: tests
    steps:
      - name: Get the project files
        uses: actions/checkout@v6
      - name: Compile with BlocksDS
        run: |
          docker run --rm -v "$GITHUB_WORKSPACE:/work" -w /work "$BLOCKSDS_IMAGE" \
            sh -c 'make clean; make && make ds-only'
      - name: Check that both ROMs were produced
        run: |
          ls -l *.nds
          test -s MahjDS.nds
          test -s MahjDS-ds.nds
      - name: Check the ROM headers (DS-only vs DSi-enhanced)
        run: python3 tests/check_rom_header.py MahjDS-ds.nds MahjDS.nds
      - name: Read the version (VERSION file)
        run: echo "MAHJDS_VERSION=$(tr -d ' \r\n' < VERSION)" >> "$GITHUB_ENV"
      - name: Gather the files to download
        run: |
          mkdir -p MahjDS-download
          # Main ROM: DS-only (DraStic, RetroArch, DS / DS Lite flashcarts)
          cp MahjDS-ds.nds "MahjDS-download/MahjDS-$MAHJDS_VERSION.nds"
          # DSi / 3DS (DSi-enhanced hybrid)
          cp MahjDS.nds "MahjDS-download/MahjDS-$MAHJDS_VERSION-DSi.nds"
          cp FIRST_ROM_TEST.md MahjDS-download/
          ls -l MahjDS-download
      - name: Upload the ROM (appears under "Artifacts" on the run page)
        uses: actions/upload-artifact@v6
        with:
          name: MahjDS-${{ env.MAHJDS_VERSION }}-ROM
          path: MahjDS-download/
          if-no-files-found: error
          retention-days: 30
```
