Place your licensed Microsoft Sans Serif.ttf (or micross.ttf) here. The exact long filename takes precedence. Pillow builds a smooth rotated brand mask and the guest loads the TrueType face from the ISO. No font binaries are included.

For the graphical editor (Stage 163), copy licensed `consolab.ttf` or
`Consolas-Bold.ttf`, `courbd.ttf` or `Courier New Bold.ttf`, and optionally
`consola.ttf` and `cour.ttf` here before building. The ISO contains these
under `/WIN32/FONTS` on D:, not C:. No proprietary fonts are distributed.

Stage 194: The graphical text editor prefers the regular Consolas face at
`/WIN32/FONTS/CONSOLAS.TTF`, with no synthetic bold. Supply a licensed
`CONSOLAS.TTF` (or Windows' usual `consola.ttf`) in this directory or in
`REDE_FONT_DIR`; the ISO builder stages the canonical filename automatically.
The other existing faces remain available as fallbacks.
