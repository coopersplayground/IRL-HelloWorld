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


# --- Terrain: scanned ground albedo + normal, tinted by vertex colour (grass/sand/rock from C++)
m = new_material("M_Terrain")
GT = "/Game/PN_GrassLibrary/Textures/LandscapeTextures/ground_I"
alb = unreal.load_asset(GT + "_albedo")
nrm = unreal.load_asset(GT + "_normal")
vc = expr(m, unreal.MaterialExpressionVertexColor, -900, 0)
uv = expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 200)
ts = expr(m, unreal.MaterialExpressionTextureSample, -1150, 200)
ts.set_editor_property("texture", alb)
MEL.connect_material_expressions(uv, "", ts, "UVs")
# second, much larger sample breaks up visible tiling
uv2 = expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 450)
uv2.set_editor_property("u_tiling", 0.13)
uv2.set_editor_property("v_tiling", 0.13)
ts2 = expr(m, unreal.MaterialExpressionTextureSample, -1150, 450)
ts2.set_editor_property("texture", alb)
MEL.connect_material_expressions(uv2, "", ts2, "UVs")
ds2 = expr(m, unreal.MaterialExpressionDesaturation, -900, 450)
MEL.connect_material_expressions(ts2, "RGB", ds2, "")
macro = expr(m, unreal.MaterialExpressionAdd, -700, 450)
MEL.connect_material_expressions(ds2, "", macro, "A")
MEL.connect_material_expressions(const(m, 0.6, -900, 600), "", macro, "B")
ds = expr(m, unreal.MaterialExpressionDesaturation, -900, 200)
MEL.connect_material_expressions(ts, "RGB", ds, "")
gain = expr(m, unreal.MaterialExpressionScalarParameter, -900, 320)
gain.set_editor_property("parameter_name", "DetailGain")
gain.set_editor_property("default_value", 3.0)
lum = expr(m, unreal.MaterialExpressionMultiply, -700, 200)
MEL.connect_material_expressions(ds, "", lum, "A")
MEL.connect_material_expressions(gain, "", lum, "B")
tint = expr(m, unreal.MaterialExpressionMultiply, -500, 0)
MEL.connect_material_expressions(vc, "", tint, "A")
MEL.connect_material_expressions(lum, "", tint, "B")
base = expr(m, unreal.MaterialExpressionMultiply, -300, 0)
MEL.connect_material_expressions(tint, "", base, "A")
MEL.connect_material_expressions(macro, "", base, "B")
MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
tn = expr(m, unreal.MaterialExpressionTextureSample, -1150, 700)
tn.set_editor_property("texture", nrm)
tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
MEL.connect_material_expressions(uv, "", tn, "UVs")
MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(const(m, 0.92, -300, 300), "", unreal.MaterialProperty.MP_ROUGHNESS)
finish(m)

# --- Rock: same scanned surface, grey, for the boulder shapes
m = new_material("M_Rock")
RT = "/Game/PN_GrassLibrary/Textures/LandscapeTextures/ground_IV"
uv = expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 200)
uv.set_editor_property("u_tiling", 3.0)
uv.set_editor_property("v_tiling", 2.0)
ts = expr(m, unreal.MaterialExpressionTextureSample, -1150, 200)
ts.set_editor_property("texture", unreal.load_asset(RT + "_albedo"))
MEL.connect_material_expressions(uv, "", ts, "UVs")
ds = expr(m, unreal.MaterialExpressionDesaturation, -900, 200)
MEL.connect_material_expressions(ts, "RGB", ds, "")
col = expr(m, unreal.MaterialExpressionVectorParameter, -900, 0)
col.set_editor_property("parameter_name", "Color")
col.set_editor_property("default_value", unreal.LinearColor(0.5, 0.48, 0.45, 1.0))
mul = expr(m, unreal.MaterialExpressionMultiply, -600, 100)
MEL.connect_material_expressions(col, "", mul, "A")
MEL.connect_material_expressions(ds, "", mul, "B")
k = expr(m, unreal.MaterialExpressionMultiply, -400, 100)
MEL.connect_material_expressions(mul, "", k, "A")
MEL.connect_material_expressions(const(m, 3.0, -600, 300), "", k, "B")
MEL.connect_material_property(k, "", unreal.MaterialProperty.MP_BASE_COLOR)
tn = expr(m, unreal.MaterialExpressionTextureSample, -1150, 500)
tn.set_editor_property("texture", unreal.load_asset(RT + "_normal"))
tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
MEL.connect_material_expressions(uv, "", tn, "UVs")
MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(const(m, 0.9, -400, 300), "", unreal.MaterialProperty.MP_ROUGHNESS)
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
