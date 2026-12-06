"""Generate the cooked-build inputs in the SML starter project using Unreal Python."""

import json
from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "Art"
MOUNT = "/Strada32"
ASSETS = unreal.EditorAssetLibrary
BLUEPRINTS = unreal.BlueprintEditorLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def required(value, message):
    if value is None or value is False:
        raise RuntimeError(message)
    return value


def set_props(obj, **properties):
    for prop, value in properties.items():
        try:
            obj.set_editor_property(prop, value)
        except Exception as original:
            # Native FactoryGame names can be exposed with their original spelling.
            if not prop.startswith("m_") or "Failed to find property" not in str(original):
                raise
            native_name = "m" + "".join(word[:1].upper() + word[1:] for word in prop[2:].split("_"))
            try:
                obj.set_editor_property(native_name, value)
            except Exception:
                raise original


def get_blueprint(path, parent):
    asset = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        BLUEPRINTS.create_blueprint_asset_with_parent(path, parent)
    )
    required(asset, f"Blueprint non creato: {path}")
    cls = required(BLUEPRINTS.generated_class(asset), f"Classe assente: {path}")
    return asset, cls, unreal.get_default_object(cls)


def write_blueprint(path, parent, **values):
    asset, cls, defaults = get_blueprint(path, parent)
    set_props(defaults, **values)
    required(ASSETS.save_loaded_asset(asset, only_if_is_dirty=False), f"Salvataggio fallito: {path}")
    return cls


def import_file(filename, folder, options=None):
    path = f"{folder}/{filename.stem}"
    if ASSETS.does_asset_exist(path):
        return required(ASSETS.load_asset(path), f"Risorsa non caricata: {path}")
    task = unreal.AssetImportTask()
    set_props(task, filename=str(filename), destination_path=folder,
              destination_name=filename.stem, automated=True, save=True)
    if options:
        set_props(task, factory=unreal.FbxFactory(), options=options)
    TOOLS.import_asset_tasks([task])
    return required(ASSETS.load_asset(path), f"Importazione fallita: {filename.name}")


def make_surface(name, roughness, texture=None):
    folder = f"{MOUNT}/Materials"
    path = f"{folder}/M_Strada32_{name}"
    if ASSETS.does_asset_exist(path):
        material = required(ASSETS.load_asset(path), path)
        if not material.get_editor_property("used_with_spline_meshes"):
            material.set_editor_property("used_with_spline_meshes", True)
            unreal.MaterialEditingLibrary.recompile_material(material)
            required(ASSETS.save_loaded_asset(material, only_if_is_dirty=False), path)
        return material
    material = required(TOOLS.create_asset(f"M_Strada32_{name}", folder,
                                          unreal.Material, unreal.MaterialFactoryNew()), path)
    material.set_editor_property("used_with_spline_meshes", True)
    nodes = unreal.MaterialEditingLibrary
    if texture:
        color = nodes.create_material_expression(material, unreal.MaterialExpressionTextureSample, -420, -100)
        color.set_editor_property("texture", texture)
    else:
        color = nodes.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -420, -100)
        color.set_editor_property("constant", unreal.LinearColor(0.68, 0.66, 0.59, 1))
    rough = nodes.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 160)
    rough.set_editor_property("r", roughness)
    required(nodes.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR), path)
    required(nodes.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS), path)
    nodes.recompile_material(material)
    required(ASSETS.save_loaded_asset(material, only_if_is_dirty=False), path)
    return material


