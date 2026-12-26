# What's new in M-Film

The camera side, version by version. The files for each are in the
[releases](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases); Darkrooms has
[its own](https://github.com/HNGSeries/Darkrooms-app/releases). [ภาษาไทย](CHANGELOG.th.md)

## This fork: the EOS 6D Mark II

M-Film 0.3.0 with these on top. The numbers in brackets further down are M-Film's own issues and pull requests.

- **The Canon EOS 6D Mark II** (firmware 1.1.1), M-Film's first DIGIC 7 camera. It has run on one, far enough to develop
  a roll. Canon's own firmware stopped three times while a roll developed (`ASSERT 0`, `TimeCodeMaster.c:467`); the
  darkroom now rests longer as it works, and a watch task logs what it was doing. Not confirmed yet that this ends it.
- **Push processing**: *Settings → Push process*, +1 or +2 stops, on every camera.
- **89 films**: five [Fuji X Weekly](https://fujixweekly.com/) recipes, the three Fujifilm film simulations they start
  from, and the Night Series, Nocturne 3200 and Nighthawk 3200. Each has a canister label of its own. The shelf's
  PROCESS chip is wide enough for *DIGITAL*, which ran into the next one.
- **6D Mark II: Canon's screens with a roll loaded** (ISO, Q, the menu) came up blank over the top plate: M-Film wiped
  them along with its own screen. It now takes only its own off, and has Canon repaint. Not tried on a camera yet.
- **The desktop darkroom** in `darkroom/`: develops the card's rolls on a computer.

## 0.3.0

Film OS 2: a faster shelf and darkroom, the film OS in 25 languages, and on the EOS M, M-Film Core.

- **M-Film Core on the EOS M** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)). The EOS M's zip is Magic Lantern cut down to what M-Film
  uses, with the film OS built in instead of loaded as a module. The camera starts straight into M-Film; there is
  no Magic Lantern menu. On an EOS M the shelf went from 13.5 to 20-28 frames a second, and a Medium print from
  72-89 s a frame to 48-50 s. Every other camera keeps the full Magic Lantern build, with the rest of what is new here.
- **The shelf draws each canister once** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) and then only copies it, so a turn of the dial is
  a fraction of the work it was. The canister in the middle stands larger again. Tried on the EOS M's Core
  build; not yet with the module build on the other cameras.
- **Faster developing** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)): the grain is built in two passes, and the RAW is read without a
  seek before every piece. The copy out of Canon's card buffer goes in words instead of bytes: on an EOS M it
  took 6 to 8.5 s of a frame, now 1.5 s.
- **25 languages** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)): *Settings → Language*, the EOS M's own menu languages: English, German,
  French, Dutch, Danish, Portuguese, Finnish, Italian, Ukrainian, Norwegian, Swedish, Spanish, Greek, Russian,
  Polish, Czech, Hungarian, Romanian, Turkish, Arabic, Thai, Chinese (Simplified and Traditional), Korean and
  Japanese, film descriptions included. *Auto* shows English for now. The viewfinder's words stay English. The
  translations are not checked by native speakers yet. Tried on an EOS M, every language up to Chinese
  (Simplified); Chinese (Traditional), Korean and Japanese not yet.
- **All 79 films** on every camera, Core too ([#288](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/288)). Tried on an EOS M.
- **Rewind from the Darkroom** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)): SET on the roll in the camera asks to rewind it, and it
  then waits in the list to be developed. Tried on an EOS M.
- **EOS M: hold DOWN to star a film** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)); the EOS M has no TRASH key while the film OS is
  up. Not tried on a camera yet.
- **Settings → Flash** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) turns Canon's flash firing on and off, on a camera that can.
  Not tried on a camera yet.
- **Classic viewfinder** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)): the strip down the right is gone; one bar under the picture.
  Not tried on a camera yet.
- **Links go to mfilm.app** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)): the darkroom's line and the card's README.

The colour tables are 0.2.6's: a roll develops to the same colour as in 0.2.8.

## 0.2.8

A faster film shelf, and three fixes from reports. Nothing new to press: the shelf, its labels and the prints are
what they were.

