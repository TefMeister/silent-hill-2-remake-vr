# Three new weapons (SH2-107): what the bought models must bring

2026-12-23, /pd, no game running. The finished form of the first list in note 2026-12-22e. Nothing is bought until Tefa
says so, and **bought models never go to GitHub**, not the files and not converted copies.

## For all three guns

- **Files:** FBX, glTF/GLB or a Blender file. Pictures (textures) as PNG or TGA.
- **Moving parts as separate objects.** This matters most: a gun that is one solid lump has to be cut apart by hand.
  The shop page should say "separated parts", "rigged" or "animated", or show an exploded view.
- **Low-poly / game-ready**, not a sculpt. A few ten thousand triangles for the whole gun is plenty `[hypothesis]`: our
  stand-ins have 1,160 to 1,784 and are made ready in 8.5 to 72 ms at a level's start `[measured, b177, n=1]`. Our reader refuses a part of more than 200,000 corners.
- **Pictures: base colour and normal map** at least; roughness and metal too if they come. One picture set per gun is best.
- **No hands or arms on the gun.** Real-world size is handy, not needed: size, pivots and names are put right here.
- **Licence:** it must allow use in a free game mod. Whether the mod may carry the model's files for other people is a
  separate question; read that model's own licence before anything is shared. Until then it is for Tefa's own PC only.

## The parts, gun by gun

| Gun | Must move by itself | Good to have apart |
| --- | --- | --- |
| Revolver (6 shots) | the drum; the arm the drum swings out on (crane); hammer; trigger | single rounds, empty cases |
| Sawn-off, lever-action (4 shells) | the lever under the grip; hammer; trigger | the loading gate; the wooden front handle; one shell |
| Tommy gun (30 rounds) | the straight box magazine; the bolt's knob; trigger | the upright front handle; one round |

- Sawn-off: a LEVER-action (the Terminator 2 kind), short barrel, short stock; not a double-barrel that breaks open.
- Tommy gun: the version with a straight box magazine and an upright front handle is what the code is built for. A round
  drum magazine works too if it is its own part; the horizontal wooden front handle only needs other hand numbers.

## Not built yet: the pictures on the gun

Today each part gets ONE plain colour. A bought model's pictures need a next step in our plugin: load a picture file while
the game runs and hand it to a material with picture slots. The pieces seem to be there `[inferred-static 2026-12-23]`:
the exe holds the names `ImportFileAsTexture2D` and `SetTextureParameterValue`, and the pistol's material
`Handgun_02_A_MI` (on the shared `Simple/Standard`) has picture slots named `Albedo0` and `Normalmap0`. Whether the import
runs in this game is `[hypothesis]`; the stand-in can prove it with a picture of our own, so **no model has to be bought
to find out**, and it is better to know before buying.
