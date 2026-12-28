# HandsAndHair: turned hands, hair, beards and the men's materials (23-12-26)

Tags: C = read in PES's files or instructions, or measured; INF = inferred; OPEN. Seen in the walk-out (`state_ent`, pictures 415, 525, 545) and in play and the
goal scene (seq28042).

## 1. The hands stood a quarter turn about the forearm (C)

A joint's matrix in PES's finished pose is the render bone's: times the inverse of that bone's bind in `body.skl` it skins the mesh. `LocalPoseOf` read it with the frames
of the collision capsules (`pes-re-collision.md` 4) and put the mesh on with our `W`; the two disagreed by 90 degrees at the hand, 89 at the forearm, 6 at the foot, 1 at the
shin and 0 at every other joint. It was wrong wherever `pes_match` draws a man: scene, play and replay alike.

- The frame is now `W` x bind, read from the install, so a mesh turns as PES's does whatever `W` is. The table is gone.
- `W` itself was wrong at the same joints. The joints of a limb share the z axis of their binds (cosine 1.000000 in `body.skl`), and the measured capsule frames keep it in the
  T-pose: the arms' point down, the legs' across. `W` now keeps it. The capsule frames of every limb joint follow from the files.
- `hand_anim_skel.ask` lies in the hand bone's own frame, not in the T-pose's. The palm is down in the T-pose, not forward (`Rig::handSkeletonTurn`).

Proof beside the capsules' frames:

| | before | now |
|---|---|---|
| 65 boots packs PES authored on the anim pose: their foot bind against ours | 6 degrees | 0 |
| the 12 of them with a shin | 1 degree | 0 |
| 4,389 body clips, wrists 3 to 14 cm apart (151 poses): cosine from the palm to the other wrist | -0.04 | 0.54 |

This moves the hands of every clip played on the rig as well, not `pes_match` alone.

## 2. Hair and beards (C)

PES draws hair twice. `pes3ddf_hair2` drops a pixel where a' = max(a x 157/255, a >= 250/255) is under 0.7 x the 8 x 8 tile of section 5;
`pes3ddf_hair2_HairReconstruction` then lays the colour of the hair around it on the gaps, by a'^0.75. We drew the first half with a noise of Godot's own: dots and holes. The
mean of both is blended now, in two passes: what is covered to 0.75 and more is solid (our number: it lets strands hide each other), the rest is blended over it.
Hair meshes carry the two-sided flag and were drawn from the front only.

Beards are `pes3DDF_Hair2_NrmUV` (`fox_hair_transfer_mat`): the shape from the hair texture at UV0, the colour from the face's texture at UV1. The technique was not in our
table. A plain material drew the face's texture, colour and alpha, at UV0: blocks, with skin and lip colours in them (the orange patches).

## 3. The other materials of the men (C)

