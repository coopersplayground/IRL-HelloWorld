# Generates the project's base materials. Run headless:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=Tools/make_materials.py
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/Materials"


def new_material(name):
    path = f"{DIR}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return tools.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())


def expr(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def const(mat, value, x, y):
    c = expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", value)
    return c


def finish(mat):
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log(f"IRLMAT saved {mat.get_path_name()}")


# --- Terrain: vertex colour (grass/sand/rock from C++) x two-scale texture detail
m = new_material("M_Terrain")
tex = unreal.load_asset("/Engine/StarterContent/Textures/T_ground_Moss_D")
vc = expr(m, unreal.MaterialExpressionVertexColor, -900, 0)
detail = None
for i, tiling in enumerate((1.0, 0.11)):
    uv = expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 200 + i * 250)
    uv.set_editor_property("u_tiling", tiling)
    uv.set_editor_property("v_tiling", tiling)
    ts = expr(m, unreal.MaterialExpressionTextureSample, -1150, 200 + i * 250)
    ts.set_editor_property("texture", tex)
    MEL.connect_material_expressions(uv, "", ts, "UVs")
    ds = expr(m, unreal.MaterialExpressionDesaturation, -900, 200 + i * 250)
    MEL.connect_material_expressions(ts, "RGB", ds, "")
    if detail is None:
        detail = ds
    else:
        add = expr(m, unreal.MaterialExpressionAdd, -700, 300)
        MEL.connect_material_expressions(detail, "", add, "A")
        MEL.connect_material_expressions(ds, "", add, "B")
        detail = add
gain = expr(m, unreal.MaterialExpressionScalarParameter, -700, 500)
gain.set_editor_property("parameter_name", "DetailGain")
gain.set_editor_property("default_value", 2.0)
scaled = expr(m, unreal.MaterialExpressionMultiply, -500, 300)
MEL.connect_material_expressions(detail, "", scaled, "A")
MEL.connect_material_expressions(gain, "", scaled, "B")
biased = expr(m, unreal.MaterialExpressionAdd, -350, 300)
MEL.connect_material_expressions(scaled, "", biased, "A")
MEL.connect_material_expressions(const(m, 0.45, -500, 450), "", biased, "B")
base = expr(m, unreal.MaterialExpressionMultiply, -200, 0)
MEL.connect_material_expressions(vc, "", base, "A")
MEL.connect_material_expressions(biased, "", base, "B")
MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(const(m, 0.92, -200, 300), "", unreal.MaterialProperty.MP_ROUGHNESS)
finish(m)

# --- Props: flat colour + roughness, tinted per instance from C++
m = new_material("M_Prop")
col = expr(m, unreal.MaterialExpressionVectorParameter, -400, 0)
col.set_editor_property("parameter_name", "Color")
col.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
rough = expr(m, unreal.MaterialExpressionScalarParameter, -400, 250)
rough.set_editor_property("parameter_name", "Roughness")
rough.set_editor_property("default_value", 0.85)
MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
finish(m)

# --- Water: dark, glossy, opaque sheet (sky reflections do the work)
m = new_material("M_Water")
wc = expr(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
wc.set_editor_property("constant", unreal.LinearColor(0.01, 0.06, 0.09, 1.0))
MEL.connect_material_property(wc, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(const(m, 0.06, -400, 200), "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(const(m, 0.6, -400, 300), "", unreal.MaterialProperty.MP_SPECULAR)
finish(m)
