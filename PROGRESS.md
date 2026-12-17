# Endless Dead — progress log (loop state)

Project: Godot 4.8 (GL Compatibility), real dir /mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Projetos/endless-dead,
symlink ~/Projects/endless-dead. Raw downloads: ../endless-dead-assets (dl, x, tex, snd).

## Architecture
- gen.gd: deterministic infinite world. 96 m chunks = city blocks, roads on every border. Biomes Downtown/City/Suburbs/Industrial/Forest/Farm.
- building.gd: near = full interior (walls, slabs, U stairs every floor, rooms, basements, roof access); far = box. Towers up to 30 floors.
- chunkb.gd + meshb.gd: chunk mesh built on WorkerThreadPool (world.gd streams, near ring 1 gets collision).
- horde.gd + shaders/horde.gdshader: per chunk MultiMesh of camera cards; position = f(home, phase, speed, clock), no CPU per frame.
  Atlas assets/horde_atlas.png baked by tools/bake_atlas.gd (Kenney retro chars, 5 kinds x 8 dirs x 8 frames).
- zombies.gd: active zombies near players (FOLLOW the same wander, CHASE, ROAM, DEAD), think 10 Hz, LOS + trail breadcrumbs,
  noise() pulls horde in. Nearest 40 get skinned Kenney models (zmodel.gd), others drawn by shaders/cards.gdshader.
- game.gd: gameplay root (sky/day-night, survival food/water, weapons, loot, HUD, ambience). main.gd = app root.
- sfx.gd: recorded CC0/CC-BY samples (tools/build_sfx.py -> assets/sfx + catalog.json), beds by place (street/indoor/basement), reverb.
- weapons.gd/items.gd: 5 melee + 6 guns (Quaternius CC0 models), loot.gd pickups per building floor.

## Test
- tests/check.gd: compile all scripts. tests/shot.sh (xvfb, isolated XDG) env SHOT_POS SHOT_YAW SHOT_PITCH SHOT_TOD SHOT_WEAPON SHOT_OUT.

## Done (run 1, 2026-12-17)
World, roads, buildings with interiors, horde 160-200k at view 6, active zombies, guns, loot, HUD, ambience.

## Done (run 1, later)
- menu.gd (title over live city "attract" game), options with presets Potato..Ultra(1M), ui.gd theme (Special Elite + Oswald fonts)
- outfit.gd/avatar.gd: body x face x top x legs composed from Kenney skins (4x9x9x9), preview, third person V
- net.gd LAN: UDP 47900 ENet + 47901 broadcast discovery, host authoritative zombies (zsnap 18 B/zombie @12 Hz),
  horde never sent (seed + clock), hkill/bkill/taken events. tests/net_test.sh (host+client xvfb) PASSED (client sees host + zombies).
- world.gd: horde-only ring (Lib.opt.hview) beyond building ring. Ultra = 836k horde measured.
- furniture (Kenney furniture kit) per floor with collision, gable roofs on houses, spawn inside a house with street cleared
- export: tools/export.sh -> build/linux, build/windows, build/windows32 (templates 4.8 sha512 verified on Samsung,
  symlinked into ~/.local/share/godot/export_templates and /tmp/ed-data). Windows x64 build TESTED in win11-ia VM:
  runs on ANGLE D3D11 WARP (no GPU) and draws the game. VM shut down after.
- test hooks: ED_AUTOSTART=solo|host|join:IP, ED_SHOT_AT, ED_SHOT_OUT, ED_GOD, ED_PRESET, ED_WINDOWED, ED_NETDBG
- git repo (local only, no remote yet)

## Done (run 2, 2026-12-17)
- real firearm recordings, 8 zombie kinds (screamer calls the horde, lurker, burnt, crawler), save/load world.json, rain
- blood moon horde night every 3rd day, compass, first run preset by GPU, launcher with software GL fallback
- win10-32 VM tested (Win32 WARP 9 fps Potato), shut down after
- custom Linux template (tools/build-linux-template.sh): buildroot SDK glibc 2.28, no SSE4 (0 SSE4 instrs). Export uses it.
  tests/distros.sh: all 11 PASS (debian11/12/13, ubuntu22/24, alma8/9, fedora43/45, tumbleweed, arch)
- drivable cars (car.gd): E near a street car, W/S/A/D, Space brake, F headlights, chase cam, runs zombies down
  (host side via melee "car"), crashes damage car hp, engine noise pulls zombies, LAN sync (car_drive/car_park rpc,
  late joiners get all cars), saved in world.json. Sounds qubodup engine loop CC-BY, looneybits start/doors CC0.
  tests: SHOT_DRIVE=s SHOT_STEER SHOT_LEAVE in shot.gd, DRIVE_AT=30 tests/net_test.sh (client saw host car)

- window openings + glass in houses/brick blocks, daylight fill indoors, empty spawn house, How to play screen, README
- v0.2 packages in build/dist (linux tar.gz + launcher, windows, windows32 zips). Win11 VM: game + car OK on WARP
  (Potato 14 fps). Launch GUI tests via schtasks /it (ssh session 0 has no window station: ANGLE window fails, hangs).

## Next
- house windows / lit windows at night, fuel?, car on remote avatars hidden (done flag 32)
- ask user before creating public GitHub/GitLab repos
