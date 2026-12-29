# Preferences

**Settings > Preferences…** (Alt+P) opens a dialog with nine tabs (seven in a build without the debugger).

![The Preferences dialog, Startup tab](../img/preferences-startup.png)

**Startup** holds what the emulator should look like when it launches:

| Setting | Choices | Notes |
|---|---|---|
| Machine type | 48K, 128K, +3, Pentagon, Next | See [5.1](../05-running-programs/01-choosing-a-machine.md) |
| Board | Issue 2 (KS1), Issue 4 (KS2), Issue 5 (KS3, default) | The emulated Next board; `--board` for one run. See [5.1](../05-running-programs/01-choosing-a-machine.md#the-board) |
| CPU speed | 3.5, 7, 14, 28 MHz | The emulated Next's own clock |
| Emulator speed | 10%–1000% | How fast the emulator runs against real time |
| When the host is too slow | Smooth sound / Smooth picture | Which of the two to sacrifice when one emulated frame costs more than its real-time budget; inert on a host with headroom |
| Fast boot | Off, 1–60 s (default 15 s) | Run the first seconds of a plain Next start at full speed with the sound off; any key returns to normal speed. Not used when a program is loaded at start. Takes effect on next launch only; see [3.4](../03-first-run/04-the-first-boot.md) |
| Hide the screen during fast boot | on / off (default off) | The window stays black until fast boot ends, so the first picture is the screen it ends on; any key shows it at once. Takes effect on next launch only |
| Language | Automatic (system language), English, Magyar | The language of the menus, dialogs and the debugger; Automatic follows the system's display language. Takes effect on next launch only (`startup.language`) |
| Window scale | 1x, 1.5x, 2x, 3x | 640×512, 960×768, 1280×1024 or 1920×1536 pixels; see [5.3](../05-running-programs/03-display.md) |
| Instant boot into NextZXOS | on / off (default off) | Start from a recording of the firmware boot and skip the firmware, its splash and its menu; NextZXOS and its `autoexec.bas` still run. The first start (and one after the firmware's files change) takes about two seconds longer to record it. Not used when a program is loaded at start. Takes effect on next launch only; see [3.4](../03-first-run/04-the-first-boot.md) |
| CRT effect | Off / Scanlines / Soft scanlines / TV / PC monitor | A pop-up; one choice, see [5.3](../05-running-programs/03-display.md). Soft scanlines, TV and PC monitor are drawn by the GPU and are absent from builds without GPU support |
| Full border | on / off (default off) | Show the whole HDMI picture, border included; see [5.3](../05-running-programs/03-display.md). Applies at once; `--full-border` for one run |
| Fullscreen fills the screen | on / off (default off) | Fullscreen scales to fill one axis instead of the largest whole-number scale; see [5.3](../05-running-programs/03-display.md) |
| Start muted | on / off | Takes effect on next launch only |
| Tape fast-load by default | on / off | See [5.5](../05-running-programs/05-recording-and-playback.md) |
| Tape: automatic play/stop | on / off | The deck stops between blocks while no program listens; see [5.5](../05-running-programs/05-recording-and-playback.md) |
| +3 floppy interface | on / off (default off) | KS3 (issue 5) board only; `--floppy` for one run. With **+3** jnext turns it on at power-on (NextREG `0x81` = `0x08`, `0x80` = `0x88`). Changing it restarts the machine; see [5.14](../05-running-programs/14-floppy-disks.md) |
| Disk in drive A, Disk in drive B | DSK file or none, write protect | Inserted when the machine starts; `--disk-a`, `--disk-b` for one run |
| Write changed disks when JNEXT closes | on / off (default off) | `--disk-save` for one run |
| Reload the last file when it changes on disk | on / off (default off) | Reloads the newest File > Recent Files entry when its file changes, as Reload Last File does; see [5](../05-running-programs/index.md). `--set startup.reload_on_change=true\|false` gives it for one run |

**The floppy interface on a +3.** With the interface attached and machine **+3**,
JNEXT sets NextREG `0x81` = `0x08` and `0x80` = `0x88` itself at power-on. On a
real KS3 board you set them by hand, typed in +3 BASIC, and then press Reset:

```
OUT 9275,129: OUT 9531,8: OUT 9275,128: OUT 9531,8
```

It needs the attached interface; see
[5.14](../05-running-programs/14-floppy-disks.md).

**Input** picks what drives each of the Next's two joystick connectors — the
first free USB gamepad, a particular connected gamepad by name, the host cursor
keys with Space as fire, or nothing. Only one connector can use the cursor keys
and one gamepad can drive only one connector; the dialog enforces both for
you. Details in [5.2](../05-running-programs/02-input.md).
**Gamepad mappings file** names a file of SDL controller mappings that corrects a
pad whose buttons or directions come out wrong; it applies at once.
It also holds **Release captured mouse with**: Ctrl+Alt (the default), a middle click or Esc.
The chosen click or key is not passed to the program while the mouse is captured;
`--mouse-release` overrides it for one run.
**Host keyboard layout** (Automatic, On, Off; `input.windows_layout`) makes each key
type the character it types in the host's keyboard layout, for example Hungarian,
instead of the US key in its place: Shift+2 types `"`, AltGr+V types `@`, and the
extended-mode symbols `[ ] { } \ | ~ ©` are typed as a short key sequence. Automatic
turns it on with the Hungarian interface. While it is on, AltGr + a key types its
character rather than firing an Alt shortcut (the Alt+letter shortcuts and menus use the
left Alt), only the left Alt releases a captured mouse with Ctrl+Alt, and Shift+Ctrl
(Caps Shift + Symbol Shift, extended mode) counts once however long it is held, where
the machine would repeat it.
**Left Alt + digit types Caps Shift + digit** (`input.alt_digit_caps_shift`, on by
default) gives EDIT, CAPS LOCK, TRUE/INV VIDEO, the cursor keys, GRAPH and DELETE on a
keyboard whose Shift + digit types other characters; while a debugger script is loaded,
Alt+1..8 stay its keys. Both take effect at once.

**Audio** has -24 dB to +24 dB sliders for the final master output and for the
beeper, each of the three TurboSound AY chips, and the DAC family. Every slider
is centred on the 0 dB default, which leaves that source unchanged. Subsystem
gains are applied before the master. Every control of this tab except
**Oversampled sound** and **Sound buffer** is heard at once, while you move it, also in a WAV or video
recording; OK or **Apply** keeps it, **Cancel** (or closing the window) gives back
the sound of the last Apply. Large positive boosts can clip.
**Oversampled sound (4x)** (`audio.oversample`, off by default) mixes at
176.4 kHz and filters down to 44.1 kHz, which gives clearer high notes, above all
from the DACs, for a few per cent more CPU. It takes effect with OK or **Apply**.
**Sound buffer** (`audio.buffer`, **Small** by default) is how much sound is kept
ready. When the program stops for a moment, for example while a dialog opens or
the system's file chooser is busy, the sound goes on from it: **Medium** lasts
about 0.2 s and **Large** about 0.4 s. The machine then runs at up to double speed
until it has caught up. The price is that everything is heard that much later,
which shows in games; for listening to music it does not matter. It takes effect
with OK or **Apply**.

**AY channels** overrides how the three AY chips are heard. **AY stereo**
(`audio.ay_stereo`) chooses ABC or ACB for all of them instead of what the
program set, as the machine's one switch does; **As the machine** is the
default. A **Mono** box (`audio.ay0_mono` to `audio.ay2_mono`) puts that chip in
mono; a chip the program put in mono stays mono without it. **Machine now** shows
what the running program has set for each chip (and *silent* for one that is not
in the mix), **As heard** the same with your settings applied.

**DAC channels** gives each of the four Soundrive DAC channels a **Solo** box
(`audio.dac_a_solo` and so on): while any box is ticked, only the ticked channels
are heard; with none ticked, all are. The solo is for listening and is not saved.
Each channel also has its own **Gain** (`audio.dac_a_gain_db` and so on,
on top of the DAC slider) and its own place, the **Pan** slider from left to right
(`audio.dac_a_pan` and so on, -100 to 100). The share is linear: the centre gives
half of the channel to each side. **Layout** sets the four places at once (as the
machine, left-centre-right, mono) and shows *Custom* for any other; the default is
the machine's own, A and B left, C and D right.

Both groups change only what you hear and what a recording of it holds: programs,
snapshots and the debugger's scopes and stems see the machine as it is.

**Network** holds the emulated ESP-01 WiFi module: an **Enable** checkbox and
an **Allowed hosts** box, one host name per line — a comma separates entries
too, so a line copied out of the config file works. This is the permanent form of
`--esp` and `--esp-allow`, for when you run NXtel or nextsync often enough to
tire of typing them. An empty host list places no restriction on the name the
program may ask for; listing hosts narrows it, matching exactly and ignoring
case. The list is greyed out while the module is off, since on its own it
restricts nothing. Loopback, link-local and cloud-metadata addresses are
refused whatever you put here, and your own LAN stays reachable.

Turning the ESP on here does not put a running program on the network — see
below — and while it *is* running with the ESP on, the status bar always
carries an ESP cell, so it can never be on invisibly.

**NextPi** starts NextPi under QEMU when JNEXT starts the ZX Next, and holds its directory, the release downloaded on first use, the QEMU program, where the Pi's sound goes and extra QEMU arguments; see [5.10](../05-running-programs/10-the-raspberry-pi-serial-link.md).

**Paths** remembers directories and card images so the file dialogs open somewhere
useful: the last directory you loaded a program from, a default SD-card image, an
optional **Second SD card image** (the D: card, see [3.3](../03-first-run/03-using-your-own-image.md#a-second-sd-card-d)),
and where screenshots go. It also holds the two settings **File > Quick
Screenshot** needs, since that capture never asks: the directory it writes to
(blank means `~/.jnext/screenshots`) and whether it writes PNG or SCR. Those
two are a deliberate choice rather than a memory of the last dialog, so the
quick capture always lands in the same place. It also sets how many Quick Save snapshots to keep
(**Unlimited** at 0); `--quick-snapshot-keep` overrides it. In a build with the
debugger it also holds the **Source search path**: the directories, one per line,
where the Source tab looks for the files a source map names when they are not
beside the map ([where the Source tab finds the files](../06-debugger/source-debugger/05-loading-a-source-map.md#where-the-source-tab-finds-the-files));
a list given with `--source-dir` or `--set paths.source_dirs` replaces it for that run (the
file is not changed).

![The Preferences dialog, User Interface tab](../img/preferences-user-interface.png)

**User Interface** lists each setting by name on the left, with its control on the right. **SD card file manager style** is a pair of radio buttons: **Dual pane** (the card beside a folder of your computer, the default) or **Single pane** (the card alone, with drag and drop to and from your file browser); see [5.13](../05-running-programs/13-the-sd-card-file-manager.md#two-styles). **Apply** changes a window that is already open; `--set sdcard_manager.style=dual|single` gives it for one run (the file is not changed). The tab also holds a check box for **Check for new versions at start-up**, off by default in the Hungarian build (see [New versions](#new-versions)); `--set startup.check_for_updates=true|false` gives it for one run. In a build with the debugger the tab also holds a check box for **Sticky debugger window**, on by default: the debugger window follows the
emulator window as you move or resize it. Untick it and the debugger window stays where you put it. It
is the same setting as the debugger's **Window ▸ Attach to Emulator Window**, takes effect at once and is
remembered between sessions. `--set debugger.attached=true|false` gives it for one run (the file is not
changed). It has no effect on Wayland.

**Debugger** holds **Source tab colours**: the colour scheme of the Source tab's text, background and
current-line bar ([the Source tab](../06-debugger/panels/15-source.md)), either **Auto (follow the application)**
(the default), **Light**, **Dark** or **Borland C++ 3.1**. `--set source.colour_scheme=auto|light|dark|borland`
gives it for one run (the file is not changed). The tab is only present in a build with the debugger
compiled in.

The same tab has a **Remote target** group: the **Host**, **Port**, **Connect timeout** and **Reply timeout** of
another JNEXT whose debugger the window connects to (the **Port** is that JNEXT's `--dzrp-port`; the
timeouts are in milliseconds), and the **Program** whose source map and symbols are loaded for it (empty: none). A host that is not a valid name or address is refused when you press OK or
Apply. The values are read at the next connect; they change nothing in a session that is already open.
`--remote-target tcp:HOST:PORT` and `--set remote.host`, `remote.port`, `remote.connect_timeout_ms`,
`remote.response_timeout_ms`, `remote.program` give them for one run (the file is not changed).

**Debugger Keys** rebinds the debugger's own keys — see
[6.3.9](../06-debugger/functions/09-changing-the-keys.md). The tab is only
present in a build with the debugger compiled in.

## New versions

When it is on, each time the window opens, JNEXT asks GitHub whether a newer release exists.
It does this in the background, so nothing waits for it. The request is one
HTTPS fetch of GitHub's public release information, and it carries nothing about
you beyond what any web request carries: your network address and the name of
the program. If the newest release is newer than the one you are running, a
small window says so and offers **Open Releases Page**, which opens the page
where every JNEXT package is published. If you are offline, or anything goes
wrong, JNEXT says nothing: the log says why, in a line starting `update check:`.

The check is made by the Qt window only; the SDL-only build, `--headless` and
the web page never make it. To turn it off, untick **Check for new versions at
start-up** in **Settings ▸ Preferences ▸ User Interface** (it takes effect at the next
start), or use `--set startup.check_for_updates=false` for one run.

The Hungarian build (hungarian-ui) leaves it off by default: the releases it
would announce are the original, English ones. Tick the box, or use
`--set startup.check_for_updates=true`, to have it anyway.

## The same settings from the command line

Every setting in this dialog can be given for one run with `--set
section.key=value`, using the keys of [the configuration
file](02-the-configuration-file.md); `--cpu-speed`, `--scale` and `--crt` are
the shorter forms of the Startup tab's CPU speed, Window scale and CRT effect.
The dialog always shows the *saved* values, never the command line's, and
nothing from the command line is saved. How the two combine is in
[what wins](03-what-wins-the-command-line.md).

## Apply, OK and Cancel

**Apply** is greyed until you change something, and again once the change is
applied: while it is active, the dialog shows something that is not in effect yet.

**Apply** pushes the settings to the *running* machine — change the window
scale or a joystick source and it happens immediately, with nothing lost.
**OK** does the same and closes the dialog; **Cancel** discards.

The **CPU speed** is applied to the running machine only when you change that
field. An OK that left it alone does not touch the speed the running program (or
the **CPU Speed** menu) has set: a NextZXOS session running at 28 MHz keeps
running at 28 MHz.

Three settings cannot work that way, and each says so:

- **Machine type** and **Board** are a power cycle. If you change either, JNEXT asks whether to
  restart now and warns that anything running will be lost. Answer **No** and
  the machine keeps running — your choice is still saved and takes effect the
  next time JNEXT starts. Every *other* setting in the dialog applies either
  way, so declining the restart never throws away the change you actually came
  to make.
- **Start muted** only takes effect at launch, because the audio device is
  opened once when JNEXT starts.
- **The ESP-01 settings** on the Network tab take effect at the next machine
  start. The module is created when a machine boots and is deliberately kept
  across a soft reset — a reset the real hardware never even sees should not
  drop a live connection — so there is nothing to switch on the machine already
  running. A hard reset (**F1**, or **Machine > Power Reset**) is enough; you do not
  have to quit JNEXT.

> The **Machine > Machine Type** menu behaves differently on purpose: it
> restarts straight away without asking. Picking "48K" from a menu called
> Machine *is* an explicit request to become a 48K; the same field buried on a
> Preferences tab is not.
