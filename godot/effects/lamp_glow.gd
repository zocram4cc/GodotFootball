extends RefCounted
## The glow of a stadium's lamps, from the entries of its effect_config.xml (PesEffects.placement): LightBillboard (a star on every lamp), Halo (light in
## the air before them), LensFlare. What the XML leaves out has PES's own value (its settings' constructors, 0x1419F9490 and the tables 0x1419FD3C0,
## 0x1419FD850, 0x1419FDCC0). Not here, as no stadium asks for it: more than one sprite a star, its gamma curve, random directions, useCamDir.

const Entries := preload("res://effects/effect_entries.gd")
const STAR := preload("res://effects/lamp_star.gdshader")
const HALO := preload("res://effects/lamp_halo.gdshader")
const FLARE := preload("res://effects/lamp_flare.gdshader")
const NO_HALO_BY_DAY: PackedInt32Array = [1, 7, 16, 22, 30, 38]  # in fine weather (0x141AC0CA0)
const NO_SUN_FLARE: PackedInt32Array = [39, 50, 63, 70]  # their lamps flare by day too (0x141AB52C0)
const CIRCLE_SCALES := 2.0  # the second sprite of a lamp keeps its first size: PES never changes it
const MOST_FLARE_ANGLE := PI / 2.0

## `to_sun`: the direction to the sun by day in fine weather, else zero.
static func build(parent: Node3D, library: PesLibrary, placed: Array, stadium_id: int, to_sun: Vector3) -> void:
	var fine_day := to_sun != Vector3.ZERO
	for entry in placed:
		var s: Dictionary = entry["setting"]
		match entry["type"]:
			"LightBillboard":
				_add_stars(parent, library, s, entry["lamps"])
			"Halo":
				if not (fine_day and stadium_id in NO_HALO_BY_DAY):
					_add_halo(parent, library, s)
			"LensFlare":
				_add_flare(parent, library, s, Vector3.ZERO if stadium_id in NO_SUN_FLARE else to_sun)

static func _number(s: Dictionary, id: String, otherwise: float, index := -1) -> float:
	var v := Entries.values(s, id, index)
	return otherwise if v.is_empty() else float(v[0])

static func _vector(s: Dictionary, id: String, otherwise: Vector3) -> Vector3:
	var v := Entries.values(s, id)
	return otherwise if v.is_empty() else Vector3(v[0], v[1], v[2])

static func _vector4(s: Dictionary, id: String, otherwise: Vector4, index := -1) -> Vector4:
	var v := Entries.values(s, id, index)
	return otherwise if v.is_empty() else Vector4(v[0], v[1], v[2], v[3])

static func _axes(s: Dictionary) -> Basis:
	var q := _vector4(s, "quat", Vector4(0, 0, 0, 1))
	return Basis(Quaternion(q.x, q.y, q.z, q.w).normalized())

static func _material(shader: Shader, library: PesLibrary, sampler: String, path: String) -> ShaderMaterial:
	var material := ShaderMaterial.new()
	material.shader = shader
	material.set_shader_parameter(sampler, library.load_texture(Entries.vfs_texture(path)))
	return material

static func _add(parent: Node3D, node: GeometryInstance3D, material: ShaderMaterial) -> void:
	node.material_override = material
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	node.extra_cull_margin = Entries.NEVER_CULLED_M
	parent.add_child(node)

static func _cone(s: Dictionary, curve: String, phi: float, theta: float, falloff: float) -> Vector4:
	return Vector4(cos(deg_to_rad(_number(s, curve + "Phi", phi)) / 2.0), cos(deg_to_rad(_number(s, curve + "Theta", theta)) / 2.0),
			_number(s, curve + "Falloff", falloff), 0.0)