def import_mesh(row, surfaces):
    name = f"SM_Strada32_{row['id']}"
    option = unreal.FbxImportUI()
    set_props(option, automated_import_should_detect_type=False,
              mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH,
              import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False)
    mesh_options = option.get_editor_property("static_mesh_import_data")
    set_props(mesh_options, auto_generate_collision=False, one_convex_hull_per_ucx=True,
              combine_meshes=False, generate_lightmap_u_vs=False, reorder_material_to_fbx_order=True,
              convert_scene=True, convert_scene_unit=True, force_front_x_axis=False)
    mesh = import_file(ART / f"{name}.fbx", f"{MOUNT}/Meshes", option)
    bounds = mesh.get_bounding_box()
    measured = [(bounds.min.x, bounds.min.y, bounds.min.z), (bounds.max.x, bounds.max.y, bounds.max.z)]
    if any(abs(a - b) > 2.0 for actual, expected in zip(measured, row["bounds"]) for a, b in zip(actual, expected)):
        raise RuntimeError(f"{name}: misure importate {measured}, attese {row['bounds']} in cm.")
    mesh_tools = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    hull_count = mesh_tools.get_convex_collision_count(mesh)
    if hull_count != row["collision_hulls"]:
        raise RuntimeError(f"{name}: {hull_count} gusci di collisione importati, attesi {row['collision_hulls']}.")
    for slot, material in surfaces.items():
        index = mesh.get_material_index(slot)
        if index < 0:
            raise RuntimeError(f"{name}: manca il materiale {slot}.")
        mesh.set_material(index, material)
    required(ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False), name)
    return mesh


def native(name):
    path = f"/Script/Strada32.{name}"
    return required(unreal.load_class(None, path), f"Classe nativa non compilata: {path}")


def vanilla(path):
    return required(ASSETS.load_blueprint_class(f"/Game/FactoryGame/{path}"), f"Risorsa del gioco assente: {path}")


def item(cls, amount):
    entry = unreal.ItemAmount()
    set_props(entry, item_class=cls, amount=amount)
    return entry


def port(spec):
    return unreal.Transform(location=unreal.Vector(*spec["location"]), rotation=unreal.Rotator(yaw=spec["yaw"]))


def clearance(spec):
    shape = unreal.Strada32Clearance()
    set_props(shape, center=unreal.Vector(*spec["center"]), half_size=unreal.Vector(*spec["half_size"]), yaw=spec["yaw"])
    return shape


FIXED_DESCRIPTIONS = {
    "Dritto16": "Rettifilo a due corsie lungo 16 m e largo 32 m. Utile per raccordi brevi o per chiudere uno spazio di due fondazioni.",
    "Dritto32": "Rettifilo a due corsie da 32 × 32 m. Usalo per prolungare un viale a moduli di quattro fondazioni.",
    "Curva45S": "Svolta di 45° a sinistra a due corsie, con raggio di 48 m al centro. Collega un rettilineo a un percorso diagonale.",
    "Curva45D": "Svolta di 45° a destra a due corsie, con raggio di 48 m al centro. Collega un rettilineo a un percorso diagonale.",
    "Curva90S": "Svolta di 90° a sinistra a due corsie, con raggio di 48 m al centro. Collega due tratti perpendicolari.",
    "Curva90D": "Svolta di 90° a destra a due corsie, con raggio di 48 m al centro. Collega due tratti perpendicolari.",
    "RampaSu": "Sale di 4 m in 32 m di percorso. Le due estremità sono orizzontali per raccordarsi alla strada ai due livelli.",
    "RampaGiu": "Scende di 4 m in 32 m di percorso. Le due estremità sono orizzontali per raccordarsi alla strada ai due livelli.",
    "IncrocioT": "Incrocio a tre uscite. Collega un ramo perpendicolare al centro del tratto principale e scegli l’attacco con la rotella.",
    "IncrocioX": "Incrocio a quattro uscite. Collega due strade perpendicolari, con la possibilità di proseguire in entrambe le direzioni.",
}

FLEXIBLE_DETAILS = {
    "FlessibileAsfaltoFine": "Asfalto scuro a grana fine, con una superficie visivamente uniforme.",
    "FlessibileAsfaltoGranulare": "Asfalto grigio scuro con grana più marcata, per distinguere a vista il manto stradale.",
    "FlessibileAsfaltoChiaro": "Asfalto grigio chiaro, riconoscibile accanto alle varianti scure.",
    "FlessibileLampioni": "Dispone lampioni da 9,5 m a coppie sui bordi, a intervalli regolari fino a circa 32 m. Si accendono di notte.",
    "FlessibilePiloni": "Dispone supporti sotto il tratto a intervalli regolari fino a circa 40 m. Le colonne scendono fino al terreno, con un plinto alla base, per un massimo di 300 m.",
}

