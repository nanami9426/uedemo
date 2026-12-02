"""UE 编辑器工具。修正 IK 重定向后丢失 FBX 根骨骼单位的动作。

在 UE 的 Python 控制台中，对新烘焙的目标动作目录运行：
    from character_animation import restore_retarget_units
    restore_retarget_units("/Game/Characters/Char_02/Char_02_Player/char_02",
                           "/Game/Characters/Char_02/Char_02_Player/Animation")

适用于根骨骼带正均匀缩放、骨盆是其唯一直系子骨骼的 FBX。
仅处理所选网格骨架上的 AnimSequence，不更改源骨架、曲线或其他骨骼轨道。
"""

import math

import unreal


def _uniform(scale, expected):
    return all(math.isclose(v, expected, rel_tol=1e-4, abs_tol=1e-5)
               for v in (scale.x, scale.y, scale.z))


def _restore_sequence(sequence, mesh, root, pelvis, factor):
    options = unreal.AnimPoseEvaluationOptions()
    options.optional_skeletal_mesh = mesh
    options.should_retarget = False
    options.evaluation_type = unreal.AnimDataEvalType.RAW
    local = unreal.AnimPoseSpaces.LOCAL
    bone_pose = unreal.AnimPoseExtensions.get_bone_pose
    first = sequence.get_anim_pose_at_time(0, options)
    if _uniform(bone_pose(first, root, local).scale3d, factor):
        return False

    # FK tracks below the pelvis already use the FBX's local units. Restore
    # scale at the root and compensate the pelvis translation exactly once.
    additive = sequence.get_editor_property("additive_anim_type")
    is_additive = additive != unreal.AdditiveAnimationType.AAT_NONE
    if is_additive:
        sequence.set_editor_property("additive_anim_type", unreal.AdditiveAnimationType.AAT_NONE)
    try:
        count = sequence.data_model_interface.get_number_of_keys()
        roots, hips = [], []
        for frame in range(count):
            time = sequence.get_play_length() * frame / max(1, count - 1)
            pose = sequence.get_anim_pose_at_time(time, options)
            roots.append(bone_pose(pose, root, local))
            hips.append(bone_pose(pose, pelvis, local))
        if not roots or not all(_uniform(t.scale3d, 1.0) for t in roots):
            raise ValueError(f"{sequence.get_name()} 的根缩放不符合单位丢失的特征。")

        controller = sequence.controller
        controller.open_bracket("Restore retargeted FBX root units", False)
        try:
            root_ok = controller.set_bone_track_keys(
                root, [t.translation for t in roots], [t.rotation for t in roots],
                [t.scale3d * factor for t in roots], False)
            hip_ok = controller.set_bone_track_keys(
                pelvis, [t.translation / factor for t in hips], [t.rotation for t in hips],
                [t.scale3d for t in hips], False)
            if not (root_ok and hip_ok):
                raise RuntimeError(f"{sequence.get_name()} 的根或骨盆轨道写入失败。")
        finally:
            controller.close_bracket(False)
    finally:
        if is_additive:
            sequence.set_editor_property("additive_anim_type", additive)
    return True


def restore_retarget_units(mesh_path, animation_folder, pelvis="Hips"):
    """保存修正过的动作，返回其资产路径。已使用正确单位的动作会跳过。"""
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise ValueError(f"找不到骨骼网格体 {mesh_path}")
    if not unreal.EditorAssetLibrary.does_directory_exist(animation_folder):
        raise ValueError(f"找不到动作目录 {animation_folder}")
    modifier = unreal.SkeletonModifier()
    modifier.set_skeletal_mesh(mesh)
    bones = list(modifier.get_all_bone_names())
    root = bones[0]
    scale = modifier.get_bone_transform(root, False).scale3d
    if _uniform(scale, 1.0):
        return []
    children = [str(b) for b in bones[1:] if modifier.get_parent_name(b) == root]
    if scale.x <= 0 or not _uniform(scale, scale.x) or children != [pelvis]:
        raise ValueError(f"{mesh_path} 的根缩放或骨盆层级不适用此修正。")

    updated = []
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for entry in registry.get_assets_by_path(animation_folder, recursive=True):
        if str(entry.asset_class_path.asset_name) != "AnimSequence":
            continue
        sequence = entry.get_asset()
        if sequence.get_editor_property("skeleton") == mesh.skeleton and _restore_sequence(
                sequence, mesh, root, pelvis, scale.x):
            if not unreal.EditorAssetLibrary.save_loaded_asset(sequence, False):
                raise RuntimeError(f"保存失败：{sequence.get_path_name()}")
            updated.append(sequence.get_path_name())
    return updated
