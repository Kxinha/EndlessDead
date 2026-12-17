# Endless Dead

Co-op zombie survival in an infinite procedural city. Made with Godot 4.8 (Compatibility renderer), runs on old PCs.

- Infinite world: downtown towers up to 30 floors, apartment blocks, suburbs, industrial zones, forest and farmland.
  Every building can be entered: stairs on every floor, rooms, furniture, loot, houses with basements and windows.
- Up to about 1,000,000 zombies on screen (Ultra preset). The far horde is drawn by the GPU only, the zombies near you
  hear noise, follow you through doors and up stairs. Walkers, runners, brutes, giant mutants, screamers that call
  the horde, small fast lurkers and burnt ones.
- Drivable cars, 5 melee weapons, 6 guns, hunger, thirst, stamina, day and night, rain, a blood moon every third night.
- LAN co-op for up to 10 players, the host shares their world. Save and continue your world.
- Survivor creator: 4 bodies, 9 faces, 9 tops, 9 trousers.
- Only real recorded sounds (guns, zombies, footsteps per surface, doors, cars, rain, birds, crickets, dark ambiences).

## Play

| You want | Do |
|---|---|
| Linux | run `EndlessDead.sh` (falls back to software OpenGL if the GPU driver is broken) |
| Windows 64 bit | run `EndlessDead.exe` from the `windows` folder |
| Windows 32 bit / very old PC | run `EndlessDead.exe` from the `windows32` folder and pick the Potato preset |
| LAN game | one player presses *Host LAN game*, the others press *Join LAN game* (UDP 47900 and 47901) |

Controls are in the menu under *How to play*.

## Tested

- Linux, 11 distros in containers on software rendering: Debian 11, 12, 13, Ubuntu 22.04, 24.04, AlmaLinux 8, 9,
  Fedora 43, 45, openSUSE Tumbleweed, Arch. The Linux build needs glibc 2.28 or newer and only SSE2.
- Windows 11 x64 and Windows 10 32 bit virtual machines without a GPU (WARP).
- Two players over LAN (host and guest see each other, the zombies and the cars in sync).

## Build

```
tools/export.sh                 # Linux, Windows x64 and Windows x86_32 into build/
tools/build-linux-template.sh   # rebuild the old-PC Linux template (podman)
tests/shot.sh                   # isolated screenshot test, tests/net_test.sh LAN test, tests/distros.sh distro matrix
```

Art, sound and font credits are in CREDITS.txt (all CC0, CC-BY, OFL or Apache).
