"""
Photoreal daytime city lighting for UE 5.8 (run inside the editor via -ExecutePythonScript).
Fully procedural sky (no HDRI photos): Sky Atmosphere + Volumetric Clouds + real-time Sky Light capture,
physically based sun (lux), photographic exposure (EV100), filmic tonemapper and subtle lens behaviour.
Values come from Epic docs / research notes in _docs/lighting_plan.md; (U) values are starting points to tune
against offscreen test renders.
"""
import unreal

SUN_PITCH = -32.0   # ~30 deg sun elevation: late-afternoon raking light across facades
SUN_YAW = 125.0
SUN_LUX = 110000.0  # clear-ish hazy sun (Epic reference ~120k at zenith)

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def find_or_spawn(cls, label):
    for a in eas.get_all_level_actors():
        if isinstance(a, cls):
            return a
    actor = eas.spawn_actor_from_class(cls, unreal.Vector(0, 0, 0))
    actor.set_actor_label(label)
    return actor


# --- Sun -------------------------------------------------------------------
sun_actor = find_or_spawn(unreal.DirectionalLight, "Sun")
sun = sun_actor.get_component_by_class(unreal.DirectionalLightComponent)
sun.set_mobility(unreal.ComponentMobility.MOVABLE)
for k, v in dict(
    intensity=SUN_LUX,
    light_source_angle=0.5357,
    atmosphere_sun_light=True,
    cast_cloud_shadows=True,
    cast_shadows_on_atmosphere=True,
    dynamic_shadow_distance_movable_light=8000.0,
    dynamic_shadow_cascades=3,
    cascade_distribution_exponent=3.0,
    use_ray_traced_distance_field_shadows=True,
    distance_field_shadow_distance=30000.0,
    shadow_bias=0.3,
    contact_shadow_length=0.03,
).items():
    try:
        sun.set_editor_property(k, v)
    except Exception as e:  # property names can shift between versions; log and continue
        unreal.log_warning(f"sun.{k}: {e}")
sun_actor.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=SUN_PITCH, yaw=SUN_YAW), False)

# --- Sky atmosphere / clouds / sky light / fog ------------------------------
find_or_spawn(unreal.SkyAtmosphere, "SkyAtmosphere")

clouds = find_or_spawn(unreal.VolumetricCloud, "VolumetricClouds")

sky_actor = find_or_spawn(unreal.SkyLight, "SkyLight")
sky = sky_actor.get_component_by_class(unreal.SkyLightComponent)
sky.set_mobility(unreal.ComponentMobility.MOVABLE)
sky.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
sky.set_editor_property("real_time_capture", True)
sky.set_editor_property("intensity", 1.0)
try:
    sky.set_editor_property("lower_hemisphere_is_black", True)
except Exception as e:
    unreal.log_warning(f"sky.lower_hemisphere_is_black: {e}")

fog_actor = find_or_spawn(unreal.ExponentialHeightFog, "HeightFog")
fog = fog_actor.get_component_by_class(unreal.ExponentialHeightFogComponent)
for k, v in dict(fog_density=0.012, fog_height_falloff=0.2, volumetric_fog=False,
                 fog_inscattering_luminance=unreal.LinearColor(0, 0, 0, 1),
                 directional_inscattering_luminance=unreal.LinearColor(0, 0, 0, 1)).items():
    try:
        fog.set_editor_property(k, v)
    except Exception as e:
        unreal.log_warning(f"fog.{k}: {e}")

# --- Post process: camera realism ------------------------------------------
ppv = find_or_spawn(unreal.PostProcessVolume, "PostProcess_Global")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")


def pp(name, value):
    try:
        s.set_editor_property("override_" + name, True)
    except Exception:
        pass
    try:
        s.set_editor_property(name, value)
    except Exception as e:
        unreal.log_warning(f"pp.{name}: {e}")


for n, v in [
    ("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
    ("auto_exposure_min_brightness", 12.5),
    ("auto_exposure_max_brightness", 15.0),
    ("auto_exposure_speed_up", 3.0),
    ("auto_exposure_speed_down", 1.0),
    ("auto_exposure_low_percent", 75.0),
    ("auto_exposure_high_percent", 90.0),
    ("local_exposure_highlight_contrast_scale", 0.85),
    ("local_exposure_shadow_contrast_scale", 0.85),
    ("local_exposure_blurred_luminance_blend", 0.6),
    ("bloom_method", unreal.BloomMethod.BM_SOG),
    ("bloom_intensity", 0.4),
    ("lens_flare_intensity", 0.05),
    ("film_grain_intensity", 0.12),
    ("scene_fringe_intensity", 0.25),
    ("vignette_intensity", 0.3),
    ("motion_blur_amount", 0.5),
    ("motion_blur_target_fps", 0),
    ("sharpen", 0.35),
    ("white_temp", 6300.0),
    ("lumen_scene_view_distance", 15000.0),
    ("lumen_max_trace_distance", 15000.0),
    ("lumen_final_gather_quality", 1.0),
    ("lumen_scene_lighting_quality", 1.0),
    ("lumen_scene_detail", 1.0),
    ("lumen_skylight_leaking", 0.0),
    ("lumen_max_roughness_to_trace_reflections", 0.35),
]:
    pp(n, v)
ppv.set_editor_property("settings", s)

unreal.log("CityWalk lighting setup complete")
