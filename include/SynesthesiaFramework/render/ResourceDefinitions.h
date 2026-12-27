#pragma once

// Macros for creating render resources. Include this in exactly one translation unit
// of the application. The macros in ResourceDeclarations.h declare the same resources
// for everyone else.

#include <SynesthesiaFramework/render/RenderResource.h>

#define SYN_EXPAND( x ) x

#define SYN_RENDER_TARGET_FUNC_ONE(Name, RT0, Width, Height, DepthFormat, RTType) SynesthesiaFramework::RenderTarget Name(#Name, 1, RT0, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define SYN_RENDER_TARGET_FUNC_TWO(Name, RT0, RT1, Width, Height, DepthFormat, RTType) SynesthesiaFramework::RenderTarget Name(#Name, 2, RT0, RT1, Synesthesia3D::PF_NONE, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define SYN_RENDER_TARGET_FUNC_THREE(Name, RT0, RT1, RT2, Width, Height, DepthFormat, RTType) SynesthesiaFramework::RenderTarget Name(#Name, 3, RT0, RT1, RT2, Synesthesia3D::PF_NONE, (RTType)Width, (RTType)Height, DepthFormat)
#define SYN_RENDER_TARGET_FUNC_FOUR(Name, RT0, RT1, RT2, RT3, Width, Height, DepthFormat, RTType) SynesthesiaFramework::RenderTarget Name(#Name, 4, RT0, RT1, RT2, RT3, (RTType)Width, (RTType)Height, DepthFormat)
#define SYN_INFER_RENDER_TARGET_FUNC(_1, _2, _3, _4, _5, _6, _7, _8, Func, ...) Func

#define SYN_DEFINE_MODEL(Name, Filepath) SynesthesiaFramework::Model Name(Filepath)
#define SYN_DEFINE_TEXTURE(Name, Filepath) SynesthesiaFramework::Texture Name(Filepath)
#define SYN_DEFINE_SHADER(Name, Filepath) SynesthesiaFramework::Shader Name(Filepath)
#define SYN_DEFINE_STATIC_RENDER_TARGET(... /* Name, RT0, RT1[opt], RT2[opt], RT3[opt], Width, Height, DepthFormat */) SYN_EXPAND(SYN_EXPAND(SYN_INFER_RENDER_TARGET_FUNC(__VA_ARGS__, SYN_RENDER_TARGET_FUNC_FOUR, SYN_RENDER_TARGET_FUNC_THREE, SYN_RENDER_TARGET_FUNC_TWO, SYN_RENDER_TARGET_FUNC_ONE))(__VA_ARGS__, unsigned int))
#define SYN_DEFINE_DYNAMIC_RENDER_TARGET(... /* Name, RT0, RT1[opt], RT2[opt], RT3[opt], WidthRatio, HeightRatio, DepthFormat */) SYN_EXPAND(SYN_EXPAND(SYN_INFER_RENDER_TARGET_FUNC(__VA_ARGS__, SYN_RENDER_TARGET_FUNC_FOUR, SYN_RENDER_TARGET_FUNC_THREE, SYN_RENDER_TARGET_FUNC_TWO, SYN_RENDER_TARGET_FUNC_ONE))(__VA_ARGS__, float))
