# 3D-Printed Parts

The 3D-printed dispenser mechanism in this project comes from the **[itohio/FishFeeder](https://github.com/itohio/FishFeeder)** project.

## Credit

- **Project:** [itohio/FishFeeder](https://github.com/itohio/FishFeeder)
- **Author:** [itohio](https://github.com/itohio)
- **License:** [MIT License](https://github.com/itohio/FishFeeder/blob/main/LICENSE)
- **Copyright:** Copyright © 2022 itohio
- **Design files:** [`parts/` on upstream](https://github.com/itohio/FishFeeder/tree/main/parts)

Thank you to itohio for publishing the dispenser design. The MIT license text is also included in [`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md).

## Upstream Files

The upstream `parts/` folder contains the printable STL files and the FreeCAD source:

| File | Description |
| --- | --- |
| `aqua-feeder-v2-adapter.stl` | Dispenser adapter |
| `aqua-feeder-v2-base.stl` | Base |
| `aqua-feeder-v2-container.stl` | Food container |
| `aqua-feeder-v2-gear.stl` | Gear |
| `aqua-feeder-v2-rail.stl` | Slotted rail |
| `aqua-feeder-v2.FCStd` | FreeCAD source file |

These files are **not copied into this repository**. Download them from the upstream `parts/` folder so you always get the latest version and the original license notice.

## Print Notes

- Print settings depend on your printer, filament, and the final part. Check the upstream repository and project photos for reference.
- Print the rail and gear with enough infill and dimensional accuracy so the mechanism moves smoothly without binding.
- Test-fit the servo horn and gear before final assembly.
- Sand or trim only after checking where the part interferes.
- The amount of food dispensed depends on food size, hole geometry, and rail stroke. Test with the actual food.

## Differences From Upstream

Upstream FishFeeder uses an **M5StickC** and TinyGo. This project uses an **ESP32 Dev Module** and an Arduino firmware, with a breadboard or perfboard setup. The printed dispenser parts are reused; the electronics mounting and firmware are specific to this repository.

## License

The 3D-print files are released under the MIT License by itohio. See [`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md) for the full notice.
