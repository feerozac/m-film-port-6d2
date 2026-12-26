<div align="center">

<img src="docs/images/mfilm.png" width="112" alt="M-Film">

# M-Film

**Your Canon, shot like film.**

A film camera's interface for Canon cameras that run Magic Lantern.<br>
Load a roll from a shelf of 89 film stocks, shoot without looking at the screen, then develop the roll: in the camera, or on your computer with **Darkrooms**.<br>
The camera side is free and open, for everyone.

[![Download](https://img.shields.io/badge/Download%20for%206D%20Mark%20II-eca834?style=for-the-badge)](dist/mfilm-6d2-111-0.3.0_BETA.zip)
[![Buy the developer a coffee](https://img.shields.io/badge/Buy%20the%20developer%20a%20coffee-ffdd00?style=for-the-badge&logo=buymeacoffee&logoColor=black)](https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02)

[![License GPL-2.0](https://img.shields.io/badge/license-GPL--2.0-3b352f)](LICENSE)
[![Cameras](https://img.shields.io/badge/cameras-14%20work%20%C2%B7%202%20with%20a%20problem%20%C2%B7%203%20in%20testing-3b352f)](#cameras)
[![Films](https://img.shields.io/badge/films-89-3b352f)](FILMS.md)

[![Instagram](https://img.shields.io/badge/Instagram-%40mfilm.official-3b352f?logo=instagram&logoColor=white)](https://www.instagram.com/mfilm.official/)
[![Threads](https://img.shields.io/badge/Threads-%40mfilm.official-3b352f?logo=threads&logoColor=white)](https://www.threads.com/@mfilm.official)
[![X](https://img.shields.io/badge/X-%40mfilm__official-3b352f?logo=x&logoColor=white)](https://x.com/mfilm_official)

**English** · [ภาษาไทย](README.th.md) · [Films](#89-films) · [Cameras](#cameras) · [Darkrooms](#develop-on-your-computer-darkrooms) · [FAQ](#faq) · [Take it further](PORTING.md)

<br>

<img src="ml-dev/filmos/preview/shelf.gif" alt="The film shelf in the camera" width="720">

</div>

> **This fork: M-Film on the Canon EOS 6D Mark II.** This repository is
> [M-Film](https://github.com/HNGSeries/mfilm-canon-film-simulation) 0.3.0 with a port to the
> 6D Mark II (Canon firmware 1.1.1), M-Film's first DIGIC 7 camera. The port draws through the
> camera's compositor instead of the hardware palette the DIGIC 4/5 bodies have, keeps the
> camera's own ISO, white balance and picture style when a roll loads (the look comes at
> development, as on the 1300D), and adds the 6D Mark II's sensor to the darkroom.
>
> The fork also adds **push processing** (*Settings → Push process*, every camera): the darkroom
> develops rolls pushed +1 or +2 stops, for film shot above box speed — contrast and grain rise,
> as a lab's longer development gives, and a slide comes up a stop a push besides.
>
> And it adds **Fuji X Weekly recipes** as film stocks on the shelf: five of
> [fujixweekly.com](https://fujixweekly.com/)'s most loved recipes (Kodachrome 64, Pacific Blues,
> Vintage Kodachrome, Reggie's Portra, Fujicolor Superia 800) and the Fujifilm simulations they
> start from (Classic Chrome, Classic Negative, Eterna), translated "in the style of" into the
> darkroom's film model. To add more, copy an entry in
> [`ml-dev/films/fujirecipes.py`](ml-dev/films/fujirecipes.py) — it takes a recipe page's own
> settings (simulation, white balance shift, highlight/shadow tone, colour, grain, exposure) —
> give it a description and label in `ml-dev/filmos/tools/catalog.py`, and rebuild. Each has a
> canister of its own on the shelf ([how they are drawn](ml-dev/filmos/cans/README.md)).
>
> For night street photography the fork ships the **Night Series**, two of M-Film's own
> stocks at EI 3200 with bold grain: **Nocturne 3200**, a tungsten colour negative that
> renders streetlamps and neon true, lifts the shadows murky and a touch blue, and blooms
> round the lamps, and **Nighthawk 3200**, a red-forward panchromatic B&W that brings
> lamplit faces up bright against ink-black streets.
>
> **Developing on the computer:** the `darkroom/` folder holds the M-Film Darkroom, a small
> desktop app that develops your rolls from the SD card through the *same* C darkroom the
> camera runs, under a second a frame instead of ~35 s, and no battery spent. One difference
> for now: for the 73 films whose colour comes from Pat David's or spektrafilm's tables, the app
> uses a table mixed from M-Film's own look of the film instead, so their colour is not the
> camera's (Portra 400 is visibly lighter and warmer). The other 16 films match. It reads the
> rolls the camera logged (`DCIM/*/ROLL_nnn.TXT`), lets you pick a push per roll (defaulting to the camera's own setting), and writes the JPEGs with each frame's
> film, time and aperture in the EXIF to `~/Pictures/M-Film/`. The card is never written:
> the camera still sees the roll as undeveloped, so you can develop in camera too.
>
> To run it: clone this repository, then `./darkroom/darkroom.sh` (it needs Python 3 and a
> C compiler once — on macOS, `xcode-select --install`). It builds the engine and opens the
> app in your browser at `127.0.0.1:8977`; everything stays on your computer.
>
> If the camera ever shows **"Crash detected — log file saved"**, the roll and its prints are
> safe: restart the camera and develop again, and the prints already made are skipped. A watch
> task writes what the film OS was doing at that moment to `ML/FILMROLL.LOG` (debug log on or
> off); send that file and the card root's `CRASH*.LOG` files with any report.
>
> A built zip is in [`dist/mfilm-6d2-111-0.3.0_BETA.zip`](dist/mfilm-6d2-111-0.3.0_BETA.zip)
> (`dist/SHA256SUMS` has its checksum), or build it yourself with a checkout of
> [magiclantern_simplified](https://github.com/reticulatedpines/magiclantern_simplified) at
> commit `ed3e7c0` (the Midsummer 2025 release, which added 6D2 1.1.1 support):
>
> ```bash
> ML_SRC=/path/to/magiclantern_simplified ml-dev/build_fork.sh 6D2.111
> # card files in ml-dev/out/fork-6D2.111/ — zip them or copy them to the card
> ```
>
> **How far it has got.** It runs on a real 6D Mark II, far enough to load a roll and develop it in
> the camera. The known problem: while a roll developed, Canon's own firmware stopped three times
> (`ASSERT 0` at `TimeCode/TimeCodeMaster.c:467`, December 2026). The darkroom now rests 150 ms of
> every two seconds and the watch task logs what it was doing; nobody has confirmed yet that this
> ends the crashes. Which screens and buttons have been gone through isn't written down either:
> [TESTING.md](TESTING.md#canon-eos-6d-mark-ii) says how to install it and what to report.
>
> The [releases of M-Film itself](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases/latest)
> have the card files for the other cameras, without what this fork adds.

---

## A film camera, inside your camera

M-Film replaces the camera's menus with a film camera drawn from scratch, with Magic Lantern running
underneath. There is no picture on the screen after each shot and no going back through them: you shoot
the roll, then develop it and see what you got.

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/shelf.png" alt="The film shelf"></td>
<td width="50%"><img src="ml-dev/filmos/preview/roll.png" alt="The roll"></td>
</tr>
<tr>
<td><b>Load a roll.</b> A shelf of canisters that turn to face you. Pick one and the leader comes out of it.</td>
<td><b>Count your frames.</b> A film camera's frame counter, from S to the last frame of the roll.</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/hud.png" alt="Viewfinder HUD"></td>
<td><img src="ml-dev/filmos/preview/developing.png" alt="Developing in the camera"></td>
</tr>
<tr>
<td><b>Shoot.</b> An SLR viewfinder over LiveView: red seven-segment shutter speed, aperture and frame count, and the light meter's needle, on one bar under the picture. Or one of three quieter ones.</td>
<td><b>Develop in the camera.</b> The darkroom develops the finished roll frame by frame, into JPEG folders on the card, at the size you choose.</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/prints-sheet.png" alt="Contact sheet"></td>
<td><img src="ml-dev/filmos/preview/home.png" alt="Home"></td>
</tr>
<tr>
<td><b>See the prints.</b> A contact sheet of the roll, each print full screen, and closer with the wheel.</td>
<td><b>Home</b> instead of the camera's menu: the roll you have loaded and everything else.</td>
</tr>
</table>

Every RAW is kept, so nothing is lost: you can develop the same roll again with another film later.

**Focusing a manual lens.** Loading a roll sets the camera to the film's ISO, and LiveView shows the exposure
the frame will get: with a slow film, or an adapted lens stopped down, it can be too dark to focus. Turn off
*Settings → Exposure simulation* and LiveView stays bright enough to focus, whatever the exposure.
(Not on the 600D, 1100D and 1300D: Magic Lantern can't set it there.)

### New in 0.3

**0.3.0** is Film OS 2: a faster shelf and darkroom, the film OS in 25 languages (*Settings → Language*), and
on the EOS M, M-Film Core, which starts straight into M-Film with no Magic Lantern menu
([what's new](CHANGELOG.md#030)).

### New in 0.2

**0.2.8** makes the film shelf faster: a new shelf and a roll's loading start sooner, and a camera that can't
keep up spins the shelf with simpler canisters, sharp again the moment it stops. A develop the battery cut off is
picked up again, and SET goes round past f/22 on a manual lens ([what's new](CHANGELOG.md#028)).

**0.2.7** develops a roll again with the settings as they are now, locks the ISO to the film if you like, and
stamps the date in white on black and white film ([what's new](CHANGELOG.md#027)).

**0.2.6** brings the spektrafilm look: nine film stocks at spektrafilm's own exposure, eleven more from it (79 on
the shelf, with Vision3 and Verita cine film), a faint glow round highlights on every film, FAVORITES on the shelf, and each canister in its
film's own label ([what's new](CHANGELOG.md#026)).

**0.2.5** draws the grain as Darkrooms does, each film stock in its own clumps, so prints won't match the ones
0.2.4 developed. A damaged RAW stops the darkroom with a reason instead of hanging it, the EOS M2 and the 1200D
come in for testers, and a zip is named for its camera, firmware and version
([what's new](CHANGELOG.md#025)).

**0.2.4** gives nine film stocks their colour from [spektrafilm](docs/spektrafilm.md), which builds each film
from its maker's data: Portra 160, 400 and 800, Ektar 100, Gold 200, Kodachrome 64, Pro 400H, Velvia 100 and
Provia 100F. Portra 400 and Pro 400H have finer grain, and the 1300D no longer freezes at power on
([what's new](CHANGELOG.md#024)).

**0.2.3** is about colour, on every camera. A roll comes out the same colour in the camera and in
**Darkrooms**: the two develop the same way and read the same colour tables. Blown highlights are no longer
pink, and every colour film changes, so pictures won't match the ones 0.2.1 developed. The four cinema print
films left the shelf: if one is loaded, rewind it before you update.

**Copy the whole `ML` folder of the zip to the card**, not only `autoexec.bin`: the films' colour tables are
files in `ML/DARKROOM` now, and without them the darkroom stops with "no colour table".

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/develop-size.png" alt="Choosing the print size before developing"></td>
<td width="50%"><img src="ml-dev/filmos/preview/prints-zoom.png" alt="Zoomed into a print"></td>
</tr>
<tr>
<td><b>Bigger prints.</b> Small, Medium or Large, asked before the darkroom starts: up to 2592 × 1728 from an 18 MP camera.</td>
<td><b>Zoom.</b> In the prints, turn the wheel to go into a frame and the arrows to move about.</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/hud-rangefinder.png" alt="The rangefinder viewfinder"></td>
<td><img src="ml-dev/filmos/preview/home.png" alt="Home"></td>
</tr>
<tr>
<td><b>Four viewfinders.</b> Classic (the SLR's), Minimal, Rangefinder and Clean: <i>Settings → Viewfinder</i>.</td>
<td><b>A shorter Home.</b> What to do next on top, then Darkroom and Settings. The battery is on every page.</td>
</tr>
</table>

Also in 0.2: a date stamp, the camera's own white balance, a shelf of the films you loaded last, Settings on
one page, and the film OS as a module on every camera. **Everything, version by version: [CHANGELOG.md](CHANGELOG.md).**

### How big the prints are

The camera's darkroom develops in three sizes. You choose when you start it (*INFO* on the Darkroom page
asks, and remembers) or in *Settings → Print size*:

| | Horizontal frame, from 18 MP | What it is | Zoom in the camera |
|---|---|---|---|
| **Small** | 720 × 480 (0.35 MP) | the camera's screen: the quickest | none |
| **Medium** | 1728 × 1152 (2 MP) | a third of the sensor each way | × 2.4 |
| **Large** | 2592 × 1728 (4.5 MP) | half the sensor each way | × 1.8 and × 3.6 |
| **Darkrooms on a computer** | the full RAW, 5184 × 3456 (18 MP) | every pixel | |

- A vertical frame is the same, turned upright. Other sensors give in proportion: Large is 2736 × 1824 on a 6D,
  2880 × 1920 on a 5D Mark III.
- A bigger print takes longer: by the work it is, about 2.6 times a small one for Medium and 4.4 times for Large
  (on an EOS M with 0.2.3 a small one took 22 to 27 seconds a frame, and a Medium one about 50).
  The Darkroom page says how long before you start, from the frames the camera has developed at that size.
- The JPEG in `DCIM` is the size you chose. Medium and Large prints also keep a file to zoom into on the card
  (2 MB and 4.5 MB a frame).
- A camera without the memory for the size you asked makes the next one down, and says so.
- To make a roll's prints bigger later: *Delete → Prints only* on the Darkroom page, then develop it again.
  Your RAWs stay on the card, so **[Darkrooms](#develop-on-your-computer-darkrooms)** can also develop
  any roll you've shot at full size.

### Basic or Realistic

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/film-mode.png" alt="Film mode in Settings"></td>
<td width="50%"><img src="ml-dev/filmos/preview/end-of-roll.png" alt="A finished roll in Basic mode"></td>
</tr>
<tr>
<td><b>Choose how real.</b> <i>Settings → Film mode</i>.</td>
<td><b>Basic</b> (the default): the last frame finishes the roll, and it goes straight to the darkroom. No rewinding.</td>
</tr>
</table>

- **Basic:** shoot, then develop. Stop early with *Finish roll* on the roll's page (the first row of Home).
- **Realistic:** like a real film camera. Rewind the roll before it can be developed.
- Either way the roll is the same on the card, so Darkrooms reads both.

### On a DSLR: a top plate

<p align="center"><img src="ml-dev/filmos/preview/plate.png" alt="The top plate on a DSLR's back screen" width="720"></p>

A DSLR shoots through its optical viewfinder, so there is no LiveView to draw on. With a roll loaded and
LiveView off, the back screen becomes a film camera's top plate:

- shutter, aperture and frame in big seven-segment digits
- the film and its ISO
- a light meter from −2 to +2 stops, and a bar of the frames left
- WIND ON when the next frame needs winding

It goes off when you put your eye to the viewfinder, and LiveView brings the viewfinder HUD back.
*New in 0.1.1, still waiting for a DSLR tester: see [Cameras](#cameras).*

---

## 89 films

Colour negative, slide, black and white, and cine film, on four shelves. Each film has its own colour,
grain and halation; rolls come in 36, 24 or 12 frames. Darkrooms also softens each film's prints by its
own amount; the camera's darkroom has no soften stage ([why](ml-dev/DEVELOPING.md#the-fine-detail-and-a-stage-that-was-not-added)).

<!-- samples: docs/samples/<film>.jpg (3:2), made by ml-dev/films/pictures.py from ml-dev/films/sample/SAMPLE.CR2 -->
<table>
<tr>
<td width="33%"><img src="docs/samples/portra400.jpg" alt="Kodak Portra 400"><br><b>Kodak Portra 400</b><br><sub>Soft warm skin, gentle highlights</sub></td>
<td width="33%"><img src="docs/samples/gold200.jpg" alt="Kodak Gold 200"><br><b>Kodak Gold 200</b><br><sub>Golden hour, all day long</sub></td>
<td width="33%"><img src="docs/samples/ektar100.jpg" alt="Kodak Ektar 100"><br><b>Kodak Ektar 100</b><br><sub>Punchy colour, ultra fine grain</sub></td>
</tr>
<tr>
<td><img src="docs/samples/superia400.jpg" alt="Fujicolor Superia 400"><br><b>Fujicolor Superia 400</b><br><sub>Green shadows, everyday snaps</sub></td>
<td><img src="docs/samples/velvia50.jpg" alt="Fujichrome Velvia 50"><br><b>Fujichrome Velvia 50</b><br><sub>Vivid slide film, hard contrast</sub></td>
<td><img src="docs/samples/kodachrome64.jpg" alt="Kodak Kodachrome 64"><br><b>Kodak Kodachrome 64</b><br><sub>Magazine colour of the 70s</sub></td>
</tr>
<tr>
<td><img src="docs/samples/cinestill800t.jpg" alt="CineStill 800T"><br><b>CineStill 800T</b><br><sub>Tungsten cine film, night goes blue</sub></td>
<td><img src="docs/samples/pro400h.jpg" alt="Fujifilm Pro 400H"><br><b>Fujifilm Pro 400H</b><br><sub>Airy pastels, fourth colour layer</sub></td>
<td><img src="docs/samples/trix400.jpg" alt="Kodak Tri-X 400"><br><b>Kodak Tri-X 400</b><br><sub>Gritty contrast, street classic</sub></td>
</tr>
</table>

**[All 89 films, on the same photo →](FILMS.md)**

<!-- film-states:start -->
**None of the 89 film stocks is measured against the real film yet.** 76 are in the style of their film and not measured yet. 2 (Kodak HIE Infrared, Rollei Infrared 400) are impressions of infrared film: a Canon with its infrared filter in place does not record what that film does. 8 (XWeekly Kodachrome 64, XWeekly Pacific Blues, XWeekly Vintage Kodachrome, XWeekly Reggie's Portra, XWeekly Superia 800, Fujifilm Classic Chrome, Fujifilm Classic Negative, Fujifilm Eterna) follow Fujifilm's film simulations or Fuji X Weekly recipes: a digital camera's look, so there is no roll to measure against. 3 (CineStill 400T, M-Film Nocturne 3200, M-Film Nighthawk 3200) are M-Film's own and stand for no real film. A film stock counts as measured when its colour and tone come within the pass marks of a lab scan of a roll of the real film, shot beside a Canon: [how a film stock becomes measured](docs/paired-shot.md). [Every film stock's state →](FILMS.md)
<!-- film-states:end -->

Colour for 53 of them comes from film emulation tables by [Pat David](https://patdavid.net),
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), taken from G'MIC through the [Film-Luts](https://github.com/YahiaAngelo/Film-Luts)
collection: looks made by eye, not measurements of the films ([THIRD_PARTY.md](THIRD_PARTY.md#the-film-colour-tables-cc-by-sa-40)).
For 20 (Portra 160, 400 and 800, Portra 800 pushed one and two stops, Ektar 100, Gold 200, UltraMax 400, Kodachrome 64, Ektachrome E100, Pro 400H, C200, X-TRA 400, Velvia 100, Provia 100F, Vision3 50D, 200T, 250D and 500T, Verita 200D) it comes
from [spektrafilm](https://github.com/andreavolpato/spektrafilm) by Andrea Volpato, CC BY-SA 4.0, which builds each film from its maker's data
([how they compare](docs/spektrafilm.md)). The rest come from M-Film's own film models
([`ml-dev/films/films.py`](ml-dev/films/films.py)).

---

## Cameras

M-Film was made on the EOS M, where it works. It now builds for every camera on which Magic Lantern
itself is mature (DIGIC 4 and 5). Testers have tried most of them now: the table says how far each one got, and what's
still wrong. If you have one marked *needs a tester*, you can help: [TESTING.md](TESTING.md) says how (about 20 minutes, and you can always go back).

<!-- cameras:start -->
| Camera | Canon firmware | Status | Notes | Card files |
|---|---|---|---|---|
| Canon EOS M | 2.0.2 | ✅ **Works** | From 0.2 the film OS loads as a module here too (as on the 550D and 650D), and it starts: tried with 0.2.3, rolls shot and developed in the camera. 0.2 can keep Canon's exposure scale off the viewfinder: *Advanced → Hide Canon's graphics* ([#67](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/67)). | `mfilm-eosm-202-<version>.zip` |
| Canon EOS 5D Mark II | 2.1.2 | ✅ **Works** | Works since 0.1.3, whose smaller build no longer hangs at power on and fixes the pink prints ([#18](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/18), [#32](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/32)); another owner reports no hang either ([#157](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/157)). From 0.2 the film OS loads as a module here too, and it starts: tried with 0.2.4 on firmware 2.1.2, no hang at power on, the film shelf, a roll loaded, shooting with the frame counter, and the top plate drawn with LiveView off ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)). The in-camera darkroom isn't tried on 0.2 yet: say if it develops a roll. | `mfilm-5d2-212-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.1.3) | 1.1.3 | ✅ **Works** | Works since 0.1.3: starts and shoots, and the in-camera darkroom finds the RAWs and develops whole rolls ([#31](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/31)). 0.2 not confirmed here yet: say if it starts. | `mfilm-5d3-113-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.2.3) | 1.2.3 | ✅ **Works** | Works since 0.1.3: starts and shoots ([#16](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/16), [#37](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/37)). The darkroom couldn't find the RAWs before 0.1.3; the fix is the same on both firmwares, and a 5D Mark III developed whole rolls with it ([#31](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/31)). 0.2 not confirmed here yet: say if it starts. | `mfilm-5d3-123-<version>.zip` |
| Canon EOS 6D | 1.1.6 | ✅ **Works** | Works since 0.1.2 ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17), [#22](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/22)). From 0.2 the film OS loads as a module here too (as on the 550D and 650D), and it starts: tried with 0.2.1, the film shelf with both dials, and the darkroom's bigger prints ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17)). Canon's own screen still shows while a frame is being saved to the card, then M-Film's comes back ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17)). 0.2 lights the readout when a dial is turned ([#23](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/23)): say if it still stays dark. | `mfilm-6d-116-<version>.zip` |
| Canon EOS 6D Mark II | 1.1.1 | ⚠️ Tried, known problem | Tried: it runs far enough to develop a roll in the camera, but Canon's own firmware stopped three times while one developed (`ASSERT 0`, TimeCodeMaster.c:467, Dec 2026). The darkroom now rests longer as it works and logs what it was doing: whether that ends the crashes isn't confirmed yet, so develop on a full battery and send `ML/FILMROLL.LOG` if it stops. The first DIGIC 7 camera, on Magic Lantern's own young support for it (its Midsummer 2025 release). Needs Canon firmware 1.1.1 exactly. Loading a roll doesn't set ISO, white balance or picture style here (as on the 1300D): Magic Lantern can't change Canon's settings on this body yet, so set white balance to Daylight yourself (Tungsten for a tungsten film) and the film's look comes when the roll is developed. | `mfilm-6d2-111-<version>_BETA.zip` |
| Canon EOS 50D | 1.0.9 | ✅ **Works** | Works ([#43](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/43)). 0.1.5 repaints the plate when Canon draws over it, but a slight flicker may remain, as on the 500D; 0.1.6 puts the plate together off-screen and puts back only what Canon drew over: reports wanted in [#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64). From 0.2 the film OS loads as a module here too, and it starts: tried with 0.2.4 on firmware 1.0.9, a roll loaded and the top plate drawn with LiveView off ([#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)). In 0.2.4 the viewfinder HUD doesn't draw in LiveView when *Movie display* is on in Canon's menu: fixed in 0.2.5 ([#221](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/221)), not tried on a camera yet. | `mfilm-50d-109-<version>.zip` |
| Canon EOS 60D | 1.1.1 | ✅ **Works** | Works since 0.1.3 ([#25](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/25)). 0.1.5: Screen orientation for a broken hinge switch ([#49](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/49)). From 0.2 the film OS loads as a module here too, and it starts: tried with 0.2.4 on firmware 1.1.1, the film shelf with both dials, rolls loaded and counting frames, and the darkroom opens ([#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)). On a card that already had another device's DCIM folder (`100DMCR6`), Canon shoots into that one, and 0.2.4's darkroom doesn't find those RAWs ("0 prints"). 0.2.5 finds them in the other folder of the same number ([#222](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/222)), not tried on a camera yet. | `mfilm-60d-111-<version>.zip` |
| Canon EOS 70D | 1.1.2 | ✅ **Works** | Works since 0.1.5, with the film OS as a module ([#40](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/40)). With 0.2.4 on firmware 1.1.2 it loads and develops in the camera, and another owner reports a newer M-Film runs with no issues ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)). On one 70D, 0.1.5 installed Magic Lantern but the camera then started Canon's own firmware ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)). | `mfilm-70d-112-<version>.zip` |
| Canon EOS 100D / Rebel SL1 / Kiss X7 | 1.0.1 | ✅ **Works** | Works, the film OS as a module since 0.1.5 ([#48](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/48)). 0.1.6 as first released (8 Nov) flickered and took no buttons: fixed in the zips rebuilt on 9 Nov and in 0.2, and its tester says it works again ([#73](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/73)). | `mfilm-100d-101-<version>.zip` |
| Canon EOS 500D / Rebel T1i / Kiss X3 | 1.1.1 | ✅ **Works** | Works ([#44](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/44)). 0.1.5 repaints the plate when Canon draws over it, but a slight flicker remains; 0.1.6 puts the plate together off-screen and puts back only what Canon drew over: does it still flicker? ([#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64)) From 0.2 the film OS loads as a module here too, and it starts: tried with 0.2.4 on firmware 1.1.1, rolls shot and developed in the camera, Medium (1584 × 1056) at about 30 seconds a frame ([#207](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/207)). Canon's own screen still shows briefly while a frame is saved ([#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64)). | `mfilm-500d-111-<version>.zip` |
| Canon EOS 550D / Rebel T2i / Kiss X4 | 1.0.9 | ✅ **Works** | Works since 0.1.5, the film OS as a module, darkroom included ([#48](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/48), [#50](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/50)). | `mfilm-550d-109-<version>.zip` |
| Canon EOS 600D / Rebel T3i / Kiss X5 | 1.0.2 | ✅ **Works** | Starts and shoots since 0.1.5, the film OS as a module ([#46](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/46)). On a tester's 600D the in-camera darkroom develops at all three sizes, Large at about a minute a frame, and every viewfinder HUD draws in LiveView ([#153](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/153)). Shoot with Image quality RAW. | `mfilm-600d-102-<version>.zip` |
| Canon EOS 650D / Rebel T4i / Kiss X6i | 1.0.4 | ✅ **Works** | Works with the film OS as a module, darkroom included ([#54](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/54)). From 0.1.3 to 0.1.5 the plain zip came without the darkroom (with it built in, the 650D doesn't start: [#34](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/34)): in 0.1.5, take the `-module.zip`. | `mfilm-650d-104-<version>.zip` |
| Canon EOS 700D / Rebel T5i / Kiss X7i | 1.1.5 | ⚠️ Tried, known problem | 0.1.5's module build works on a tester's 700D, darkroom included ([#19](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/19)), but M-Film's and Canon's menus still glitch over each other; 0.1.6 holds Canon's screen as the film OS opens, and as it closes back to the HUD: reports wanted. From 0.1.3 to 0.1.5 the plain zip came without the darkroom: in 0.1.5, take the `-module.zip`. | `mfilm-700d-115-<version>_BETA.zip` |
| Canon EOS 1100D / Rebel T3 / Kiss X50 | 1.0.5 | ✅ **Works** | Works on testers' 1100Ds ([#81](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/81), [#109](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/109)): shooting, the frame count in LiveView (the optical viewfinder has nowhere to show one) and the in-camera darkroom at all three sizes, at about 11, 24 and 37 seconds a frame for Small, Medium and Large. Canon's newest firmware for it is 1.0.6, and M-Film needs 1.0.5: on 1.0.6, go back with Canon's 1.0.5 updater first ([#81](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/81)), or *Firmware ver.* → update can stay on *Loading* ([TESTING.md](TESTING.md#if-firmware-ver--update-stays-on-loading)). | `mfilm-1100d-105-<version>.zip` |
| Canon EOS 1200D / Rebel T5 / Kiss X70 | 1.0.2 | 🧪 Builds, needs a tester | New in 0.2.5, on Magic Lantern's 1200D (1.0.2) port, rebased onto the base (not in Magic Lantern yet). Starts into the film OS on a tester's 1200D ([#187](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/187)); try shooting and developing a roll and say how it goes. | `mfilm-1200d-102-<version>_BETA.zip` |
| Canon EOS 1300D / Rebel T6 / Kiss X80 | 1.1.0 | 🧪 Builds, needs a tester | New in 0.2.1, on Magic Lantern's own 1300D port, which is new and experimental. Installed with mlinstall over USB, not a firmware update ([TESTING.md](TESTING.md#canon-eos-1300d)). Loading a roll doesn't set ISO, white balance or picture style here: Magic Lantern can't change Canon's settings on the 1300D yet, so the look comes when the roll is developed. Set the camera's white balance to Daylight yourself (Tungsten for a tungsten film): the darkroom develops with the white balance the camera was on. Canon's firmware 1.1.0 comes in two kinds: if the camera hangs at power on, take the battery out and put the old card back. The first tester's 1300D froze at power on with 0.2.1 and 0.2.3: Magic Lantern's 1300D port asked for a lock it hadn't made yet ([#85](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/85)). Their fix is in 0.2.4: with it the film shelf, rolls in the viewfinder and LiveView, and the in-camera darkroom all worked on their camera. Take 0.2.4 or later and say if it works on yours. | `mfilm-1300d-110-<version>_BETA.zip` |
| Canon EOS M2 | 1.0.3 | 🧪 Builds, needs a tester | New, on a port of Magic Lantern to the M2 made by its community, which isn't in Magic Lantern's own source and hasn't been tried with M-Film yet. Canon's newest firmware for it is 1.0.4, and M-Film needs 1.0.3: stay on 1.0.3, don't update to 1.0.4. The zip has no `ML-SETUP.FIR`, so *Firmware ver.* → update can't set the camera to start Magic Lantern: for now it's for M2s that already start Magic Lantern from a card ([TESTING.md](TESTING.md#canon-eos-m2)). mlinstall may set this up, as on the 1300D, but no one has tried it on an M2 yet. Try it and say if it starts. | `mfilm-eosm2-103-<version>_BETA.zip` |

**Not yet:** 5D Mark IV, 5DS R, 7D Mark II, 77D, 80D, 200D, 750D, 850D, M50, R, R5, R6, RP, SX70 HS, SX740 HS (Magic Lantern itself is still experimental on these) · 7D (Magic Lantern's current source doesn't build it) · 800D, M6 (Magic Lantern has no port for it yet).
<!-- cameras:end -->

✅ tried on the camera and works · ⚠️ tried, with a problem · 🧪 builds; waiting for someone to try it. From 0.2 the film OS is a module on every camera ([why](ml-dev/MEMORY.md)): one zip a camera. *0.2 not confirmed here yet*: the camera worked up to 0.1.6, with the film OS built in, and nobody has said yet whether 0.2's module starts on it. The card files are in each
[release of M-Film](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases/latest); this fork has made none, and keeps the 6D Mark II's in [`dist/`](dist/). From 0.2.5 a zip is named for the camera, its firmware and the version, `mfilm-eosm-202-0.2.5.zip`, with `_BETA` on the cameras not yet tried, or with a known problem (`mfilm-eosm2-103-0.2.5_BETA.zip`); 0.2.4's were `M-Film-0.2.4-camera-EOSM.202.zip`, and up to 0.2.3 a zip's name had no version in it: `M-Film-camera-EOSM.202.zip`. The list lives in [`ml-dev/cameras.txt`](ml-dev/cameras.txt); porting
notes in [PORTING.md](PORTING.md).

### Putting it on the camera

1. The camera needs exactly the Canon firmware in the table (MENU → last settings tab → *Firmware ver.*).
2. Unzip the card files for your camera onto an SD card, put it in the camera and run *Firmware ver.* →
   update once. From then on M-Film starts with the camera from that card.
3. In Canon's menu set **Image quality** to **RAW** (RAW+JPEG works too) and **Image review** to **Off**.
   The darkroom develops the RAWs: a frame shot as JPEG can't be developed.
4. Full steps, and how to go back: [TESTING.md](TESTING.md). Building it yourself:
   `ml-dev/build_fork.sh <camera>`.

### Updating to a new version

Don't unzip a new version over the old one: files left from before can make the camera misbehave.
Start from a clean card instead:

1. **Finish the roll** and develop it, in the camera or with Darkrooms. A new install starts with no roll loaded.
2. **Copy your photos off the card** (the `DCIM` folder), including the developed JPEG folders.
3. **Format the card in the camera** and choose to remove Magic Lantern.
4. **Unzip the new version** onto the card, as on the first install.
5. Put the card in the camera and run *Firmware ver.* → update again, then switch the camera on.

Your settings (film, screen colour, Film mode) go back to their defaults: set them again.

---

## Develop on your computer: Darkrooms

The camera develops its rolls by itself, slowly. **Darkrooms** does it on your computer, fast.
Plug the camera in (or put its card in a reader) and open Darkrooms. It finds the camera, shows every
roll you shot with its film, and develops them at full resolution.

<table>
<tr>
<td width="50%"><img src="docs/images/app-rolls.jpg" alt="Film rolls"></td>
<td width="50%"><img src="docs/images/app-darkroom.jpg" alt="Developing a roll"></td>
</tr>
<tr>
<td><b>Your rolls</b>, each with its canister and a strip of its frames. Develop whole rolls or pick single frames.</td>
<td><b>The lights go red.</b> Prints come out of the developer and hang on the line.</td>
</tr>
<tr>
<td><img src="docs/images/app-lights-on.jpg" alt="Lights on: the roll and its contact sheet"></td>
<td><img src="docs/images/app-develop.jpg" alt="Develop settings"></td>
</tr>
<tr>
<td><b>Lights on.</b> Every roll gets a contact sheet and its own folder.</td>
<td><b>Full detail.</b> Every pixel of the RAW, JPEG with 4:4:4 colour, EXIF kept, optional date stamp.</td>
</tr>
</table>

### Free, or Full

| | Free | Darkrooms Full |
|---|---|---|
| Rolls a day | 2, of up to 36 frames each, counted when developed (the same roll again that day doesn't count, nor does a roll that printed nothing) | as many as you like |
| Every film, full size, EXIF, contact sheets | ✓ | ✓ |
| *Fast*: every core at once | | ✓ |
| Price | free, with a Google account | **US$2.99 a month** or **US$14.99 once** (checkout shows your currency), updates included |

The camera's own darkroom stays free and unlimited. Darkrooms goes with your **Google account**: no key to type in or keep.
Click the badge at the top right → *Sign in with Google*, then *Get it monthly* or *Get it for life*. After you pay,
Darkrooms switches to Full by itself within a few seconds. One Google account works on **two computers** at a time, Free or Full
(sign in on the other one with the same account). Cancel the monthly plan any time in the program
(*Manage the subscription*): it stays on until the end of the month paid for.
[Privacy](https://darkrooms-licence.suphalapruksasathit.workers.dev/privacy): your pictures never leave your computer.

### Download

From **[Darkrooms' own page](https://github.com/HNGSeries/Darkrooms-app/releases/latest)**, its own repository, so its
downloads don't mix with the camera's.

| Your computer | File | How to open it |
|---|---|---|
| **Windows 10 / 11** | `Darkrooms-windows-x64.zip` | Unzip, open the `Darkrooms` folder, run `Darkrooms.exe` (the orange icon: Windows often shows it as just `Darkrooms`, without `.exe`). |
| **Mac with Apple silicon** (M1 and later) | `Darkrooms-macos-apple-silicon.zip` | Unzip, drag `Darkrooms.app` to Applications and open it. |
| **Mac with Intel** | `Darkrooms-macos-intel.zip` | Same. |

About 45 MB for Windows and 30 MB for a Mac.

**The first time it opens.** Darkrooms isn't signed with Microsoft or Apple yet, so your computer asks first.
**Windows:** *More info* → *Run anyway*. **Mac:** *System Settings → Privacy & Security*, scroll down, *Open Anyway*
(macOS 14 and older: right-click the app → *Open*); if it still won't open,
`xattr -dr com.apple.quarantine "/Applications/Darkrooms.app"`. Windows Security has called Darkrooms 0.1.1 a trojan
(`Trojan:Win32/Bearfoos.B!ml`), a guess of its machine-learning model that has been reported to Microsoft as wrong ([#152](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/152)).

**It updates itself.** When a new version is out it says so at the top, shows what's new, and installs it with one
click. Keep it somewhere you can write to (on a Mac, in Applications).

---

## FAQ

**Is it safe for my camera? Do I need to wait before taking the SD card out?**
Magic Lantern runs from the SD card and changes nothing permanent in the camera. If the camera doesn't start with the card in, take the battery and card out and it starts normally again. Each time you take the card out: switch the camera off, open the card door, and wait for the card light to blink and go out (or **5 seconds**, even if it doesn't blink). Opening the door wakes Canon's firmware briefly; pulling the card sooner can hang the camera and drain its battery (take the battery out and put it back to recover). Still, it is software on your camera at your own risk: keep a charged battery, and don't try it in the middle of a shoot.

**How do I uninstall M-Film and go back to Canon's camera?**
Format the card in the camera. To stop the camera looking for Magic Lantern completely, run `ML-SETUP.FIR` again from *Firmware ver.* and choose to remove the boot flag.

- **EOS 1300D:** connect to `mlinstall` and choose **Disable Boot Disk** instead.
- **EOS M2:** **don't format the card** (it must keep its boot flags, and M-Film's zip has no `ML-SETUP.FIR`). Delete `autoexec.bin` and the `ML` folder from the card. To go back to the Magic Lantern you had before M-Film, copy back the files you kept when you installed it.

Full steps: [TESTING.md — Remove it](TESTING.md#4-remove-it).

**What's the difference between developing in the camera and in Darkrooms?**
Both use the same developing pipeline and colour tables, so a roll comes out in the same colours, and your RAWs stay on the card either way.

- **In-camera darkroom:** free and unlimited, no computer needed, but slower and uses camera battery. Develops up to **2592 × 1728 (4.5 MP)** on an 18 MP camera.
- **Darkrooms (with an S):** our companion desktop app for Windows and macOS — **not** the unrelated "Darkroom" photo editor. Develops fast at full RAW resolution (**5184 × 3456 / 18 MP** on an 18 MP camera) with EXIF and contact sheets. Free for **2 rolls a day** (up to 36 frames each) with a Google account, or unlimited with Darkrooms Full.

Download it directly here: **[Darkrooms (with an S) — Latest Release](https://github.com/HNGSeries/Darkrooms-app/releases/latest)**.

**The shutter won't release on my EOS M. What can I do?**
From 0.2 on, M-Film never holds the shutter back by itself ([#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83)). What to try depends on the lens:

- **Adapted or manual lens:** in Canon's menu, *Custom Functions (C.Fn)* → *Release shutter w/o lens* → *Enable*. Without it the EOS M won't fire with a lens it can't see.
- **EF-M zoom with IS** (18-55, 11-22, 55-200): Magic Lantern has a long-known shutter bug on the EOS M with these lenses, more often with cards over 32 GB. With the camera on, press the lens release, twist the lens a little off and back on: the shutter then works until the camera is switched off. Or press the shutter button three times right after switching the camera on. A card of 32 GB or less usually avoids it.
- **Autofocus:** loading a roll sets the camera to the film's ISO. With a slow film in dim light the camera may not find focus, and it won't fire until it does: try once in bright light.

Still stuck? Say in [#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83) which lens and which M-Film version, whether the shutter fires with the card taken out, and attach `ML/FILMROLL.LOG` from the card.

---

## Take it further

- **Have one of the cameras above?** [TESTING.md](TESTING.md): try it and tell us, so it can move to ✅.
- **Another camera?** [PORTING.md](PORTING.md) says what moves easily (the Film OS
  screens), what has to be redone per camera (the Magic Lantern side), and how to go about it.
- **Every screen and button** of the camera side, and how it works inside (in Thai):
  [docs/MANUAL.th.md](docs/MANUAL.th.md).
- **Something broken?** [Open an issue](../../issues/new/choose) and paste what the gear icon →
  *What does the computer see?* shows.
- **The films** (looks, LUT list) are in [`ml-dev/films/`](ml-dev/films/); the camera build bakes them in.
- **Darkrooms**, the desktop program, is closed source and isn't in this repository.

## Support

The camera side of M-Film is free and stays free. If it gave you a roll you like, you can
**[buy the developer a coffee ☕](https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02)**.

New versions and rolls people shoot with it are posted on
[Instagram](https://www.instagram.com/mfilm.official/), [Threads](https://www.threads.com/@mfilm.official)
and [X](https://x.com/mfilm_official).

## License

M-Film is made by **HNGSeries**, on top of [Magic Lantern](https://www.magiclantern.fm/).

This repository: GPL-2.0 ([LICENSE](LICENSE)), as the camera side builds on Magic Lantern.
Darkrooms (the desktop program) is a separate, closed-source program under its own licence. The colour tables of
53 films are adapted from Pat David's, and those of 20 derived from spektrafilm by Andrea Volpato; both are
CC BY-SA 4.0, not GPL-2.0. Those, the fonts and other
parts: [THIRD_PARTY.md](THIRD_PARTY.md). Not affiliated with Canon, Kodak, Fujifilm or any film maker; their names, and the looks of their film boxes, are
trademarks of their owners, used only to say which film a stock imitates.
