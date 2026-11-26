# Dumps class / bounds / materials for candidate environment assets.
import unreal
paths = [
 "/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01",
 "/Game/Megaplant_Library/Plant_Bracken_Fern/Plant_Bracken_Fern_01",
 "/Game/Megaplant_Library/Plant_Bulrush/Plant_Bulrush_01",
 "/Game/Fab/Realistic_Trees_Pack_of_2_Free/realistic_trees_pack_of_2_free/StaticMeshes",
 "/Game/Fab/Low_Poly_Trees_Free/low_poly_trees_free/StaticMeshes",
 "/Game/Fab/Megascans/3D",
]
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for p in paths:
    for ad in reg.get_assets_by_path(p, recursive=True):
        cls = str(ad.asset_class_path.asset_name)
        line = f"IRLINS {cls} {ad.package_name}"
        if cls in ("StaticMesh", "SkeletalMesh"):
            a = ad.get_asset()
            b = a.get_bounds()
            o, e = b.origin, b.box_extent
            line += f" | min=({o.x-e.x:.0f},{o.y-e.y:.0f},{o.z-e.z:.0f}) max=({o.x+e.x:.0f},{o.y+e.y:.0f},{o.z+e.z:.0f})"
            if cls == "StaticMesh":
                line += f" mats={len(a.static_materials)} tris={a.get_num_triangles(0)} nanite={a.get_editor_property('nanite_settings').enabled}"
            else:
                line += f" mats={len(a.materials)}"
        unreal.log(line)
# grass: sample a few + ground textures
for n in ("grass_01_01_mesh", "grass_03_05_mesh", "grass_06_02_mesh", "grass_09_04_mesh"):
    a = unreal.load_asset(f"/Game/PN_GrassLibrary/Meshes/grassMesh/{n}")
    b = a.get_bounds(); e = b.box_extent
    unreal.log(f"IRLINS grass {n} extent=({e.x:.0f},{e.y:.0f},{e.z:.0f}) originZ={b.origin.z:.0f} tris={a.get_num_triangles(0)} mat={a.static_materials[0].material_interface.get_path_name()}")