# Dalla 0.3.3 la mod contiene solo i pezzi nuovi: i 10 prefabbricati con marciapiedi rialzati e le
# 5 varianti flessibili. Gli 11 pezzi originali (Roads.json, compresa la Flessibile originale) e la
# variante con segnaletica sono stati tolti; i loro asset vengono cancellati dal progetto.
REMOVED_PARTS = ["Dritto16", "Dritto32", "Curva45S", "Curva45D", "Curva90S", "Curva90D",
                 "RampaSu", "RampaGiu", "IncrocioT", "IncrocioX", "Flessibile", "FlessibileSegnaletica"]
REMOVED_SECTIONS = ["FlessibileSegni1", "FlessibileSegni2", "FlessibileSegni4"]


def delete_removed_assets():
    paths = [f"{MOUNT}/Build/SC_PezziStradali", f"{MOUNT}/Build/SC_Strada32"]
    for part in REMOVED_PARTS:
        paths += [f"{MOUNT}/Build/{part}/{kind}_{part}" for kind in ("Build", "Desc", "Recipe")]
    for part in REMOVED_PARTS + REMOVED_SECTIONS:
        paths += [f"{MOUNT}/Meshes/SM_Strada32_{part}", f"{MOUNT}/Icons/I_Strada32_{part}"]
    deleted = 0
    for path in paths:
        if ASSETS.does_asset_exist(path):
            required(ASSETS.delete_asset(path), f"Cancellazione fallita: {path}")
            deleted += 1
    for part in REMOVED_PARTS:
        folder = f"{MOUNT}/Build/{part}"
        if ASSETS.does_directory_exist(folder):
            ASSETS.delete_directory(folder)
    unreal.log(f"Strada 32: {deleted} asset dei pezzi tolti cancellati.")


