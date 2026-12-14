#include "Rendering/RenderManager.h"
#include "Rendering/BgfxTexture.h"
#include "Rendering/ShaderLoader.h"
#include "Managers/GameManagement.h"

#include "Components/Camera.h"

#include <bgfx/bgfx.h>
#include <bgfx/platform.h>
#include <bx/math.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>

//! Title of the game in the window
const char* Title = "Duel Engine";

//______________________________________________________________________________
RenderManager::RenderManager() :
  _window(nullptr) {}

//______________________________________________________________________________
void RenderManager::Init()
{
  SDL_Init(SDL_INIT_EVERYTHING | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK);
  TTF_Init();

  // Create window WITHOUT OpenGL flag — bgfx manages the GPU context
  _window = SDL_CreateWindow(Title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    m_nativeWidth, m_nativeHeight,
    SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);

  // Extract native window handle for bgfx
  SDL_SysWMinfo wmInfo;
  SDL_VERSION(&wmInfo.version);
  SDL_GetWindowWMInfo(_window, &wmInfo);

  // Tell bgfx to use single-threaded rendering (call renderFrame before init)
  bgfx::renderFrame();

  // Init bgfx with platform data
  bgfx::Init bgfxInit;
  bgfxInit.type = bgfx::RendererType::Metal;
  bgfxInit.resolution.width = m_nativeWidth;
  bgfxInit.resolution.height = m_nativeHeight;
  bgfxInit.resolution.reset = BGFX_RESET_VSYNC;
#if BX_PLATFORM_OSX
  bgfxInit.platformData.nwh = wmInfo.info.cocoa.window;
#elif BX_PLATFORM_WINDOWS
  bgfxInit.platformData.nwh = wmInfo.info.win.window;
#elif BX_PLATFORM_LINUX
  bgfxInit.platformData.ndt = wmInfo.info.x11.display;
  bgfxInit.platformData.nwh = (void*)(uintptr_t)wmInfo.info.x11.window;
#endif

  if (!bgfx::init(bgfxInit))
    return;

  // Set up views
  bgfx::setViewClear(VIEW_3D_STAGE, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0);
  bgfx::setViewClear(VIEW_WORLD, BGFX_CLEAR_NONE);
  bgfx::setViewClear(VIEW_UI, BGFX_CLEAR_NONE);
  bgfx::setViewClear(VIEW_IMGUI, BGFX_CLEAR_NONE);

  // Track bgfx backbuffer size
  _bgfxWidth = m_nativeWidth;
  _bgfxHeight = m_nativeHeight;

  bgfx::setViewRect(VIEW_3D_STAGE, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_WORLD, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_UI, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_IMGUI, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));

  _sdlWindowFormat = SDL_GetWindowPixelFormat(_window);

  // Init sub-renderers
  _spriteRenderer.Init();
  _stageRenderer.Init();

  // init shadow resources
  _shadowMap = bgfx::createTexture2D(1024, 1024, false, 1, bgfx::TextureFormat::D16, BGFX_TEXTURE_RT | BGFX_SAMPLER_COMPARE_LEQUAL);
  _shadowFramebuffer = bgfx::createFrameBuffer(1, &_shadowMap, true);
  _shadowMapSampler = bgfx::createUniform("s_shadowMap", bgfx::UniformType::Sampler);
  _lightMatrixUniform = bgfx::createUniform("u_lightMtx", bgfx::UniformType::Mat4);
  _lightDir = bgfx::createUniform("u_lightDir", bgfx::UniformType::Vec4);
  _shadowParams = bgfx::createUniform("u_shadowParams", bgfx::UniformType::Vec4);

  bgfx::ShaderHandle shadowVs = LoadShader("resources/shaders/metal/vs_shadow_depth.bin");
  bgfx::ShaderHandle shadowFs = LoadShader("resources/shaders/metal/fs_shadow_depth.bin");
  _shadowProgram = bgfx::createProgram(shadowVs, shadowFs, true);

  // render to shadow texture
  bgfx::setViewFrameBuffer(VIEW_SHADOW, _shadowFramebuffer);
  bgfx::setViewClear(VIEW_SHADOW, BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0);
}

//______________________________________________________________________________
void RenderManager::Destroy()
{
  _stageRenderer.Shutdown();
  _spriteRenderer.Shutdown();

  bgfx::destroy(_shadowMap);
  bgfx::destroy(_shadowFramebuffer);
  bgfx::destroy(_shadowMapSampler);
  bgfx::destroy(_lightMatrixUniform);
  bgfx::destroy(_lightDir);
  bgfx::destroy(_shadowParams);
  bgfx::destroy(_shadowProgram);

  // Prevent late BgfxTexture destructors from calling into bgfx after shutdown
  BgfxTexture::SetBgfxShutdown();
  bgfx::shutdown();

  SDL_DestroyWindow(_window);
  _window = nullptr;

  SDL_Quit();
  TTF_Quit();
}

