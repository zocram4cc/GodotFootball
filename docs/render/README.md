# How PES draws a match

Studies of PES's picture: the pitch and grass, the light, the colours, rain and effects, the kits, and how smoothly this project's version runs.

Most of them were written in October 2026 to make the project's earlier match scene look like PES's. That scene is gone: what they say about PES still holds,
and their comparisons with "GF" (that scene), their branches and tests are **history**. The two current reports are [the players' shadows](pes-render-PlanarShadow.md) and
[how smoothly it runs](pes-render-Smoothness.md), both of 25 December 2026. How today's match is lit: [the port's lighting](../ports/pes-port-Lighting.md).

For the data PES draws from, see the [overview of how PES does things](../re/README.md#stadium-pitch-grass-light-and-weather), above all
[light, weather and picture processing](../re/pes-re-lighting.md) and [the pitch and grass](../re/pes-re-pitch-grass.md).

## Pitch and grass

PES draws the pitch as a flat surface with its own lines and scratches, and lays blades of grass on top of it.

- [the pitch material compared with PES's](pes-render-PitchMaterial.md)
- [the grass blades](pes-render-TurfFins.md), [where they are placed](pes-render-TurfPlacer.md), [the mask that shapes them](pes-render-TurfMask.md)
- [why our dark grass came out too bright](pes-render-DarkTurf.md), [what was left of the difference in brightness](pes-render-LumaResidual.md)
- [fog on the pitch](pes-pitch-PitchV7.md)

## Sun, sky and lamps

Each stadium has its own light rig; the sun stands where the date and the place put it, and the sky gives its share of the light.

- [the match light rig](pes-render-b2lighting.md)
- [the strength of PES's sun](pes-render-sun-radiance.md), [bringing our sun to it](pes-render-SunPort.md)
- [the light from the sky](pes-render-SkyAmbient.md)

## Shadows

The players' shadows on the grass under the lamps are a shadow of their own, drawn into the grass.

- [the players' shadows on the grass](pes-render-PlanarShadow.md)

## Brightness and colour

PES measures the brightness of part of the picture and sets the exposure by it, then applies a short colour step without a film-like curve.

- [which colour steps a match really uses](pes-render-grading-lut.md), [the path the picture takes](pes-render-ComposePath.md)
- [bringing our colour steps to PES's](pes-render-GradePort.md), [tone mapping and picture effects](pes-render-b3post.md)
- [white balance](pes-render-TurfColour.md), [how the exposure is measured](pes-render-Lacc.md), [brightness matched on one camera](pes-exposure-ExposureMatch.md)

## Effects and weather

- [particles and effects](pes-render-B7Effects.md), [fitting them into the scene](pes-render-EffectsBinding.md)
- [five smaller questions about PES's rendering](pes-render-Static.md)

## Kits and materials

- [the materials of players and kits](pes-render-b5materials.md), [two kits compared with PES](pes-kit-compare-b5.md)

## Camera

- [the Dynamic Wide match camera](pes-render-camera.md)

## Speed

- [how smoothly it runs, how it is measured, what is open](pes-render-Smoothness.md)

## Surveys and audits

- [what was open in the render work](pes-render-Survey.md)
- [an audit of the light and picture ports](pes-render-PortAudit4.md)
