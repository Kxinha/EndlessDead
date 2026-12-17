# Endless Dead, progress

2026-12-17: the user rejected the 3D version ("o jogo nao e pra ser 3d"). Now 2D top down like MicroRPG,
Hotline Miami combat, Zomboid survival, safe spawn inside a house, working Esc menu with audio options.
The 3D version is kept at git tag v0.2-3d.

Project: Godot 4.8 GL Compatibility, /mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Projetos/endless-dead
(symlink ~/Projects/endless-dead). Raw downloads in ../endless-dead-assets (dl, x, tex, snd).

## Architecture (2D)
- gen.gd: grid world, 1 cell = 32 px = 0.5 m, chunk 64x64 cells, road on the west/north border. Levels: 0 street,
  -1 basements, 1.. floors. Houses (BSP rooms, kitchen/bath/bedroom/living), apartments/towers (corridor, flats,
  U stair shaft A/B halves swap up/down per level), warehouses, farms, forest. Doors, windows, furniture, containers.
- world.gd: chunk views for the shown level, grid queries (cell, slide, DDA ray), doors (push open, close, bash),
  looted containers, decals, broken windows. lv cache + door mask for speed.
- chunkview.gd: textured floors (ambientCG, world aligned), walls + LightOccluder2D, windows, stairs, Kenney furniture,
  doors, blood/bodies, roofs (unshaded, hidden for the building you are in).
- horde.gd + shaders/horde.gdshader: per chunk MultiMesh, position = f(home, phase, pack, clock), light_only.
- zombies.gd: active zombies (sight with LOS, hearing, BFS flow field, door bashing, bite windup, knockdown),
  drawn light_only so you only see what the survivor sees. Puppet mode for LAN guests.
- player.gd: movement, aim, Kenney poses, swing, vision PointLight2D + flashlight cone (Image textures; GradientTexture2D
  does NOT work as a light texture; the cone apex must be at the texture centre or shadows break).
- game.gd: combat (melee arc, hitscan guns with pierce, throw, execute, hitstop, combo), loot, survival, stairs,
  windows, light/day-night, camera look ahead, save/load (user://world.json v2).
- menu.gd: title, pause (Esc), options tabs Audio/Video/Game/Controls, survivor picker, LAN list + IP, help, credits.
- net.gd: ENet 47900 + discovery 47901, host runs zombies, zsnap 18 B/zombie @12 Hz, events for doors, loot, drops, windows.
- settings in user://settings2d.cfg (the 3D settings.cfg is ignored on purpose).

## Tests
- tools/fixinfer.sh: compile all scripts, fixes ":=" inference errors.
- tests/shot.sh (+ shot.gd): SHOT_POS=x,y|spawn|street|stairs SHOT_Z SHOT_TOD SHOT_WEAPON SHOT_FLASH SHOT_FIGHT SHOT_HVIEW.
- tests/mechanics.gd: 20 checks (spawn safety, search, punch/execute, throw/pick up, pistol, doors, bashing, window, save).
- tests/net_test.sh (TP=x,y to put both in a zombie street): client got the host's 46 zombies.
- tests/distros.sh: 11 distros in podman.
- Huge horde: ~450k after 40 s loading at hview 16, 220 active zombies in a crowd cost ~3.3 ms CPU.

## Next ideas
- zombies climbing windows, car driving in 2D, minimap (M), more melee sprites, music-free tension layers
- ask the user before creating public repos