static func _add_stars(parent: Node3D, library: PesLibrary, s: Dictionary, lamps: Dictionary) -> void:
	var places: PackedVector4Array = lamps["places"]
	if places.is_empty():
		return
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.use_custom_data = true
	multi.mesh = QuadMesh.new()
	multi.instance_count = places.size()
	for i in places.size():
		var p := places[i]
		var a: Vector4 = lamps["axes"][i]
		multi.set_instance_transform(i, Transform3D(Basis.from_scale(Vector3.ONE * p.w), Vector3(p.x, p.y, p.z)))
		multi.set_instance_custom_data(i, Color(a.x, a.y, a.z, a.w))
	var colours: Array[Vector4] = []
	for i in 4:
		colours.append(_vector4(s, "colors", Vector4.ONE, i))
	for sprite in 2:
		var material := _material(STAR, library, "sheet", Entries.text(s, "texturePath", sprite))
		if sprite == 0:
			material.set_shader_parameter("size_attenuation", _vector(s, "scaleAtt", Vector3(1, 0, 0)))
			material.set_shader_parameter("size_cone", _cone(s, "scale", 180.0, 0.0, 41.0))
			material.set_shader_parameter("size_range", Vector2(_number(s, "scaleMin", 5.0), _number(s, "scaleMax", 30.0)))
			material.set_shader_parameter("light_attenuation", _vector(s, "alphaAtt", Vector3(1, 0, 0)))
			material.set_shader_parameter("light_cone", _cone(s, "alpha", 120.0, 20.0, 24.0))
			material.set_shader_parameter("light_range", Vector2(_number(s, "alphaMin", 1.0), _number(s, "alphaMax", 1.0)))
			material.set_shader_parameter("turn", -deg_to_rad(_number(s, "rot", 93.0)))
			material.set_shader_parameter("probe_radius", 0.5)
		else:
			material.set_shader_parameter("size_range", Vector2.ONE * CIRCLE_SCALES)
			material.set_shader_parameter("light_range", Vector2.ONE)
			material.set_shader_parameter("probe_radius", 0.5 / CIRCLE_SCALES)
		material.set_shader_parameter("gain", _number(s, "intensity", 1.0) * _number(s, "alpha", 1.0))
		material.set_shader_parameter("colours", colours)
		var node := MultiMeshInstance3D.new()
		node.multimesh = multi
		_add(parent, node, material)

static func _add_halo(parent: Node3D, library: PesLibrary, s: Dictionary) -> void:
	var material := _material(HALO, library, "halo", Entries.text(s, "texturePath"))
	material.set_shader_parameter("pivot", _vector(s, "pivot", Vector3.ZERO))
	material.set_shader_parameter("size", _vector(s, "scale", Vector3.ONE))
	material.set_shader_parameter("axes", _axes(s))
	material.set_shader_parameter("place", _vector(s, "trans", Vector3.ZERO))
	material.set_shader_parameter("colour", _vector4(s, "color", Vector4.ONE))
	material.set_shader_parameter("upright", _number(s, "fixRotY", 0.0) != 0.0)
	material.set_shader_parameter("fade_angle", deg_to_rad(_number(s, "alphaAngle", 0.0)))
	material.set_shader_parameter("falloff", _number(s, "alphaFalloff", 0.0))
	var node := MeshInstance3D.new()
	node.mesh = QuadMesh.new()
	_add(parent, node, material)

static func _add_flare(parent: Node3D, library: PesLibrary, s: Dictionary, to_sun: Vector3) -> void:
	var count := int(_number(s, "layerNum", 0.0))
	if count == 0:
		return
	var tool := SurfaceTool.new()
	tool.begin(Mesh.PRIMITIVE_TRIANGLES)
	tool.set_custom_format(0, SurfaceTool.CUSTOM_RGBA_FLOAT)
	var corners := 0
	for i in count:
		var position := _number(s, "layerPosition", 0.0, i)
		var scale := _number(s, "layerScale", 0.0, i)
		var colour := _vector4(s, "layerColor", Vector4.ONE, i)
		var peak := maxf(colour.x, maxf(colour.y, colour.z))
		if position * scale == 0.0 or peak <= 0.0:
			continue
		var light := _number(s, "intensity", 1.0) / count * peak / pow(position * scale, 2.0)  # a large picture spreads the same light
		var turn := deg_to_rad(_number(s, "layerRotation", 0.0, i))
		for corner in 4:
			var across := corner % 2
			var down := corner / 2
			var uv := Entries.values(s, "layerUV%d" % corner, i)
			tool.set_color(Color(colour.x / peak, colour.y / peak, colour.z / peak))
			tool.set_custom(0, Color(position, light, turn, _number(s, "layerAutoRotation", 0.0, i)))
			tool.set_uv(Vector2(across, down) if uv.is_empty() else Vector2(uv[0], uv[1]))
			tool.add_vertex(Vector3(0.5 - across, 0.5 - down, 0.0) * scale)
		for corner in [0, 1, 2, 2, 1, 3]:
			tool.add_index(corners + corner)
		corners += 4
	if corners == 0:
		return
	var material := _material(FLARE, library, "ghosts", Entries.text(s, "texturePath", 0))
	var size := _vector(s, "scale", Vector3.ONE)
	material.set_shader_parameter("lamp", _vector(s, "trans", Vector3.ZERO))
	material.set_shader_parameter("axis", _axes(s).z)
	material.set_shader_parameter("to_sun", to_sun)
	material.set_shader_parameter("size", Vector2(size.x, size.y))
	material.set_shader_parameter("cone", Vector3(cos(clampf(deg_to_rad(_number(s, "innerAngle", 90.0)), 0.0, MOST_FLARE_ANGLE)),
			cos(clampf(deg_to_rad(_number(s, "outerAngle", 90.0)), 0.0, MOST_FLARE_ANGLE)), _number(s, "falloff", 1.0)))
	var node := MeshInstance3D.new()
	node.mesh = tool.commit()
	_add(parent, node, material)