| technique (what) | drawn before | now |
|---|---|---|
| `pes3DDC_Wet` (`eyeline_SG`, the lids' rim) | plain white: the bright line round the eyes | highlight cube x scale. PES's own cube there is a flat black texture, so the rim is dark |
| `fox3DDC_Blin` (eyelashes) | cut out at 0.5 | blended by alpha |
| `fox3DDF_Blin_Translucent` (teeth) | plain | Blin with its translucency |
| `pes3DDF_Boots`, `_LNM` | plain, roughness 1 | roughness and specular as the map says, PES's light |
| `fox3DDF_GGX`, `pes3DDF_Boots_GGX` (metal) | plain | metal model, albedo kept |
| `fox3DDF_Blin_Fuzzblock`, `_MicroRoughness_SubNorm_LNM` | plain | Blin; the first has Blin's very instructions |
| Blin, skin, metal with the two-sided flag (0x20) | front only: see-through from behind | both sides |
| Blin with an alpha channel but without the test flag (0x80) | cut out | solid |
| any of them with a stand-in gloss map (`dummy_srm`, `dummy_black_srm`) | no gloss at all | the stand-in's own: specular 0.2, roughness 0.78 |

The green man of the walk-out (72111) is right: the pale mask is painted on his face texture.

## 4. OPEN

1. The reconstruction's 5 x 5 blur of the lit hair is not drawn; it needs a copy of the lit picture. Strands look a little sharper than in PES.
2. `cb0[0].w`, the scale of the alpha test, is 1 (read, section 5).
3. The second normal map of `MicroRoughness` and of `Wet`; `fox3DFW_Lambert` (rare, in boots packs) still
   falls back to a plain material.
4. The winged man's robe (boots pack `k0602`, `fox3DFW_Constant_NDR`): two white robes (alpha 1, two-sided), each in a yellow
   hull (alpha 0.5) that is one-sided and wound the other way round (C, from the mesh). Such a hull shows only its far side, so a rim is
   left once the robe hides the rest by depth. PES's picture of this man on stadium 29 shows that: white with a yellow rim. We wrote no
   depth, and the whole hull lay over the robe. `pes_constant_blend` writes depth now. INF: that PES does so for every blended unlit
   mesh; its depth state itself is not read. OPEN: the order in which PES draws a man's blended meshes.
5. No PES picture of these very men in the walk-out exists; the goal pictures of the same teams (`pes-port-CutsceneFrames.md` 3) show hands, hair and skin of others.

## Glass (24-12-26)

`pes3DFW_Glass3` and `pes3DFW_Glass2` (four boots packs and one pair of gloves in this install): `godot/shaders/pes_glass.gdshader`, from `pes3dfw_glass3.ps`
(C). A tint (`Base_Tex_LIN`, not decoded) lit by the sun and the sky; over it the mirrored surroundings by Fresnel, 0.04 + 0.96 x 2^((-5.55 nv - 6.98) nv), and
the mask; coverage 1 - (1 - a)(1 - F)^2, premultiplied; sun highlight cos^(2^(12 - 11 x roughness)). APPROX: the mirror is Godot's of the same probe, so
`ReflectionIntensity`, the mask's colour and the desaturation are not followed. Glass2 differs only in the back face's normal in the part compared.
Seen on a man given the packs for the test; nobody in the matches at hand wears one. Not drawn: `pes3DFW_GlassColor` of the stadiums.

## 5. Cut-out edges (GuardedObjects)

What PES does with the alpha of a surface, read from its shaders and from the flags of the meshes in 4,964 packs:

| technique | PES | drawn before | now |
|---|---|---|---|
| lit (`fox3DDF_Blin` and its kin) with the test flag (0x80) | drops a pixel where alpha < `t15.w x cb0[0].w`, t15 being a tile of 8 x 8 pixels of the screen (C) | cut at 0.5: a hard line in the colour behind the transparent part, often white | against the tile |
| `fox3DFW_ConstantSRGB_NDR_Solid` | drops alpha 0 and nothing else, writes colour x alpha and alpha (C); 1,007 of 1,008 meshes carry the blend flag (0x10) (C) | cut at 0.5 | blended |
| the other unlit ones | never drop a pixel, write colour x alpha (C) | blended | the same |

- **The tile, read out of two captured frames (27-12-26):** a Bayer pattern whose alpha goes from 1 to 127 in 255, so whatever is half covered or more is solid. We had it from 2 to
  254, which tore holes into every soft edge: the ring under the referee, railings, hair. `cb0[0].w` is 1 for a mesh that is tested and 0 for one that is not.
- **Which mesh is tested how** is in its flags (`0x141736D50`, and the captures agree):

  | flags | PES | examples |
  |---|---|---|
  | 0x80 | against the pattern | men and what they wear, props |
  | 0x80 and 0x40 of the second byte | against a fixed 64/255 (another tile, the same number throughout) | a stadium's railings, benches, trees, the pitch's edge |
  | 0x10 on a lit technique | laid over what is behind by its alpha, as a decal | pipes painted for a tunnel's wall |
  | none | not at all | |

  Stadiums and props had been tested wherever the picture had any alpha, whatever the flags said.
- **The white rim is PES's too:** the referee's ring in that picture has it, broken up by the tile. It is the colour of the texture behind its transparent part.
- **Smoothing:** in that picture the dark squares are half mixed with the light ones. PES ends its frame with FXAA or a TAA of its own (`pes-re-lighting.md`, the chain after the
  tonemap); which one ran there is not known. Godot's FXAA gives that picture, its TAA smears the ring.

## Every technique a man's parts can have (26-12-26)

All 16,263 models of the install were read and their techniques held against the table in `pes_character.cpp`. Without an entry a part fell to Godot's own material, which
a night's exposure turns black. Added:

| technique | parts, packs | drawn with |
|---|---|---|
| `fox3DFW_ConstantSRGB`, `_UVScroll`, `fox3DFW_Constant` | 53 parts of about 40 packs, lit with 250 to 10,000,000 | `pes_glow_figure.gdshader`, added light where the mesh asks for it |
| `fox3DDF_GGX_UVScroll` | 31 of 12, whole figures | `pes_ggx_layered*.gdshader`: the picture moves by `UV0_Speed` a second |
| `fox3DFW_Lambert` | 2 of 1 | `pes_lambert.gdshader` |
| `pes3DDF_Blin`, the `_LNM` twins of Blin | 322 of 306 (hair ornaments), 19 of the common pack | `pes_blin*.gdshader` |

Seen in a match by night, stadium 54, teams 706 and 709, before and after: a chart and an outline that were black glow, a black figure is almost invisible as its pack has it.
INF: that these glows write depth is taken from `fox3DFW_ConstantSRGB_NDR`.

Still on Godot's own material, 1,470 parts: `pes3DDC_Hair2` (944, the shade under the hair of players made in PES's editor), cloth (`fox3DDF_Cloth*`, `pes3DDF_Cloth*`,
500, PES's own managers and generic people) and 26 single parts. Not looked at in a frame.
