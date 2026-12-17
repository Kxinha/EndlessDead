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

## Next
- menu + options + character skins/clothes, LAN multiplayer (10), third person others
- horde radius separate from geometry radius (1M), perf on low end, Windows export + VMs
- gable roofs, night windows, furniture, real firearm recordings (download in progress), credits file
