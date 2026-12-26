import unreal as ue
asset = ue.AssetToolsHelpers.get_asset_tools()
ed = ue.EditorAssetLibrary
target = '/Game/Ink/M_Pigment'
m = ed.load_asset(target) if ed.does_asset_exist(target) else asset.create_asset('M_Pigment','/Game/Ink',ue.Material,ue.MaterialFactoryNew())
lib = ue.MaterialEditingLibrary
lib.delete_all_material_expressions(m)
m.set_editor_property("two_sided",True)
m.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode",ue.BlendMode.BLEND_OPAQUE)
v = lib.create_material_expression(m,ue.MaterialExpressionVertexColor,-310,0)
p = lib.create_material_expression(m,ue.MaterialExpressionPower,-100,0)
p.set_editor_property("const_exponent",2.2)
if not lib.connect_material_expressions(v,"",p,"Base"): raise RuntimeError("Curve connection failed")
ok = lib.connect_material_property(p,"",ue.MaterialProperty.MP_EMISSIVE_COLOR)
if not ok: raise RuntimeError("Pigment connection failed")

if not ed.save_loaded_asset(m,False): raise RuntimeError("Pigment save failed")
ue.log("FOLD_MATERIAL_CREATED")
if not ed.does_asset_exist('/Game/Maps/Sea'):
    l = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    if not l.new_level('/Game/Maps/Sea'): raise RuntimeError("Map creation failed")
    l.save_current_level()
ue.log("FOLD_MAP_CREATED")
