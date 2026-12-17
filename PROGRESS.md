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

## Next
- CPU: llvmpipe proc_ms is high (232 ms at Ultra) but instrumented parts are <1 ms: find the real cost (AnimationPlayers? hud?)
- house windows / night lit windows, more zombie variety (Male City Zombie realistic model, crawler), mutant behaviour
- real firearm recordings (the-free-firearm-sound-library download stalled, retry) + reload sounds
- save/load solo progress, cars drivable?, weather visuals (rain particles), test win10-32 VM + podman distros
- ask user before creating public GitHub/GitLab repos
