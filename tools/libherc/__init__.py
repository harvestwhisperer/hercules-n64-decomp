"""Hercules asset library: reads every asset format of the game and writes it back.

Run its tools from the repo root as `PYTHONPATH=tools python3 -m libherc.<tool>`.

Build (split and pack; docs/assets.md "Build"):
    archive     resource archive container: parse a ROM's archive, pack entries into one
    deflate     zlib 1.0.8 deflate (tools/deflate108), which the archive was compressed with
    codecs      per-type conversion of a resource to editable files and back (PNG, text, JSON)
    rsc_split   writes assets/<ver>/rsc/ (called by the splat `rsc` segment, tools/splat_ext/rsc.py)
    rsc_pack    builds the archive from assets/<ver>/rsc/ (Makefile)
    dialogfile, modelfile, ska   resource layouts the codecs use
    modelcmd    model command streams as text and back (commands.txt)
    dlgscript   dialog resources as a logic script per prefix and a text file per language
    banks       wave banks as AIFC + bank.json and back (splat `audiobank`)
    mus         libmus songs and sound effect banks as text and back (splat `song`, `fxbank`)
    code_inc    image data in the C as PNG (assets/<ver>/code/) and back to `.inc.c`

Export (views for research, not read back; docs/assets.md):
    extract     all kinds below into assets/extract/<ver>/
    images, audio, vadpcm, songs, mojo, dialog, strings, models, ska
    gfx         the F3DEX2 display list the game builds from a model, as gbi macros (also
                each split model's model.gfx.c, which rsc_split and rsc_pack keep current)

Shared: romdata (ROM, splat segments, atlas addresses).
"""
