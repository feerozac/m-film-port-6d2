# Canister labels

`FOSCANS.BIN` is the label of every film stock's canister on the shelf, drawn from the canister art of
M-Film for Sony (`art/canisters` in HNGSeries/mfilm-sony-film-simulation) in the film OS's own colours.
The build puts it on the card as `ML/DATA/FOSCANS.BIN`; `fos_film.c` reads a canister's label from it
when the canister is first painted. A card without it, or a film not in it, gets the labels the film OS
paints itself, so the file can be left off or be older than the films.

Made at Sony commit `ef504855e87a441f942663a215089490313a335f`, 89 films. The eleven on the shelf only from
spektrafilm (#260: the pushed Portra 800s, UltraMax 400, C200, X-TRA 400, Ektachrome E100, the Vision3 four and
Verita 200D) have no livery in the Sony art yet: `gencans.py` defines theirs (`liveries()`), after the labels
`catalog.py` paints for them rather than photographs of the real cartridges, and the Sony art's own take their place
once it has them.

Ten more are only on this fork's shelf, and `gencans.py` defines theirs too. No cartridge of these exists, so they are
drawings of our own:

- **Five Fuji X Weekly recipes** (Kodachrome 64, Pacific Blues, Vintage Kodachrome, Reggie's Portra, Superia 800): each
  after the film it is made to look like, with *X WEEKLY RECIPE* along the edge and the recipe's own settings, from its
  page on [fujixweekly.com](https://fujixweekly.com/), as the small print.
- **Three Fujifilm film simulations** (Classic Chrome, Classic Negative, Eterna), marked *FILM SIMULATION*.
- **The Night Series** (Nocturne 3200, Nighthawk 3200), M-Film's own.

They are plain type and shapes: no logo of Fuji X Weekly's or Fujifilm's is on them.

    python3 ml-dev/filmos/tools/gencans.py <mfilm-sony>/art/canisters ml-dev/filmos/cans/FOSCANS.BIN --keep --preview labels.png

It needs Python 3 with Pillow and NumPy, and the Sony repository checked out; it imports that
repository's `liveries.py` and `render.py` from there rather than copying them (they are GPL-3.0, this
repository GPL-2.0; HNGSeries made the art and releases the labels it makes here under GPL-2.0 as well),
and takes the films in the order `tools/genfilms.py` gives them. Run it again when a
film is added there, or without `--keep` when its art changes: `--keep` draws only the films the file
lacks and leaves the rest byte for byte, as another version of Pillow sets the type a hair differently. The format is in the script's opening comment.

What changes on the way: the art's colours become the nearest of the film OS's ten colour ramps (a teal
becomes a green, a pink a red), the label covers the part of the canister the camera shows from the
front round to the felt lip, and the back, the lip, the DX code, the barcode and "PROCESS" stay the film
OS's own. Canisters whose art has black caps get black caps.
