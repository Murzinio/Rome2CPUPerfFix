// The real helper, compiled as C++23 (src/helper.cpp) with every fgb_* entry point named real_fgb_*: the seam the C addon
// test (tests/addon_test.c) links in place of the source it used to include. The renames give the module a second set of
// entry points with C linkage (addon.h's guards), so the test's own fgb_* wrappers can stand in front of them; no
// behaviour, ABI or protocol change. FGB_TEST_EXPOSE adds the shim's one test-only extra (the helper's process handle,
// tests/helper_shim.h). -DHELPER_TEST is never given here: the test-only seed stays in the helper test.
#define FGB_TEST_EXPOSE
#define fgb_start real_fgb_start
#define fgb_stop real_fgb_stop
#define fgb_release_gpu real_fgb_release_gpu
#define fgb_active real_fgb_active
#define fgb_can_restart real_fgb_can_restart
#define fgb_restart real_fgb_restart
#define fgb_fences_lost real_fgb_fences_lost
#define fgb_set_tech real_fgb_set_tech
#define fgb_set_sr real_fgb_set_sr
#define fgb_set_fg real_fgb_set_fg
#define fgb_set_preset real_fgb_set_preset
#define fgb_set_sharpness real_fgb_set_sharpness
#define fgb_set_vsync real_fgb_set_vsync
#define fgb_set_frame_limit real_fgb_set_frame_limit
#define fgb_set_motion real_fgb_set_motion
#define fgb_fg_max real_fgb_fg_max
#define fgb_sr_backend real_fgb_sr_backend
#define fgb_fg_backend real_fgb_fg_backend
#define fgb_frames real_fgb_frames
#define fgb_shown real_fgb_shown
#define fgb_render_w real_fgb_render_w
#define fgb_render_h real_fgb_render_h
#define fgb_helper_has_presets real_fgb_helper_has_presets
#define fgb_helper_has_vsync real_fgb_helper_has_vsync
#define fgb_driver_vsync real_fgb_driver_vsync
#define fgb_depth_failed real_fgb_depth_failed
#define fgb_gpu_caps real_fgb_gpu_caps
#define fgb_gpu_name real_fgb_gpu_name
#define fgb_d3d12_ok real_fgb_d3d12_ok
#define fgb_jitter real_fgb_jitter
#define fgb_react_begin real_fgb_react_begin
#define fgb_react_end real_fgb_react_end
#define fgb_make_vectors real_fgb_make_vectors
#define fgb_mv_texture real_fgb_mv_texture
#define fgb_fill_begin real_fgb_fill_begin
#define fgb_fill_end real_fgb_fill_end
#define fgb_hudless real_fgb_hudless
#define fgb_hud_post real_fgb_hud_post
#define fgb_present real_fgb_present
#define fgb_fallback_frame real_fgb_fallback_frame
#define fgb_fallback_present real_fgb_fallback_present
#define fgb_fallback_sc real_fgb_fallback_sc
#define fgb_fallback_window real_fgb_fallback_window
#define fgb_fallback_close real_fgb_fallback_close
#include "../src/helper.cpp"
