#pragma once
#include <bgfx/bgfx.h>
#include "Core/Math/Vector3.h"
#include "Core/Geometry2D/Rect.h"
#include "Rendering/RenderTypes.h"

class Camera;
class BgfxTexture;

struct MeshVertex
{
  float x, y, z;
  float nx, ny, nz;
  uint32_t abgr;

  static bgfx::VertexLayout layout;
  static void Init();
};

class StageRenderer
{
public:
  void Init();
  void Render(Camera* camera,
    bgfx::TextureHandle shadowMap, bgfx::UniformHandle shadowSampler,
    bgfx::UniformHandle lightMatrixUniform, const float* lightMtx,
    uint32_t viewWidth, uint32_t viewHeight);

  void RenderShadowCasters(uint16_t viewId, bgfx::ProgramHandle program);
  //! Debug/shadow-proxy quad in the stage view. Uses the shadow bindings cached by the last Render() call.
  void RenderQuad(uint16_t viewId, const Quad& quad);

  //! Unprojects a rect in native screen pixels onto the world plane z = planeZ, using the stage camera from the last Render() call.
  Quad ScreenRectToStageQuad(const DrawRect<float>& screenRect, float planeZ) const;

  //! Draws a sprite's proxy quad into the shadow pass with an alpha-tested depth shader, so its silhouette casts a shadow.
  //! UVs come from the sprite's source rect / texture size, exactly like SpriteRenderer::SubmitSprite.
  void RenderSpriteShadowCaster(uint16_t viewId, const Quad& quad, BgfxTexture* tex, const DrawRect<float>& srcRect, FlipMode flip);

  void Shutdown();

private:
  void CreateFloor();
  void CreateWalls();
  void CreateCube();
  void CreatePyramid();

  bgfx::ProgramHandle _meshProgram;

  //! Alpha-tested depth-only program for sprite shadow casters (vs/fs_shadow_sprite) and its texture sampler (s_spriteTex)
  bgfx::ProgramHandle _spriteShadowProgram = BGFX_INVALID_HANDLE;
  bgfx::UniformHandle _spriteTexSampler = BGFX_INVALID_HANDLE;

  //! Stage camera from the last Render() call (needed to unproject sprites)
  Vector3<float> _eye = Vector3<float>(0.0f, 0.0f, 5.0f);
  float _proj[16] = {};

  //! Shadow bindings from the last Render() call (fs_color3d needs them for every draw)
  bgfx::TextureHandle _shadowMap = BGFX_INVALID_HANDLE;
  bgfx::UniformHandle _shadowSampler = BGFX_INVALID_HANDLE;
  bgfx::UniformHandle _lightMatrixUniform = BGFX_INVALID_HANDLE;
  float _lightMtx[16] = {};

  bgfx::VertexBufferHandle _floorVB;
  bgfx::IndexBufferHandle _floorIB;

  bgfx::VertexBufferHandle _backWallVB;
  bgfx::IndexBufferHandle _backWallIB;

  bgfx::VertexBufferHandle _leftWallVB;
  bgfx::IndexBufferHandle _leftWallIB;

  bgfx::VertexBufferHandle _rightWallVB;
  bgfx::IndexBufferHandle _rightWallIB;

  bgfx::VertexBufferHandle _cubeVB;
  bgfx::IndexBufferHandle _cubeIB;

  bgfx::VertexBufferHandle _pyramidVB;
  bgfx::IndexBufferHandle _pyramidIB;
};
