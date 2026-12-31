extends SceneTree

# Run from repository root with godot --headless --script tests/import.gd.
func _initialize():
    var gltf = GLTFDocument.new()
    var state = GLTFState.new()
    var error = gltf.append_from_file("public/v1/fugu.glb", state)
    if error != OK:
        push_error(error_string(error))
        quit(1)
        return
    var scene = gltf.generate_scene(state)
    var players = scene.find_children("*", "AnimationPlayer", true, false)
    if players.is_empty() or state.get_meshes().size() != 7:
        push_error("missing animations or articulated parts")
        quit(1)
        return
    var player = players[0]
    print("Imported seven meshes. Clips: ", player.get_animation_list())
    for clip in ["Swim", "Puff", "Blink", "Sleep", "Turn"]:
        if not player.has_animation(clip) or player.get_animation(clip).get_track_count() < 2:
            push_error("Invalid clip " + clip)
            quit(1)
            return
    scene.free()
    quit(0)