def main():
    variants = json.loads((ART / "Varianti.json").read_text(encoding="utf-8"))
    segment_base, descriptor_base, recipe_base, schematic_base, module_base = (
        native(f"Strada32{name}") for name in ("Segment", "Descriptor", "Recipe", "Schematic", "WorldModule")
    )
    cement = vanilla("Resource/Parts/Cement/Desc_Cement")
    flexible_base = native("Strada32Flexible")
    build_gun = vanilla("Equipment/BuildGun/BP_BuildGun")
    icon_size = unreal.DeprecateSlateVector2D()
    set_props(icon_size, x=128, y=128)
    category_icon = import_file(ART / "I_Strada32_Categoria.png", f"{MOUNT}/Icons")
    category_brush = unreal.SlateBrush(resource_object=category_icon, draw_as=unreal.SlateBrushDrawType.IMAGE,
                                       image_size=icon_size)
    category = write_blueprint(f"{MOUNT}/Build/BC_NuovaStrada", unreal.FGBuildCategory,
                               m_display_name="Nuova strada", m_menu_priority=950.0, m_category_icon=category_brush)
    surfaces = {
        name: make_surface(name, roughness,
                           import_file(ART / f"T_Strada32_{name}.png", f"{MOUNT}/Textures") if name != "Paint" else None)
        for name, roughness in (("Asphalt", 0.89), ("Shoulder", 0.78), ("Paint", 0.71))
    }
    raised_group = write_blueprint(f"{MOUNT}/Build/SC_Marciapiedi", unreal.FGBuildSubCategory,
                                   m_display_name="Marciapiedi rialzati", m_menu_priority=0.0)
    flexible_group = write_blueprint(f"{MOUNT}/Build/SC_VariantiFlessibili", unreal.FGBuildSubCategory,
                                     m_display_name="Varianti flessibili", m_menu_priority=10.0)
    asphalt_types = {
        name: make_surface(name, roughness, import_file(ART / f"T_Strada32_{name}.png", f"{MOUNT}/Textures"))
        for name, roughness in (("Fine", 0.86), ("Granulare", 0.93), ("Chiaro", 0.84))
    }

    def add_piece(part, label, cost, base, group, icon, description, **geometry):
        location = f"{MOUNT}/Build/{part}"
        segment = write_blueprint(f"{location}/Build_{part}", base, **geometry,
                                  m_display_name=label, m_description=description)
        descriptor = write_blueprint(f"{location}/Desc_{part}", descriptor_base, m_buildable_class=segment,
                                     m_category=category, m_sub_categories=[group], m_small_icon=icon,
                                     m_persistent_big_icon=icon)
        recipes.append(write_blueprint(f"{location}/Recipe_{part}", recipe_base,
                                       m_product=[item(descriptor, 1)], m_ingredients=[item(cement, cost)],
                                       m_produced_in=[build_gun]))

    recipes = []
    title_icon = None
    raised_surfaces = dict(surfaces, Asphalt=asphalt_types["Fine"])
    section_meshes = {}
    section_icons = {}
    for row in variants:
        part = row["id"]
        if part in REMOVED_SECTIONS:
            continue
        mesh = import_mesh(row, raised_surfaces)
        icon = import_file(ART / f"I_Strada32_{part}.png", f"{MOUNT}/Icons")
        if part == "Dritto32Rialzato":
            title_icon = icon
        if not row["label"]:
            section_meshes[part] = mesh
            section_icons[part] = icon
            continue
        description = FIXED_DESCRIPTIONS[part.removesuffix("Rialzato")] + " Marciapiedi rialzati di 18 cm."
        add_piece(part, row["label"], row["cost"], segment_base, raised_group, icon, description,
                  road_mesh=mesh, ports=[port(spec) for spec in row["ports"]],
                  deck_clearance=[clearance(spec) for spec in row["clearance"]])

    modes = [
        write_blueprint(f"{MOUNT}/Build/BM_Spessore{depth}", unreal.FGHologramBuildModeDescriptor,
                        m_display_name=f"Spessore {depth} m")
        for depth in (1, 2, 4)
    ]
    variant_hologram = write_blueprint(f"{MOUNT}/Build/Holo_VariantiFlessibili", native("Strada32FlexibleHologram"),
                                       m_default_build_mode=modes[0])
    furniture_mesh = required(ASSETS.load_asset("/Engine/BasicShapes/Cube"), "Mesh arredi assente")
    for part, label, style, section, lamps, piers, cost in (
        ("FlessibileAsfaltoFine", "Strada flessibile asfalto fine", "Fine", "Rialzata", False, False, 8),
        ("FlessibileAsfaltoGranulare", "Strada flessibile asfalto granulare", "Granulare", "Rialzata", False, False, 8),
        ("FlessibileAsfaltoChiaro", "Strada flessibile asfalto chiaro", "Chiaro", "Rialzata", False, False, 8),
        ("FlessibileLampioni", "Strada flessibile lampioni", "Fine", "Rialzata", True, False, 12),
        ("FlessibilePiloni", "Strada flessibile piloni", "Fine", "Rialzata", False, True, 16),
    ):
        prefix = f"Flessibile{section}"
        description = (FLEXIBLE_DETAILS[part] + " Posa da una superficie o da un raccordo, fino a 500 m. "
                       "Spessore selezionabile da 1, 2 o 4 m e marciapiedi da 18 cm.")
        add_piece(part, label, cost, flexible_base, flexible_group, section_icons[f"{prefix}1"], description,
                  m_hologram_class=variant_hologram, spline_section=section_meshes[f"{prefix}1"],
                  thickness_modes=modes, thickness_sections=[section_meshes[f"{prefix}{n}"] for n in (1, 2, 4)],
                  asphalt_override=asphalt_types[style], furniture_mesh=furniture_mesh if lamps or piers else None,
                  furniture_material=surfaces["Shoulder"] if lamps or piers else None,
                  has_lamps=lamps, has_piers=piers)

    brush = unreal.SlateBrush(resource_object=required(title_icon, "Icona HUB assente"),
                             draw_as=unreal.SlateBrushDrawType.IMAGE, image_size=icon_size)
    schematic = write_blueprint(f"{MOUNT}/Progressione/Milestone_Strada32", schematic_base, road_recipes=recipes,
                                retired_recipes=[],
                                m_display_name="Strada 32", m_description="Sblocca le strade modulari a due corsie.",
                                m_cost=[item(cement, 100)], m_schematic_icon=brush, m_small_schematic_icon=title_icon)
    write_blueprint(f"{MOUNT}/Init_Strada32", module_base, m_schematics=[schematic])
    # Solo ora che traguardo e registrazione non li citano più si possono cancellare i pezzi tolti.
    delete_removed_assets()
    unreal.log(f"Strada 32: {len(recipes)} moduli pronti per Alpakit.")


if __name__ == "__main__":
    main()