- **Changing shelf and loading a roll start sooner** ([#265](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/265)): the shelf's background is kept
  instead of drawn again, and a canister's label is painted when it first shows, the next ones while the shelf
  rests. The first frame of a new shelf takes a third of the work it did (15.3 M instructions to 4.7 M, counted on
  the simulator built for the camera's processor), a roll's loading the same (13.6 M to 4.6 M).
- **A slow camera spins the shelf faster** ([#271](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/271)). An EOS M's log had the shelf at 13 frames a
  second with the canisters already at their simplest. Two changes for such a camera:
  a frame that is already late no longer waits another 10 ms before the next, and while the shelf moves the
  canisters are drawn at half their width, each column shown twice. At rest they are whole and sharp, as
  before. A camera that keeps up draws them whole all the time. A moving frame is 27% less work on the simulator;
  on the EOS M that should be near 19 or 20 frames a second, which has not been measured on a camera yet.
- **The debug log says more about the shelf** ([#271](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/271)): the time labels took
  (`+ N label paint`, and a line `N labels painted in N ms`), and how many frames were drawn the quick way
  (`quality N, N coarse`). A shelf entered again paints each label once, not twice.
- **A develop the battery cut off is picked up again** ([#266](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/266)). A power cut while developing
  left a print, contact sheet or JPEG on the card that was there but not whole, and the darkroom counted the roll
  as done. It now checks that each file is whole, says in the log which frame isn't, and develops that frame
  again. The reporter tried it on an EOS M: the roll went on developing after the interruption.
- **A frame stopped halfway leaves no JPEG that looks finished** ([#270](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/270)). Developing stopped
  in the middle of a Medium or Large print (MENU, or the camera turning off) still closed the JPEG as if it were
  whole: a picture with only its top rows. Such a file is now removed and the frame stays due; a card that 0.2.7
  left that way has those frames developed again. A roll without a contact sheet opens Prints on its first print
  instead of a black page. Not tried on a camera yet.
- **Settings > Manual lens: SET goes round past f/22** ([#269](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/269)). SET stepped the Aperture and
  the Widest aperture up to f/22 and stopped there; now it goes round to the widest stop, so SET alone reaches
  every stop. Left and Right still stop at the ends. Not tried on a camera yet.

The colour tables are 0.2.6's: prints are the same as 0.2.7's.

## 0.2.7

- **Develop a roll again** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)): on a developed roll in the darkroom, RIGHT asks
  "Develop roll 008 again?" and SET clears its prints and develops it anew from the RAWs, with the date stamp,
  print size and settings as they are now. Turn the date stamp on afterwards, and the roll comes out dated.
- **Settings > Film ISO** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)): **Free**, as before, sets the camera to the film's ISO when a
  roll goes in, then lets you turn it. **Locked** keeps it there while the roll is in: turn the dial, and a second
  later it goes back, with "ISO locked to the film: 400". Not tried on a camera yet.
- **The date stamp is white on a black and white film** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)), orange as before on colour.
- **The Support page names M-Film's accounts** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)) under the code: Instagram and Threads
  @mfilm.official, X @mfilm_official, from `ml-dev/donate.txt` (`follow Name @handle`).

The colour tables are 0.2.6's; only the date stamp on a black and white film prints differently.

## 0.2.6

- **Nine film stocks take their colour from spektrafilm at spektrafilm's own exposure**
  ([#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)): Portra 160, 400 and 800, Ektar 100, Gold 200, Pro 400H, Velvia 100, Provia 100F and
  Kodachrome 64. Their tables in 0.2.5 were rendered from spektrafilm too, but set to print as bright as the looks
  they replaced, 0.3 to 0.9 stops brighter than spektrafilm meters them, and that kept them from looking like
  spektrafilm. A negative now comes out within about 1.6 dE of spektrafilm's own picture of the same frame.
- **Eleven more film stocks, from spektrafilm** (shelf 68 → 79, [#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)): Kodak Portra 800 pushed one
  and two stops (EI 1600 and 3200), UltraMax 400, Ektachrome E100, Vision3 50D, 200T, 250D and 500T, Verita 200D,
  and Fujifilm C200 and X-TRA 400. The Vision3 and Verita stocks are motion picture negatives (ECN-2), on the cine
  shelf.
- **The glow round highlights (halation) is a trace on every film stock**: 0.01, where 0.2.5 had 0.15 to 0.4, which
  glowed too much ([#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)). Where it starts and its colour are as they were.
- **FAVORITES on the shelf** ([#258](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/258)): star up to five films with TRASH on the shelf (AV on the
  1100D, two fingers on a touch screen), and they wait on their own tab above RECENT, in the order starred. The
  shelf opens there when the film in the camera is starred. Before this, TRASH went home from the shelf; MENU
  still does. Not tried on a camera yet.
- **Every canister wears its film's own label** ([#259](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/259)): the labels drawn for M-Film for Sony,
  from photographs of the real cartridges, in the film OS's own colours (`ML/DATA/FOSCANS.BIN`). The eleven new
  films have labels after the ones the camera painted for them. A card without the file keeps the painted
  labels. Not tried on a camera yet: how quickly the shelf scrolls while it reads labels from the card is still
  to be seen.
- **The grain's plate is as wide as the print** ([#236](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/236), by @cedric-r): on a camera, 0.2.5's plate
  didn't fit in the memory the camera has free, so the grain was drawn the slow way, and on a flat wall its pattern
  could repeat every 256 pixels. The plate now fits, and the grain doesn't repeat across a print.

Prints won't match the ones 0.2.5 developed: the colour, brightness and glow of every film stock changed.
[Darkrooms](https://github.com/HNGSeries/Darkrooms-app/releases) reads 0.2.6's colour tables from its next version.

## 0.2.5

- **A zip is named for its camera, firmware and version**: `mfilm-eosm-202-0.2.5.zip` for an EOS M on firmware
  2.0.2, with `_BETA` at the end on a camera not yet tried, or with a known problem
  (`mfilm-eosm2-103-0.2.5_BETA.zip`), and the colour tables alone in `mfilm-0.2.5-tables.zip`. 0.2.4's were
  `M-Film-0.2.4-camera-EOSM.202.zip`. Take the one with your camera and its firmware in the name.
- **Adds the [Canon EOS M2](TESTING.md#canon-eos-m2)** (firmware 1.0.3), for testers ([#181](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/181)), on a
  port of Magic Lantern made by its community; no one has tried it with M-Film yet. Its zip has no `ML-SETUP.FIR`,
  so for now it is for M2s that already start Magic Lantern from a card: don't format that card, and stay on
  Canon's 1.0.3, not 1.0.4 ([#189](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/189), [#194](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/194)).
- **Adds the Canon EOS 1200D / Rebel T5 / Kiss X70** (firmware 1.0.2), for testers ([#235](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/235)), on
  Magic Lantern's 1200D port, which isn't in Magic Lantern itself yet. It starts into the film OS on a tester's
  1200D ([#187](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/187)); shooting and developing a roll on it isn't tried yet.
- **The camera draws its grain as Darkrooms does** ([#188](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/188), [#206](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/206);
  [#186](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/186), [#104](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/104)): each film stock in its own clumps (a 3200 no longer comes
  out as fine as a 100), at Darkrooms' strength. A Large print, where the two were measured against each other,
  carries the grain Darkrooms gives the same frame. A Medium or Small print carries the grain its width shows,
  fainter than Large's the smaller it is. Large and Medium prints carry stronger grain than 0.2.4's, and prints
  won't match the ones 0.2.4 developed.
- **The grain is drawn once for a film stock** into a plate the print reads from ([#197](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/197)). On a
  6D, Medium and Large take about a quarter longer a frame than in 0.2.4 (Large: 44 s to 55 s), and Small
  takes the same. A camera without the 2 MB the plate needs draws the grain instead: the same grain, slower.
- **The film shelf opens on the film in the camera** ([#237](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/237), [#241](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/241)): after a
  roll was rewound or loaded another way, it could open on the film stock before and mark that one.
- **Switching the shelf's category no longer leaves the top of a canister on screen** above the category's name
  ([#229](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/229); [#183](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/183)).
- **The darkroom finds a frame Canon wrote into another folder of the same number** ([#222](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/222);
  [#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)): on a card that already had another device's DCIM folder (`100DMCR6`), Canon shoots
  into that one, and 0.2.4 developed the roll as "0 prints". Not tried on a camera yet.
- **A missing RAW is named on the darkroom's panel** ([#244](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/244)): on a 600D the panel said ".*s"
  where "IMG_xxxx.CR2 isn't on the card" should have been. A film that left the shelf and a frame shot as JPEG
  are named again too.
- **50D: the viewfinder HUD draws in LiveView with *Movie display* on** in Canon's menu ([#221](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/221);
  [#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)). Not tried on a camera yet: on a 50D, say if it shows.
- **The film OS waits for the display before it takes the screen** ([#208](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/208)). On one tester's
  5D Mark II (2.1.2), 0.2.4's film OS opened and closed again at once, without showing, while another tester's
  5D Mark II on the same firmware starts it ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)). That the display was the cause isn't
  proven, and no camera has tried the change yet. Its log now says why the film OS left.
- **A damaged RAW fails and says why** ([#198](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/198), [#199](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/199)), instead of hanging the
  darkroom for good, crashing it, reading outside the file or writing past its tables. A damaged font file is
  refused instead of read past its end ([#205](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/205)).
- **Wait for the card light before taking the card out** ([#217](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/217); [#212](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/212)): the
  zip's README, [TESTING.md](TESTING.md#2-install) and the install page say so. Each time, switch the camera off,
  open the card door, and wait for the card light to blink and go out (or 5 seconds, even if it doesn't blink).
  Taken out sooner, the camera can hang and drain its battery: take the battery out and put it back.
- **Where to get Darkrooms** ([#196](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/196)): every release's notes and the README in every camera zip
  say where to get **Darkrooms** (with an S), the program that develops on a computer:
  [its releases](https://github.com/HNGSeries/Darkrooms-app/releases/latest).
- **The EOS M2 has its own install and remove steps** ([#204](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/204), [#210](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/210),
  [#218](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/218); [#190](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/190), [#191](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/191), [#193](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/193)): in the
  zip's README, TESTING.md and mfilm.app's install guide. On an M2, don't format the card: remove M-Film by
  deleting `autoexec.bin` and the `ML` folder. Copying back the files kept at install brings back the Magic
  Lantern that was there before M-Film, not Canon's own camera.
- **The 1100D's zip README says which firmware to go back to** ([#210](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/210)), as TESTING.md already
  did: Canon's newest firmware for it is 1.0.6 and M-Film needs 1.0.5, so go back with Canon's 1.0.5 updater
  first.
- **The EOS M6 is under *Not yet*** ([#213](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/213); [#195](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/195)): Magic Lantern has no port
  for it.
- **Tried with 0.2.4 on more cameras** ([#224](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/224)): the 5D Mark II ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)), 60D
  ([#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)), 500D ([#207](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/207)) and 50D ([#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)) start the film OS
  as a module, and the 70D, which had a known problem, now works ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)): see the
  [camera table](README.md#cameras).
- **The README's [FAQ](README.md#faq) answers more questions**: why the shutter won't release on an EOS M ([#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83)), the
  card door's wait, uninstalling, and the camera's darkroom beside Darkrooms ([#200](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/200)). It also
  says softness is Darkrooms' only: the camera's darkroom has no soften stage ([#104](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/104)).

The EOS M2, 1200D and 1300D are still in testing and the 700D has a known problem: their zips end in `_BETA`.
**Copy the whole `ML` folder of the zip to the card**, not only `autoexec.bin`: the film OS itself is
`ML/modules/filmos.mo`.

## 0.2.4

- **Nine film stocks take their colour from [spektrafilm](https://github.com/andreavolpato/spektrafilm)**, by
  Andrea Volpato, which builds each film from its maker's data, layer by layer, and develops, prints and scans it:
  Kodak Portra 160, 400 and 800, Ektar 100, Gold 200 and Kodachrome 64, and Fujifilm Pro 400H, Velvia 100 and
  Provia 100F. Each keeps the brightness it had; its colour and contrast change, so these nine won't match what
  0.2.3 developed ([how they compare](docs/spektrafilm.md)). The shelf is still 68 film stocks, and none is
  measured against the real film yet. The tables are CC BY-SA 4.0: every zip carries `SPEKTRAFILM_LICENSE.txt`.
- **Finer grain** for Portra 400, Pro 400H and the Portra 400 NC, VC and UC ([#80](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/80)).
- **The 1300D no longer freezes at power on** ([#85](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/85)): its first tester found the bug and fixed it.
  With the fix the film shelf, shooting and the in-camera darkroom worked on their camera. Its zip has no
  `ML-SETUP.FIR` (Magic Lantern makes none for it): it now carries **mlinstall**, which sets the camera up
  from a computer instead, in the folder `mlinstall-for-your-computer` (it doesn't go on the card), and
  M-FILM-README.txt in the zip says how.
- Every zip's name says which M-Film it is: `M-Film-0.2.4-camera-EOSM.202.zip`.

**Copy the whole `ML` folder of the zip to the card** again: the nine new colour tables are in `ML/DARKROOM`.

## 0.2.3

0.2.3 is about colour, on every camera:

- A roll comes out the same colour in the camera and in **Darkrooms 0.2.0**: the two develop the same way and
  read the same colour tables ([#132](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/132); [how the darkroom develops](ml-dev/DEVELOPING.md)).
  From this version on, Darkrooms updates itself.
- The darkroom develops a frame with the white balance the camera was on, and cuts it where that frame's own
  samples clip: blown highlights are no longer pink.
- The 59 films whose colour comes from Pat David's tables are fed a finished photo's tone, as those tables
  expect. Every colour film changes; pictures will not match the ones 0.2.1 developed.
- The glow round highlights is fainter on every film, and a highlight no longer goes red from its own light.
- The four cinema print films left the shelf: 68 film stocks.
- Every film stock says whether it is measured against the real film or only in its style
  ([FILMS.md](FILMS.md)). None is measured yet: [how a paired shot is made](docs/paired-shot.md).

**Copy the whole `ML` folder of the zip to the card**, not only `autoexec.bin`: the films' colour tables are
files in `ML/DARKROOM` now, and without them the darkroom stops with "no colour table".

## 0.2.1

Adds the [Canon EOS 1300D](TESTING.md#canon-eos-1300d), for testers. Nothing changes on the other cameras: they don't need to update.

## 0.2: everything since 0.1.6

- **Bigger prints.** Small, Medium or Large, asked before the darkroom starts: up to 2592 × 1728 from an 18 MP camera.
- **Zoom.** In the prints, turn the wheel to go into a frame and the arrows to move about.
- **Four viewfinders.** Classic (the SLR's), Minimal, Rangefinder and Clean: *Settings → Viewfinder*.
- **A shorter Home.** What to do next on top, then Darkroom and Settings. The battery is on every page.
- **Print sizes and zoom**: [how big the prints are](README.md#how-big-the-prints-are).
- **A quieter darkroom.** The developing screen keeps the safelight, the tray and the paper, and draws again
  only when a print is done: the camera's one processor develops instead of animating. INFO dims the screen
  while it works.
- **The camera's white balance.** The darkroom develops each frame with the white balance the camera was on
  when it was shot. Loading a roll sets it to the light the film is made for: 5500 K, or 3200 K for a tungsten
  film. Change it by hand and the print follows. Daylight pictures come out cooler than they used to: the old
  fixed balance was too warm.
- **The 59 films whose colour comes from Film-Luts have more contrast and darker shadows.** Their tables were
  made by eye on finished photos, and the darkroom was giving them a flatter picture than any camera's own
  JPEG: about 88 % of its contrast. They now get the tone of a finished photo (Canon's Standard picture
  style), with the middle tones where they were. The eight films with M-Film's own model have not changed.
- **Four films have left the shelf:** the cinema print films Kodak Vision 2383 and 2393 and Fujifilm Eterna 3510
  and 3513. Their colour tables came with no licence, they were made for a film scan and not for a photo, and a
  print film is never loaded in a camera, so they could not be checked against the real thing. A roll already
  shot on one is listed in the darkroom under its name and is not developed as some other film; its RAWs stay
  on the card. If one of them is loaded when you update, rewind it first.
- **Date stamp** (*Settings → Date stamp*): the day in the corner of each print, in orange, like a compact's data back.
- **The battery** beside the clock on every page and in the viewfinder: in percent on the 60D, 6D, 70D,
  5D Mark II and 5D Mark III, whose battery reports it; as an icon with three levels on the others, where
  Canon knows no more.
- **The films you loaded last** have a shelf of their own, where the film shelf opens: the same film again is one press.
- **Settings** is one page (viewfinder, exposure simulation, print size, date stamp, film mode); the rest is
  under *Manual lens* and *Advanced*. The wind lever no longer locks the shutter: it reminds, or is off.
- **Menus that are simply there.** Going into a menu and back no longer slides; the fade between the shelf,
  the darkroom and the prints is shorter, and *Advanced → Page fade* turns it off.
- **The readout lights when you turn a dial**, not only on a half-press. On cameras with two dials (50D, 60D,
  70D, 5D Mark II, 5D Mark III, 6D) the top one changes shelves on the film shelf and the rear one picks the film.
- **EOS M: *Advanced → Hide Canon's graphics*** keeps Canon's exposure scale and icons off the viewfinder
  (its focus frame goes too, so it is off unless you turn it on).
- **One build.** The film OS now loads as a module after the camera starts on every camera, so Magic Lantern
  takes no more memory at power on than it does alone ([why](ml-dev/MEMORY.md)). On the cameras that had it
  built in until 0.1.6 (EOS M, 6D, 5D Mark III, 60D, 500D, 50D, 5D Mark II) this is new: see [Cameras](README.md#cameras).
