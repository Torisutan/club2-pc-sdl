# What the game asks of the renderer

The list for the OpenGL renderer (Phase 2). Recorded with a `d3d9.dll` beside the program that notes each call, in the six scenarios and the 27 drives of
the sweep, then compared with what the source can set. Not run: films, race editor, replay, flag and bomb races, network. They draw through the
same functions (`gfxRenderState`, `vgl`, `gfxGeometry`, `gfxDrawRect`), so they can add combinations, but no new kinds.

The device is made with hardware vertex processing, a back buffer with 8 bits of alpha, depth 24 and stencil 8, no multisampling.

## Draws

| From | Vertices | Primitives |
|---|---|---|
| `gfxGeometry::Draw` | position, normal, texture (also without texture, and with a colour in place of the normal) | indexed strips, few lists, 16 bit indices |
| the same, city | position, one or two texture coordinates; the colour in a second stream (`gfxCpvBuffer`) with its own offset for each instance | indexed strips |
| the same, reflecting cars | position, normal, texture, with a vertex program | indexed strips |
| `gfxGeometry::DrawSkinned` | position, colour (the bone), normal, texture | indexed strips; up to 26 bones seen, 3 registers each |
| `vglEnd` | position, colour, texture; two buffers of 1024 vertices, filled in turn | lines, line strips, triangles, strips, fans |
| `gfxDrawRect`, `gfxPipeline::BlitText`, `gfxPipeline::Blit2D`, `gfxCopyFrameToScreen` | on the screen: position with 1/w, colour, specular, texture | strips of 4 |
| `gfxDrawSprites` | on the screen: position with 1/w, colour, texture | indexed lists |
| `DrawPrimitive` (`glows.cpp`) | position, colour, two texture coordinates | strip of 4 |

Colours are in the order blue, green, red, alpha. Smooth shading and filled triangles always.

## How a pixel is made

Without a pixel program only the first stage does something, with one exception:

- texture × colour, or only the colour if there is no texture;
- the colour is that of the vertex or of the light, or a constant (`gfxRenderState::SetColor`) for colour and alpha, each on its own;
- `gfxCopyFrameToScreen` takes the alpha of the colour alone;
- the glow over the whole screen (`glows.cpp`) has a second stage: colour from the first, alpha from the second texture.

Texture coordinates of the first stage can go through a 2D matrix (`SetTexTransform(0, 2, ..)`); the shields of cars and the bangers ask for a projected one
(`SetTexTransform(0, 3, true, ..)`).

Then alpha test, fog, blending.

- **Alpha test:** switched together with blending (`SetAlphaBlend`), off only when blending is. Less, greater, not equal, greater or equal, always; any reference from 0 to 255.
  The core profile has none: the program discards.
- **Fog:** linear, for each vertex, from the depth in the eye's space (not the distance). Vertices that are on the screen already take it from the alpha of their
  specular colour instead: the game fills in 255, no fog.
- **Light:** up to four directional lights, no specular, no colour in the vertices: material diffuse × sum of the lights, plus material ambient × ambient.
  Normals are not normalised after the world matrix. The fourth light belongs to the fixed function only.

## The nine programs

| Name | Does |
|---|---|
| `LitSkinned` | one bone, its index in the colour; three lights plus ambient, times material; fog |
| `LitSkinned3` | the same with three bones and two weights, the normal by the first bone. Never seen in use |
| `CubeMapFresnel` | three lights, fog; the direction of the reflection in the eye's space for the second texture; the strength of the reflection from the normal: (1 - z), scaled, squared, limited |
| `Fresnel` (pixel) | texture × colour + strength × reflection, alpha of texture × colour |
| `FresnelHeadlights` | `CubeMapFresnel` with two more texture coordinates, by two matrices from the eye's space: mask and light of the headlights; the strength is not scaled |
| `ProjectedMaskCar` (pixel) | (texture × colour + strength × reflection) × (mask + mask alpha × light) × 4, alpha of the texture |
| `ProjectedMask` (pixel) | texture × colour × (mask + mask alpha × light) × 4, alpha of texture × colour |
| `ProjectedMaskWindows` (pixel) | as before, with the second texture (lit windows) blended by the alpha of the first, alpha of the colour |
| `ProjectedMaskDetailMap` (pixel) | as `ProjectedMask`, times a detail texture |

