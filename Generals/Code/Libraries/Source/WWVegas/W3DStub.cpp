// Android keeps the WWVegas link target for the non-renderer engine libraries.
// The D3D8/D3D9/Vulkan renderer is built in a later phase; this placeholder is
// replaced by the real WW3D2 target when that port lands.
namespace { int ww3d2_android_placeholder = 0; }
