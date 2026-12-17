# Endless Dead

Top down co-op zombie survival in an infinite procedural town. Hotline style fights, Zomboid style survival.
Made with Godot 4.8 (Compatibility renderer), runs on old PCs.

- You wake up inside your house, doors shut, nobody around. Then you have to go out.
- Infinite town: suburbs with houses and basements, apartment blocks, downtown towers up to 30 floors,
  warehouses, farms and forest. Every building can be entered, every floor has rooms, furniture and loot.
- Fast and deadly fights: mouse aim, one or two hits kill, punches and doors knock zombies down, Space finishes them,
  right click throws what you hold. Guns are loud and the street hears them.
- You only see what your survivor sees: walls block sight, night is dark, the flashlight is a cone.
- Hordes roam the streets (up to about 1,000,000 with the Huge horde option). Walkers, runners, brutes,
  giant mutants, screamers that call the horde, small fast lurkers in basements and burnt ones.
- Search kitchens, beds, crates and tables. Eat, drink, bandage. Climb through windows, zombies break doors.
- LAN co-op up to 10 players. Save and continue your world.
- Only real recorded sounds.

## Download

Get the latest release from [GitHub](https://github.com/Kxinha/EndlessDead/releases/latest) or [GitLab](https://gitlab.com/kxinha/EndlessDead/-/releases).

| You want | Command |
|---|---|
| Linux, one line | `curl -L https://github.com/Kxinha/EndlessDead/releases/latest/download/EndlessDead-linux.tar.gz \| tar xz && linux/EndlessDead.sh` |
| Windows 64 bit | download `EndlessDead-windows.zip`, unzip, run `EndlessDead.exe` |
| Windows 32 bit / very old PC | download `EndlessDead-windows32.zip`, unzip, run `EndlessDead.exe` |

## Play

| You want | Do |
|---|---|
| Linux | run `EndlessDead.sh` (falls back to software OpenGL if the GPU driver is broken) |
| Windows 64 bit | run `EndlessDead.exe` from the `windows` folder |
| Windows 32 bit / very old PC | run `EndlessDead.exe` from the `windows32` folder, Options > Video > Horde size Small |
| LAN game | one player presses *Host LAN game*, the others press *Join LAN game* or type the host IP (UDP 47900 and 47901) |

Esc opens the menu at any time (resume, options with audio sliders, how to play, save and quit).

## Controls

WASD move, mouse aim, left click attack or shoot, right click throw or pick up, Space finish a downed zombie,
E take / search (hold) / doors / windows, R reload, Shift run, Ctrl sneak, F flashlight, 1 eat, 2 drink,
3 bandage, 4 first aid kit, Tab backpack, mouse wheel zoom, F3 debug.

## Build and test

```
tools/export.sh                 # Linux, Windows x64 and Windows x86_32 into build/
tools/build-linux-template.sh   # old-PC Linux template (glibc 2.28, SSE2), podman
tests/shot.sh                   # isolated scenario screenshot (env SHOT_POS, SHOT_Z, SHOT_TOD, SHOT_FIGHT ...)
tests/mechanics.gd              # 21 gameplay checks, tests/net_test.sh LAN, tests/distros.sh distro matrix
```

Art, sound and font credits are in CREDITS.txt (CC0, CC-BY, OFL, Apache).

## License

Code GPL 3.0 (LICENSE). Assets keep their own licenses, listed in CREDITS.txt.