The pixel programs of the city run with the fixed function for the vertices, where the coordinates of mask, light and detail are made from the position in
the eye's space: mask with three components, light projected, detail with two. Pixel programs of version 1.1 limit each colour that leaves the vertex
program to 0 to 1, and the factor 4 comes last.

With OpenGL 3.3 all of them always work. What the game does without them leaves: `gfxHasPixelShaders`, `gfxMaxTextures`, `gfxHardwareOnly`, `HasHeadlightShaders` and the other
branch at each place that asks for them.

## Blending

| Source, destination | Set of `SetBlendSet` |
|---|---|
| source alpha, 1 - source alpha | 0 |
| source alpha, one | 2 |
| source alpha, zero | 3 |
| one, one | 7 |
| destination alpha, 1 - destination alpha | 9 |
| destination alpha, one | 11 |
| one, source alpha | 12 |
| one, zero | 14 |

Added, or destination - source for shadows (`SetBlendOp`) with one, one. The alpha of the screen is read by 9 and 11 and written alone by the map, the glows and the rear view
mirror: every target needs alpha, and `SetColorWrite` colour and alpha apart.

- **Depth:** less or equal, greater or equal, always; with and without writing. `mcspotlight.cpp`, the beam of the police helicopter, uses greater or equal with reversed culling.
- **Culling:** none, clockwise, counterclockwise.
- **Stencil:** only the shadows of `edgemodel.c`: count up and down with the colours off, then a rectangle where it is at least 1.
- **Scissor:** set with each viewport, but the test is never switched on.

## Textures

| Format | Use |
|---|---|
| DXT1, DXT5, with and without mipmaps | nearly all; 4866 of the 5845 `.tex` files |
| A8R8G8B8 | 663 files with 16 or 256 colours and alpha, turned into it while loading; 149 with full colour; targets |
| X8R8G8B8 | 166 files with 256 colours without alpha and one in grey, turned into it while loading; films; the cube |
| A1R5G5B5 | the built-in font, one in each run |

No file has DXT3, 16 bits, or a size that is not a power of two. Six files are empty, 0 × 0.

- **Sampling:** repeat or clamp for each direction; nearest or linear; mipmaps nearest or linear; no anisotropy. The detail texture has a bias for the mipmaps.
- **Targets:** the frame (two of the size of the screen, for blending with the frame before, if the effects over the full screen are on), 128, 64 and 32 for the glow,
  512 × 512 and 1024 × 512 with their own depth and 256 × 128 without in the front end, and a cube of 128 whose six sides are drawn anew while driving.
- **Copies:** a picture from memory to the screen (`CopyBitmap`), the screen to memory (screenshots).
- **Brightness:** the ramp of the screen (`SetGammaRamp`), which changes the whole desktop: becomes part of the last copy to the window.

## Where OpenGL differs

- Depth in clip space is 0 to 1 in the game's matrices and -1 to 1 in OpenGL: the vertex program makes z = 2z - w. The matrices stay, other code reads them.
- The centre of a pixel is at .5, not at 0: whatever is on the screen moves by half a pixel. `Blit2D` and others subtract 0.5 already.
- Rows count from the bottom: targets are drawn upside down and the culling turned round, so that textures made this way look like those from files.
- Nothing is lost when the window changes: `gfxCreate..`, the list of resources, `Reset` and the second copy of each texture leave.
- Creating a Direct3D 9 device sets the x87 to single precision. The libraries of MSVC depend on it: without it battle and checkpoint differ from retail.
  `gfxPipeline::BeginGfx` sets it now.

What cost time or pictures on the way: drivers take long over a changed sampler (16 ms a frame against 7 with one sampler for each combination, which are
only bound). Mapping a buffer for each piece keeps the driver of NVIDIA from working in its own thread, `glBufferSubData` does not.
That thread is also why the context has to be destroyed before the program ends: without it the end takes 5 seconds. Each side of the cube map needs its own depth, because the objects are drawn in a second pass without clearing.

Beyond OpenGL 3.1 or OpenGL ES 3.0 nothing of this is needed, except DXT textures, which are an extension everywhere.
