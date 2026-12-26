# Console updates

Use **Options → Updates**. Left and right change the saved channel immediately.
Confirm checks now. At the offer, confirm downloads the displayed build and
Back postpones until the next launch. Left or right opens channel settings.
The first installation of an updater-capable build is manual.

* **Stable** is the default and follows published releases. An empty channel
  reports “No build published” until its first build.
* **Preview** follows untagged builds published with the Console updates workflow.
* **Off** disables network checks. You can also write `off` to
  `update-channel.txt` in the application folder before starting.

The startup check runs in the background. Offline checks fail quietly.
Use the menu to see errors. Set the console clock correctly for HTTPS.
Checks send the game, channel and platform in a request to sourmelee.github.io.
They do not send saves, account tokens or game files. The updater compares
numeric versions first and the Actions run ID within a version. It refuses
downgrades. Normal packages built without a feed ID use zero.

## Installation

Keep power on and leave storage mounted through completion. Keep your own
save backup. The updater only delivers the program or installation package.
Use a full package if the fonts or data layout change.

* Switch, New 3DS / New 2DS and Wii U use the standard application folder.
  A verified download replaces the NRO, 3DSX or Wii U program. Exit normally
  and relaunch. The previous binary is beside it with `.bak` appended.
  If a power interruption leaves the program missing or the new build
  will not boot, rename the backup to the original name using a file manager.
  Discard an incomplete `.part` file.
* PS Vita saves the VPK in `updates/` under the application data directory.
  Exit and open the VPK in VitaShell.
* PS3 and PS4 save the PKG in `updates/` under the application's writable
  directory. Exit and use the package installer, transferring to USB if
  needed. Back up PS3 saves and game data before installing a PKG.
* Xbox 360 stages `updates/default.xex` on writable storage. Exit to the
  dashboard and use a file manager to back up and replace the old XEX.

## Maintainers

The Console updates workflow builds all seven targets, runs host contracts,
checks package formats, and publishes only per-device manifests and
SHA-256-addressed binaries through GitHub Pages. It never creates a tag.
Select **preview** on main to publish a new test build. **Initialize** is
only for the first deployment when no stable manifest exists. Leave it off
for all subsequent runs. Stable uses the latest published release tag on
main's history and checks the project version. Use the stable dispatch
if the release workflow hook did not run. Existing releases without updater
code cannot seed stable. The other channel is copied from Pages with size
and hash checks. Allow the Pages cache to update between publications.

To test separately, run `cmake -S console_update -B build/updater`,
`cmake --build build/updater --config Release`,
`ctest --test-dir build/updater -C Release --output-on-failure` and
`python -B console_update/test_publish.py`. Both repositories carry the
same standalone client and tests. Keep them synchronized.

The client uses the published GitHub Pages IPv4 endpoints, TLS hostname
and date checks, ISRG X1/X2 roots, bounded HTTP responses and an exact
SHA-256 check before replacement. Trust rests with GitHub Pages and the
repository deploy workflow. There is no separate signing key. If GitHub
changes its addresses or certificate chain an offline upgrade may be needed.