//______________________________________________________________________________
void RenderManager::Draw()
{
  // Handle window resize: bgfx needs reset() to resize the backbuffer
  int windowW, windowH;
  SDL_GetWindowSize(_window, &windowW, &windowH);

  if (uint32_t(windowW) != _bgfxWidth || uint32_t(windowH) != _bgfxHeight)
  {
    _bgfxWidth = uint32_t(windowW);
    _bgfxHeight = uint32_t(windowH);
    bgfx::reset(_bgfxWidth, _bgfxHeight, BGFX_RESET_VSYNC);
    bgfx::setViewClear(VIEW_SHADOW, BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0);
    bgfx::setViewClear(VIEW_3D_STAGE, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF, 1.0f, 0);
    bgfx::setViewClear(VIEW_WORLD, BGFX_CLEAR_NONE);
    bgfx::setViewClear(VIEW_UI, BGFX_CLEAR_NONE);
    bgfx::setViewClear(VIEW_IMGUI, BGFX_CLEAR_NONE);
  }

  bgfx::setViewRect(VIEW_SHADOW, 0, 0, 1024, 1024); // shadow map has fixed size
  bgfx::setViewRect(VIEW_3D_STAGE, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_WORLD, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_UI, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));
  bgfx::setViewRect(VIEW_IMGUI, 0, 0, uint16_t(_bgfxWidth), uint16_t(_bgfxHeight));

    // 3D Stage background
  Camera* worldCamera = _drawers[(int)RenderLayer::World].camera;

  // shadow pass, calculate light matrix and set uniform for shadow sampling in main pass
  // (for simplicity, using a fixed directional light here)
  {
    float lightView[16];
    float lightProj[16];

    // Simple directional light coming from above and slightly in front
    bx::Vec3 lightVec{
      _light.target.x - _light.position.x,
      _light.target.y - _light.position.y,
      _light.target.z - _light.position.z};

    bx::Vec3 lightDir = bx::normalize(lightVec);
    bx::Vec3 lightEye = bx::mul(lightDir, -10.0f); // position the light back along its direction
    bx::Vec3 target = _light.target;
    bx::Vec3 up = { 0.0f, 1.0f, 0.0f };

    float lightDirUniform[4] = { -lightDir.x, -lightDir.y, -lightDir.z, 0.f };
    bgfx::setUniform(_lightDir, lightDirUniform);

    float shadowParamsUniform[4] = { _light.bias, 0.f, 0.f, 0.f };
    bgfx::setUniform(_shadowParams, shadowParamsUniform);

    // LookAt for directional light (position is less important than direction)
    bx::mtxLookAt(lightView, lightEye, target, up, bx::Handedness::Right);

    // Orthographic projection to cover the stage area
    float orthoSize = _light.orthoSize; // adjust as needed to cover the scene
    const bgfx::Caps* caps = bgfx::getCaps();
    bx::mtxOrtho(lightProj, -orthoSize, orthoSize, -orthoSize, orthoSize, _light.nearZ, _light.farZ, 0.0f, caps->homogeneousDepth, bx::Handedness::Right);

    // Calculate combined light matrix for sampling shadow map in main pass
    float lightViewProj[16];
    bx::mtxMul(lightViewProj, lightView, lightProj);

    // shadow map will be sampled in the shader using s_shadowMap sampler uniform, set in the sprite renderer when submitting draw calls
    // crop matrix: remap xy from [-1,1] to [0,1]
    float cropMatrix[16];
    bx::mtxIdentity(cropMatrix);
    cropMatrix[0] = 0.5f; // scale X
    cropMatrix[5] = caps->originBottomLeft ? 0.5f : -0.5f; // scale Y
    cropMatrix[12] = 0.5f; // offset X
    cropMatrix[13] = 0.5f; // offset Y

    float lightMtx[16];
    bx::mtxMul(lightMtx, lightViewProj, cropMatrix);
    //bgfx::setUniform(_lightMatrixUniform, lightMtx);

    // render 3d background
    _stageRenderer.Render(worldCamera, _shadowMap, _shadowMapSampler, _lightMatrixUniform, lightMtx, _bgfxWidth, _bgfxHeight);

    // reder from the light's perspective to populate the shadow map
    bgfx::setViewTransform(VIEW_SHADOW, lightView, lightProj);

    // draw shadow casters
    _stageRenderer.RenderShadowCasters(VIEW_SHADOW, _shadowProgram);

    // sprite shadow casters: each world sprite's proxy quad, alpha-tested so the silhouette casts
    {
      const Vector3<float> camOffset2D = worldCamera ? Mat4::GetPosition(worldCamera->matrix) : Vector3<float>(0, 0, 0);
      auto& texOps = _drawers[(int)RenderLayer::World].textureDrawer;
      for (int i = 0; i < texOps.GetOpCount(); i++)
      {
        auto& op = texOps.GetOps()[i];
        if (!op.valid || !op.textureResource) continue;

        // on-screen rect in native pixels = world-pixel rect + 2D camera offset
        DrawRect<float> screenRect = op.targetRect;
        screenRect.x += camOffset2D.x;
        screenRect.y += camOffset2D.y;

        const Quad stageQuad = _stageRenderer.ScreenRectToStageQuad(screenRect, _spritePlaneZ);
        _stageRenderer.RenderSpriteShadowCaster(VIEW_SHADOW, stageQuad, op.textureResource->Get(), op.srcRect, op.flip);
      }
    }
  }

    // Set orthographic projection for 2D views
  float ortho[16];
  const bgfx::Caps* caps = bgfx::getCaps();
  bx::mtxOrtho(ortho, 0.0f, float(m_nativeWidth), float(m_nativeHeight), 0.0f, 0.0f, 16.0f, 0.0f, caps->homogeneousDepth);

  // World layer (sprites with camera offset)
  {
    float view[16];
    bx::mtxIdentity(view);

    // 2D camera offset (world pixels -> screen pixels); also needed to place shadow proxies
    Vector3<float> camOffset2D(0, 0, 0);
    if (worldCamera)
    {
      camOffset2D = Mat4::GetPosition(worldCamera->matrix);
      // Camera translation for 2D (offset rendering position)
      bx::mtxTranslate(view, camOffset2D.x, camOffset2D.y, camOffset2D.z);
    }

    bgfx::setViewTransform(VIEW_WORLD, view, ortho);

    auto& texOps = _drawers[(int)RenderLayer::World].textureDrawer;
    for (int i = 0; i < texOps.GetOpCount(); i++)
    {
      auto& op = texOps.GetOps()[i];
      if (!op.valid || !op.textureResource) continue;

      BgfxTexture* tex = op.textureResource->Get();
      _spriteRenderer.SubmitSprite(VIEW_WORLD, tex, op.srcRect, op.targetRect, op.flip, op.displayColor);
    }


    // debug: draw the sprite shadow proxies in the stage view (toggle in the Lighting debug panel)
    if (worldCamera && _showSpriteProxies)
    {
      for (int i = 0; i < texOps.GetOpCount(); i++)
      {
        auto& op = texOps.GetOps()[i];
        if (!op.valid || !op.textureResource) continue;

        // on-screen rect in native pixels = world-pixel rect + 2D camera offset
        DrawRect<float> screenRect = op.targetRect;
        screenRect.x += camOffset2D.x;
        screenRect.y += camOffset2D.y;

        const Quad stageQuad = _stageRenderer.ScreenRectToStageQuad(screenRect, _spritePlaneZ);
        _stageRenderer.RenderQuad(VIEW_3D_STAGE, stageQuad);
      }
    }

    texOps.ResetOps();

    auto& primOps = _drawers[(int)RenderLayer::World].primitiveDrawer;
    for (int i = 0; i < primOps.GetOpCount(); i++)
    {
      auto& op = primOps.GetOps()[i];
      if (!op.valid) continue;
      _spriteRenderer.SubmitRect(VIEW_WORLD, op.targetRect, op.displayColor, op.filled);
    }
    primOps.ResetOps();
  }

  // UI layer (no camera offset)
  {
    float view[16];
    bx::mtxIdentity(view);

    Camera* uiCamera = _drawers[(int)RenderLayer::UI].camera;
    if (uiCamera)
    {
      Vector3<float> pos = Mat4::GetPosition(uiCamera->matrix);
      bx::mtxTranslate(view, pos.x, pos.y, pos.z);
    }

    bgfx::setViewTransform(VIEW_UI, view, ortho);

    auto& texOps = _drawers[(int)RenderLayer::UI].textureDrawer;
    for (int i = 0; i < texOps.GetOpCount(); i++)
    {
      auto& op = texOps.GetOps()[i];
      if (!op.valid || !op.textureResource) continue;

      BgfxTexture* tex = op.textureResource->Get();
      _spriteRenderer.SubmitSprite(VIEW_UI, tex, op.srcRect, op.targetRect, op.flip, op.displayColor);
    }
    texOps.ResetOps();

    auto& primOps = _drawers[(int)RenderLayer::UI].primitiveDrawer;
    for (int i = 0; i < primOps.GetOpCount(); i++)
    {
      auto& op = primOps.GetOps()[i];
      if (!op.valid) continue;
      _spriteRenderer.SubmitRect(VIEW_UI, op.targetRect, op.displayColor, op.filled);
    }
    primOps.ResetOps();
  }
}

//______________________________________________________________________________
void RenderManager::Clear()
{
  // bgfx handles clearing per-view via setViewClear (set in Init)
  // Touch all views to ensure they render even if empty
  bgfx::touch(VIEW_SHADOW);
  bgfx::touch(VIEW_3D_STAGE);
  bgfx::touch(VIEW_WORLD);
  bgfx::touch(VIEW_UI);
  bgfx::touch(VIEW_IMGUI);
}

//______________________________________________________________________________
void RenderManager::Present()
{
  bgfx::frame();
}
