## Infinite chunk streaming. Static geometry is generated on worker threads.
extends Node3D

const Gen := preload("res://scripts/gen.gd")
const ChunkB := preload("res://scripts/chunkb.gd")
const Horde := preload("res://scripts/horde.gd")
const Props := preload("res://scripts/props.gd")

var g: Gen
var chunks := {}          # Vector2i -> {node, level, desc, job}
var jobs := {}            # task id -> [key, level, result holder]
var focus := Vector3.ZERO
var view := 6
var hview := 10           # horde-only radius (can be much bigger than view)
var near_r := 1
var max_jobs := 3
var horde: Node3D
var props := Props.new()
var built_count := 0

func setup(seed_i: int) -> void:
	g = Gen.new(seed_i)
	view = int(Lib.opt.view)
	hview = max(view, int(Lib.opt.hview))
	max_jobs = clamp(OS.get_processor_count() / 2, 1, 6)
	horde = Horde.new()
	horde.name = "Horde"
	add_child(horde)
	horde.setup(g)

func key_of(p: Vector3) -> Vector2i:
	return Vector2i(floori(p.x / Gen.CS), floori(p.z / Gen.CS))

var prof := {"fin": 0.0, "sch": 0.0}
func _process(_dt: float) -> void:
	if g == null:
		return
	var t0 := Time.get_ticks_usec()
	_finish_jobs()
	var t1 := Time.get_ticks_usec()
	_schedule()
	var t2 := Time.get_ticks_usec()
	prof.fin = lerp(float(prof.fin), float(t1 - t0), 0.05)
	prof.sch = lerp(float(prof.sch), float(t2 - t1), 0.05)

func _schedule() -> void:
	var fc := key_of(focus)
	# drop chunks far away
	for k in chunks.keys():
		var d: Vector2i = k - fc
		if max(abs(d.x), abs(d.y)) > hview + 1:
			var c: Dictionary = chunks[k]
			if c.job == -1:
				if c.node:
					c.node.queue_free()
				horde.drop(k)
				chunks.erase(k)
	if jobs.size() >= max_jobs:
		return
	# best missing or wrong level chunk, nearest first
	var best := Vector2i(1 << 30, 0)
	var best_d := 1e9
	var best_l := 0
	for dz in range(-hview, hview + 1):
		for dx in range(-hview, hview + 1):
			var d2 := dx * dx + dz * dz
			if d2 > (hview + 0.5) * (hview + 0.5):
				continue
			var k := fc + Vector2i(dx, dz)
			var want := 1 if max(abs(dx), abs(dz)) <= near_r else (0 if d2 <= (view + 0.5) * (view + 0.5) else 2)
			var c = chunks.get(k)
			if c != null and (c.level == want or c.job != -1):
				continue
			if c != null and want == 2 and c.level != -1:
				# geometry no longer needed, the horde stays
				if c.node:
					c.node.queue_free()
					c.node = null
				c.level = 2
				continue
			var d := float(d2) - (100.0 if want == 1 else 0.0) + (400.0 if want == 2 else 0.0)
			if d < best_d:
				best_d = d
				best = k
				best_l = want
	if best.x == 1 << 30:
		return
	var holder := {}
	var c = chunks.get(best)
	if c == null:
		c = {"node": null, "level": -1, "desc": null, "job": -1}
		chunks[best] = c
	var kk := best
	var lv := best_l
	var gg := g
	var tid := WorkerThreadPool.add_task(func():
		var desc := gg.chunk(kk.x, kk.y)
		holder["desc"] = desc
		if lv != 2:
			var mb = ChunkB.build(gg, desc, lv == 1)
			mb.prepare(int(Lib.opt.normalmaps) == 1)
			holder["mb"] = mb
		holder["horde"] = Horde.make_buffer(gg, desc)
	)
	c.job = tid
	jobs[tid] = [best, best_l, holder]

func _finish_jobs() -> void:
	var t0 := Time.get_ticks_usec()
	for tid in jobs.keys():
		if not WorkerThreadPool.is_task_completed(tid):
			continue
		WorkerThreadPool.wait_for_task_completion(tid)
		var j: Array = jobs[tid]
		jobs.erase(tid)
		var k: Vector2i = j[0]
		var c = chunks.get(k)
		if c == null:
			continue
		c.job = -1
		var h: Dictionary = j[2]
		if j[1] == 2:
			if c.node:
				c.node.queue_free()
				c.node = null
			c.level = 2
			c.desc = h.desc
			if not horde.has(k):
				horde.add(k, h.horde)
			continue
		var node := Node3D.new()
		node.name = "C%d_%d" % [k.x, k.y]
		var mb = h.mb
		var mi := MeshInstance3D.new()
		mi.mesh = mb.commit(int(Lib.opt.normalmaps) == 1)
		node.add_child(mi)
		var body: StaticBody3D = mb.make_body()
		if body:
			node.add_child(body)
		props.populate(node, h.desc, j[1] == 1)
		props.furnish(node, mb.furn)
		add_child(node)
		if c.node:
			c.node.queue_free()
		c.node = node
		c.level = j[1]
		c.desc = h.desc
		if not horde.has(k):
			horde.add(k, h.horde)
		built_count += 1
		if Time.get_ticks_usec() - t0 > 6000:
			break

func geometry_ready() -> bool:
	return jobs.is_empty()

func is_ready_at(p: Vector3) -> bool:
	var c = chunks.get(key_of(p))
	return c != null and c.level == 1 and c.job == -1

func desc_at(p: Vector3):
	var c = chunks.get(key_of(p))
	return c.desc if c != null else null
