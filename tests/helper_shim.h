// The real helper's entry points with every fgb_* named real_fgb_* (C linkage): what the C addon test (tests/addon_test.c)
// includes instead of the source it used to compile in. Since phase 3 the module is C++ (src/helper.cpp), which a C file
// cannot include; its renamed code lives in the shim translation unit (tests/helper_shim.cpp) and this header keeps the
// prototypes in sync by reusing addon.h's own declarations under the rename.
// The shim's one test-only extra, for the failed-start check:
void *fgb_test_helper_handle(void);   // the helper's process handle, NULL once it is gone or was never started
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
#include "../src/addon.h"
#undef fgb_start
#undef fgb_stop
#undef fgb_release_gpu
#undef fgb_active
#undef fgb_can_restart
#undef fgb_restart
#undef fgb_fences_lost
#undef fgb_set_tech
#undef fgb_set_sr
#undef fgb_set_fg
#undef fgb_set_preset
#undef fgb_set_sharpness
#undef fgb_set_vsync
#undef fgb_set_frame_limit
#undef fgb_set_motion
#undef fgb_fg_max
#undef fgb_sr_backend
#undef fgb_fg_backend
#undef fgb_frames
#undef fgb_shown
#undef fgb_render_w
#undef fgb_render_h
#undef fgb_helper_has_presets
#undef fgb_helper_has_vsync
#undef fgb_driver_vsync
#undef fgb_depth_failed
#undef fgb_gpu_caps
#undef fgb_gpu_name
#undef fgb_d3d12_ok
#undef fgb_jitter
#undef fgb_react_begin
#undef fgb_react_end
#undef fgb_make_vectors
#undef fgb_mv_texture
#undef fgb_fill_begin
#undef fgb_fill_end
#undef fgb_hudless
#undef fgb_hud_post
#undef fgb_present
#undef fgb_fallback_frame
#undef fgb_fallback_present
#undef fgb_fallback_sc
#undef fgb_fallback_window
#undef fgb_fallback_close
