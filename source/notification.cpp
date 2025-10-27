#include "notification.hpp"
#include <cstring>
#include <cmath>

// 渲染和显示分离（利用硬件拉伸节省内存）
#define SCALE 1.0f  // 渲染不缩放

// RGB565 转 RGBA4444 辅助宏
#define RGB565_TO_R4(c) ((((c) >> 11) & 0x1F) >> 1)
#define RGB565_TO_G4(c) ((((c) >> 5) & 0x3F) >> 2)
#define RGB565_TO_B4(c) (((c) & 0x1F) >> 1)

// 马里奥颜色常量（RGB565格式）
#define M_RED    0xF801  // 红色（帽子、衣服）
#define M_SKIN   0xFD28  // 肤色
#define M_SHOES  0xC300  // 鞋子（深红/棕色）
#define M_SHIRT  0xFFFF  // 衬衫（白色）
#define M_HAIR   0x0000  // 头发（黑色）
#define M_MASK   0x000E  // 透明色（天空色，不绘制）

// RGB565 转 RGBA4444 颜色
static inline Color Rgb565ToColor(u16 rgb565) {
    Color c;
    c.r = RGB565_TO_R4(rgb565);
    c.g = RGB565_TO_G4(rgb565);
    c.b = RGB565_TO_B4(rgb565);
    c.a = 15;
    return c;
}

// 马里奥跳跃状态点阵图（17×16像素，RGB565格式）
static const u16 MARIO_JUMP_DATA[] = {
    M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_SKIN, M_SKIN, M_SKIN, 
    M_SKIN, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_MASK, M_SKIN, M_SKIN, 
    M_SKIN, M_SKIN, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, 
    M_SKIN, M_SKIN, M_SKIN, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_HAIR, M_HAIR, M_HAIR, M_SKIN, M_SKIN, M_HAIR, M_SKIN, M_SKIN, 
    M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_HAIR, M_SKIN, M_HAIR, M_SKIN, M_SKIN, M_SKIN, M_HAIR, M_SKIN, 
    M_SKIN, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_HAIR, M_SKIN, M_HAIR, M_HAIR, M_SKIN, M_SKIN, M_SKIN, 
    M_HAIR, M_SKIN, M_SKIN, M_SKIN, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_HAIR, M_HAIR, M_SKIN, M_SKIN, M_SKIN, M_SKIN, 
    M_HAIR, M_HAIR, M_HAIR, M_HAIR, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_SKIN, M_SKIN, M_SKIN, 
    M_SKIN, M_SKIN, M_SKIN, M_SKIN, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_RED, 
    M_SHIRT, M_SHIRT, M_SHIRT, M_RED, M_SHIRT, M_SHIRT, M_MASK, M_MASK, M_MASK, M_MASK, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, 
    M_SHIRT, M_RED, M_SHIRT, M_SHIRT, M_SHIRT, M_RED, M_RED, M_MASK, M_SHOES, M_SHOES, M_SKIN, M_SKIN, M_SHIRT, M_SHIRT, M_SHIRT, M_SHIRT, 
    M_SHIRT, M_SHIRT, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_MASK, M_SHOES, M_SHOES, M_SKIN, M_SKIN, M_SKIN, M_SKIN, M_RED, 
    M_RED, M_SHIRT, M_RED, M_RED, M_SKIN, M_RED, M_RED, M_SKIN, M_RED, M_SHOES, M_SHOES, M_SHOES, M_MASK, M_SKIN, M_SKIN, M_SHOES, 
    M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_SHOES, M_SHOES, M_SHOES, M_MASK, M_MASK, M_SHOES, 
    M_SHOES, M_SHOES, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_SHOES, M_SHOES, M_SHOES, M_MASK, M_SHOES, 
    M_SHOES, M_SHOES, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_RED, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, 
    M_SHOES, M_SHOES, M_MASK, M_RED, M_RED, M_RED, M_RED, M_RED, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK, M_MASK
};
#define MARIO_JUMP_W 17
#define MARIO_JUMP_H 16

// 公主点阵图（17×15像素，RGB4444格式，金色皇冠）
static const u16 PRINCESS_DATA[] = {
    0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x210F, 0xF1DF, 0xF0CF, 0xF2EF, 0xF0BF, 0xE0AF, 0xF0BF, 0x210F, 0x000F, 0x000F,
    0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x210F, 0xF1CF, 0xF2EF, 0xF2FF, 0xF2EF, 0xF1DF, 0xF0CF, 0x210F, 0x000F,
    0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x541F, 0x851F, 0xE92F, 0xE92F, 0xE92F, 0xE92F, 0xC62F, 0xE92F, 0xE92F, 0xE92F,
    0xA71F, 0x210F, 0x000F, 0x000F, 0x000F, 0x000F, 0x110F, 0xB72F, 0xE92F, 0xD82F, 0xB52F, 0xD92F, 0xD92F, 0xB53F, 0xC82F, 0xD92F,
    0xD92F, 0xE92F, 0x531F, 0xC82F, 0x000F, 0x000F, 0x000F, 0x741F, 0xD92F, 0xEA3F, 0xCA7F, 0x543F, 0xEB8F, 0xD98F, 0xFEEF, 0x000F,
    0xD97F, 0xD93F, 0xE92F, 0xE92F, 0xC62F, 0x000F, 0x000F, 0x000F, 0x000F, 0x821F, 0xB54F, 0xFECF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEDDF,
    0xFFFF, 0xECBF, 0xC76F, 0xC73F, 0xB42F, 0x100F, 0x000F, 0x000F, 0x000F, 0x000F, 0xA52F, 0xD73F, 0xEC9F, 0xEDAF, 0xECCF, 0xB32F,
    0xFEEF, 0xFFFF, 0xEA4F, 0xFEDF, 0xDA8F, 0xC62F, 0x110F, 0x777F, 0x777F, 0xBBBF, 0xAAAF, 0xA43F, 0xB32F, 0xC62F, 0xB32F, 0xB42F,
    0xC62F, 0xEB7F, 0xC62F, 0xB32F, 0xB32F, 0xB32F, 0xDA7F, 0x852F, 0x666F, 0xBBBF, 0xFFFF, 0xFFFF, 0xC55F, 0xB32F, 0xB32F, 0xB32F,
    0xB42F, 0xC52F, 0xFDDF, 0xD92F, 0xB32F, 0xB32F, 0xC77F, 0xFEEF, 0xAAAF, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x100F, 0x621F,
    0xB32F, 0xB32F, 0xB32F, 0xC62F, 0xA32F, 0x511F, 0x100F, 0x000F, 0xBBBF, 0xFFFF, 0x000F, 0x000F, 0x000F, 0x000F, 0x721F, 0x922F,
    0xB43F, 0xDA9F, 0xB32F, 0xB32F, 0xEBBF, 0xB32F, 0x821F, 0x210F, 0x000F, 0x222F, 0x333F, 0x000F, 0x000F, 0x000F, 0x721F, 0xB32F,
    0xB32F, 0xD74F, 0xECBF, 0xC62F, 0xC62F, 0xFEDF, 0xC62F, 0xB32F, 0xB32F, 0x511F, 0x000F, 0x000F, 0x000F, 0x000F, 0x521F, 0xB42F,
    0xD82F, 0xEA4F, 0xEDDF, 0xC52F, 0xE92F, 0xE92F, 0xB42F, 0xFFFF, 0xD82F, 0xC52F, 0xB42F, 0x310F, 0x000F, 0x000F, 0x431F, 0xA71F,
    0xE92F, 0xEB7F, 0xEC8F, 0xD87F, 0xD72F, 0xE92F, 0xE92F, 0xC62F, 0xD98F, 0xEC7F, 0xEA3F, 0xE92F, 0x961F, 0x100F, 0x666F, 0xB96F,
    0xEB8F, 0xDAAF, 0xD94F, 0xE92F, 0xE92F, 0xE92F, 0xE92F, 0xE92F, 0xE92F, 0xE92F, 0xD93F, 0xDA9F, 0xDAAF, 0xEB8F, 0x666F
};
#define PRINCESS_W 17
#define PRINCESS_H 15
#define PRINCESS_MASK 0x000F  // 黑色背景作为透明色

// 装饰元素点阵数据（集中管理，避免函数内重复定义）
// 小山点阵（12×8，0=空，1=深绿，2=中绿，3=亮绿）
static const u8 g_HillPattern[] = {
    0,0,0,0,0,3,3,0,0,0,0,0, 0,0,0,0,3,2,2,3,0,0,0,0, 0,0,0,2,2,2,2,2,2,0,0,0, 0,0,2,2,2,2,2,2,2,2,0,0,
    0,2,2,2,2,2,2,2,2,2,2,0, 0,1,2,2,2,2,2,2,2,2,1,0, 1,1,1,2,2,2,2,2,2,1,1,1, 1,1,1,1,3,1,1,3,1,1,1,1
};
// 小花点阵（7×7，0=空，1=粉红，2=黄色，3=绿色）
static const u8 g_FlowerPattern[] = {
    0,0,1,1,1,0,0, 0,1,2,2,2,1,0, 1,2,2,2,2,2,1, 0,1,2,2,2,1,0, 0,0,1,1,1,0,0, 0,0,0,3,0,0,0, 0,0,0,3,0,0,0
};
// 心形点阵（7×6，0=空，1=亮红，2=深红，3=粉红）
static const u8 g_HeartPattern[] = {
    0,3,1,0,1,3,0, 1,3,1,1,1,3,1, 2,1,1,1,1,1,2, 0,2,1,1,1,2,0, 0,0,2,1,2,0,0, 0,0,0,2,0,0,0
};

// 面板渲染尺寸（Framebuffer 实际大小）
#define PANEL_WIDTH  320                 // 对齐到 32 的倍数
#define PANEL_HEIGHT 80

// 面板显示尺寸（Layer 大小，拉伸后，增大1.25倍）
#define LAYER_DISPLAY_WIDTH  600         // 320 × 1.875 (原480×1.25)
#define LAYER_DISPLAY_HEIGHT 150         // 80 × 1.875 (原120×1.25)

// Framebuffer 尺寸（已经对齐到 32）
#define FB_WIDTH  PANEL_WIDTH            // 416
#define FB_HEIGHT PANEL_HEIGHT           // 100

// 面板位置配置（保持视觉效果）
#define PANEL_MARGIN_TOP  75
#define PANEL_MARGIN_SIDE 75

// 屏幕尺寸常量（Layer 逻辑分辨率，保持不变）
#define SCREEN_WIDTH  1920
#define SCREEN_HEIGHT 1080

#define PANEL_FONT_SIZE  20              // 字体大小（渲染尺寸）

// 面板圆角半径（像素）
#define PANEL_CORNER_RADIUS 30

// 马赛克描边的像素块大小（像素）
#define MOSAIC_STROKE_TILE 6

// libnx 内部全局变量：用于关联 ManagedLayer 和普通 Layer
extern "C" u64 __nx_vi_layer_id;

// 将图层添加到显示栈
Result NotificationManager::ViAddToLayerStack(ViLayer* layer, ViLayerStack stack) {
    const struct {
        u32 stack;
        u64 layerId;
    } in = { stack, layer->layer_id };
    return serviceDispatchIn(viGetSession_IManagerDisplayService(), 6000, in);
}

// 构造函数：轻量级初始化，不涉及系统服务
NotificationManager::NotificationManager() 
    : m_FramebufferWidth(FB_WIDTH)    // 使用宏定义（自动对齐到 32 的倍数）
    , m_FramebufferHeight(FB_HEIGHT)  // 使用宏定义
    , m_Initialized(false)
{
}

// 析构函数：清理所有图形资源
NotificationManager::~NotificationManager() {
    if (!m_Initialized) return;
    
    framebufferClose(&m_Framebuffer);
    nwindowClose(&m_Window);
    viDestroyManagedLayer(&m_Layer);
    viCloseDisplay(&m_Display);
    eventClose(&m_VsyncEvent);
    viExit();
    
    m_Initialized = false;
}

// 初始化图形资源：失败时返回错误码并清理已分配资源
Result NotificationManager::Init() {
    if (m_Initialized) return 0;
    
    Result rc = 0;
    // 资源初始化状态标志（用于错误时的精确清理）
    bool viInited = false;          // VI 服务是否已初始化
    bool displayOpened = false;     // 显示器是否已打开
    bool vsyncGot = false;          // VSync 事件是否已获取
    bool layerCreated = false;      // 图层是否已创建
    bool windowCreated = false;     // 窗口是否已创建
    
    // 1. 设置图层尺寸和位置（使用宏定义）
    m_LayerWidth = LAYER_DISPLAY_WIDTH;              // 实际显示宽度
    m_LayerHeight = LAYER_DISPLAY_HEIGHT;            // 实际显示高度
    m_LayerPosX = (SCREEN_WIDTH - LAYER_DISPLAY_WIDTH) / 2;    // 初始居中位置
    m_LayerPosY = PANEL_MARGIN_TOP;                     // 距屏幕顶部距离
    
    // 2. 初始化 VI 服务
    rc = viInitialize(ViServiceType_Manager);
    if (R_FAILED(rc)) goto cleanup;
    viInited = true;
    
    // 3. 打开默认显示
    rc = viOpenDefaultDisplay(&m_Display);
    if (R_FAILED(rc)) goto cleanup;
    displayOpened = true;
    
    // 4. 获取垂直同步事件（用于帧同步）
    rc = viGetDisplayVsyncEvent(&m_Display, &m_VsyncEvent);
    if (R_FAILED(rc)) goto cleanup;
    vsyncGot = true;
    
    // 5. 设置显示为不透明
    viSetDisplayAlpha(&m_Display, 1.0f);
    
    // 6. 创建托管图层（直接写入全局 Layer ID）
    rc = viCreateManagedLayer(&m_Display, (ViLayerFlags)0, 0, &__nx_vi_layer_id);
    if (R_FAILED(rc)) goto cleanup;
    
    // 7. 创建普通图层（关联到托管图层）
    rc = viCreateLayer(&m_Display, &m_Layer);
    if (R_FAILED(rc)) goto cleanup;
    layerCreated = true;
    
    // 8. 设置图层缩放模式
    rc = viSetLayerScalingMode(&m_Layer, ViScalingMode_FitToLayer);
    if (R_FAILED(rc)) goto cleanup;
    
    // 9. 设置图层深度（Z 值越大越靠前）
    rc = viSetLayerZ(&m_Layer, 250);
    if (R_FAILED(rc)) goto cleanup;
    
    // 10. 将图层添加到默认显示栈（必须在设置尺寸和位置之前）
    rc = ViAddToLayerStack(&m_Layer, ViLayerStack_Default);
    if (R_FAILED(rc)) goto cleanup;
    
    // 11. 将图层添加到截图栈
    rc = ViAddToLayerStack(&m_Layer, ViLayerStack_Screenshot);
    if (R_FAILED(rc)) goto cleanup;
    
    // 12. 设置图层尺寸（显示尺寸，Framebuffer 会自动拉伸）
    rc = viSetLayerSize(&m_Layer, LAYER_DISPLAY_WIDTH, LAYER_DISPLAY_HEIGHT);
    if (R_FAILED(rc)) goto cleanup;
    
    // 13. 设置图层位置
    rc = viSetLayerPosition(&m_Layer, m_LayerPosX, m_LayerPosY);
    if (R_FAILED(rc)) goto cleanup;
    
    // 14. 从图层创建原生窗口
    rc = nwindowCreateFromLayer(&m_Window, &m_Layer);
    if (R_FAILED(rc)) goto cleanup;
    windowCreated = true;
    
    // 15. 创建帧缓冲（RGBA4444 格式，双缓冲）
    rc = framebufferCreate(&m_Framebuffer, &m_Window, 
                          m_FramebufferWidth, m_FramebufferHeight, 
                          PIXEL_FORMAT_RGBA_4444, 2);
    if (R_FAILED(rc)) goto cleanup;
    
    // 16. 绑定图形渲染器
    m_Renderer.Bind(&m_Framebuffer, &m_VsyncEvent, 
                    m_FramebufferWidth, m_FramebufferHeight);
    
    // 17. 初始化完成
    m_Initialized = true;
    return 0;

cleanup:
    // 统一清理资源（按初始化的逆序）
    if (windowCreated) nwindowClose(&m_Window);
    if (layerCreated) viDestroyManagedLayer(&m_Layer);
    if (vsyncGot) eventClose(&m_VsyncEvent);
    if (displayOpened) viCloseDisplay(&m_Display);
    if (viInited) viExit();
    return rc;
}

// 程序化绘制：小山（马里奥风格，数据驱动，无描边）
static void DrawHill(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    static const Color colors[] = {{0,0,0,0}, {0,10,0,15}, {1,12,1,15}, {2,14,2,15}};
    
    // 绘制实际内容（无描边）
    for (s32 r = 0; r < 8; r++) {
        for (s32 c = 0; c < 12; c++) {
            u8 idx = g_HillPattern[r*12+c];
            if (idx) renderer.DrawRect(x+c*scale, y+r*scale, scale, scale, colors[idx]);
        }
    }
}

// 程序化绘制：小花（马里奥风格，数据驱动，无描边）
static void DrawFlower(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    static const Color colors[] = {{0,0,0,0}, {15,5,8,15}, {15,15,0,15}, {2,12,2,15}};
    
    // 绘制实际内容（无描边）
    for (s32 r = 0; r < 7; r++) {
        for (s32 c = 0; c < 7; c++) {
            u8 idx = g_FlowerPattern[r*7+c];
            if (idx) renderer.DrawRect(x+c*scale, y+r*scale, scale, scale, colors[idx]);
        }
    }
}

// 程序化绘制：小心形（马里奥风格，数据驱动，无描边）
static void DrawHeart(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    static const Color colors[] = {{0,0,0,0}, {15,0,0,15}, {12,0,0,15}, {15,5,5,15}};
    
    // 绘制实际内容（无描边）
    for (s32 r = 0; r < 6; r++) {
        for (s32 c = 0; c < 7; c++) {
            u8 idx = g_HeartPattern[r*7+c];
            if (idx) renderer.DrawRect(x+c*scale, y+r*scale, scale, scale, colors[idx]);
        }
    }
}

// 程序化绘制：简易云朵（无描边，柔和效果）
static void DrawSimpleCloud(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    Color white = {15, 15, 15, 12};  // 半透明白色
    Color lightWhite = {14, 14, 14, 10};
    Color fadeWhite = {13, 13, 13, 6};  // 更透明的白色用于圆润边缘
    
    // 简化云朵形状（椭圆拼接）
    renderer.DrawRect(x + 4*scale, y + 1*scale, 4*scale, 5*scale, lightWhite);
    renderer.DrawRect(x + 3*scale, y + 2*scale, 6*scale, 4*scale, white);
    renderer.DrawRect(x + 2*scale, y + 3*scale, 8*scale, 3*scale, white);
    renderer.DrawRect(x + 1*scale, y + 4*scale, 10*scale, 2*scale, white);
    
    // 底部圆润过渡（两层渐变）
    renderer.DrawRect(x + 2*scale, y + 6*scale, 8*scale, 1*scale, lightWhite);  // 第一层
    renderer.DrawRect(x + 3*scale, y + 7*scale, 6*scale, 1*scale, fadeWhite);   // 第二层（更淡）
}

// 程序化绘制：简易地面砖块（马里奥风格）
static void DrawGroundTile(GraphicsRenderer& renderer, s32 x, s32 y, s32 size) {
    Color brown1 = {14, 8, 1, 15};   // 浅棕
    Color brown2 = {15, 10, 2, 15};  // 亮棕
    Color dark = {0, 0, 0, 15};      // 黑色边框
    
    // 砖块背景
    renderer.DrawRect(x, y, size, size, brown1);
    // 高光
    renderer.DrawRect(x + 1, y + 1, size - 2, size - 2, brown2);
    // 边框
    renderer.DrawRect(x, y, size, 1, dark);
    renderer.DrawRect(x, y, 1, size, dark);
}

// 绘制马里奥跳跃姿态（RGB565位图，支持缩放，带蓝色描边）
static void DrawMarioJump(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    Color outline = {5, 9, 14, 15};  // 更浅的蓝色描边（不透明）
    
    // 先绘制描边（1层，稍细）
    static const s32 outlineOffset[8][2] = {
        {-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}
    };
    for (int dir = 0; dir < 8; dir++) {
        s32 ox = outlineOffset[dir][0];
        s32 oy = outlineOffset[dir][1];
        for (s32 row = 0; row < MARIO_JUMP_H; row++) {
            for (s32 col = 0; col < MARIO_JUMP_W; col++) {
                u16 pixel = MARIO_JUMP_DATA[row * MARIO_JUMP_W + col];
                if (pixel == M_MASK) continue;
                
                for (s32 dy = 0; dy < scale; dy++) {
                    for (s32 dx = 0; dx < scale; dx++) {
                        renderer.SetPixel(x + col * scale + dx + ox, y + row * scale + dy + oy, outline);
                    }
                }
            }
        }
    }
    
    // 再绘制实际内容
    for (s32 row = 0; row < MARIO_JUMP_H; row++) {
        for (s32 col = 0; col < MARIO_JUMP_W; col++) {
            u16 pixel = MARIO_JUMP_DATA[row * MARIO_JUMP_W + col];
            if (pixel == M_MASK) continue;
            
            Color color = Rgb565ToColor(pixel);
            for (s32 dy = 0; dy < scale; dy++) {
                for (s32 dx = 0; dx < scale; dx++) {
                    renderer.SetPixel(x + col * scale + dx, y + row * scale + dy, color);
                }
            }
        }
    }
}

// 绘制公主（RGB4444位图，支持缩放，带蓝色描边）
static void DrawPrincess(GraphicsRenderer& renderer, s32 x, s32 y, s32 scale) {
    Color outline = {5, 9, 14, 15};  // 更浅的蓝色描边（不透明）
    
    // 先绘制描边（1层，稍细）
    static const s32 outlineOffset[8][2] = {
        {-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}
    };
    for (int dir = 0; dir < 8; dir++) {
        s32 ox = outlineOffset[dir][0];
        s32 oy = outlineOffset[dir][1];
        for (s32 row = 0; row < PRINCESS_H; row++) {
            for (s32 col = 0; col < PRINCESS_W; col++) {
                u16 pixelData = PRINCESS_DATA[row * PRINCESS_W + col];
                if (pixelData == PRINCESS_MASK) continue;
                
                Color color;
                color.r = (pixelData >> 0) & 0xF;
                color.g = (pixelData >> 4) & 0xF;
                color.b = (pixelData >> 8) & 0xF;
                color.a = (pixelData >> 12) & 0xF;
                
                if (color.a < 10) continue;  // 跳过半透明像素
                
                for (s32 dy = 0; dy < scale; dy++) {
                    for (s32 dx = 0; dx < scale; dx++) {
                        renderer.SetPixel(x + col * scale + dx + ox, y + row * scale + dy + oy, outline);
                    }
                }
            }
        }
    }
    
    // 再绘制实际内容
    for (s32 row = 0; row < PRINCESS_H; row++) {
        for (s32 col = 0; col < PRINCESS_W; col++) {
            u16 pixelData = PRINCESS_DATA[row * PRINCESS_W + col];
            if (pixelData == PRINCESS_MASK) continue;
            
            Color color;
            color.r = (pixelData >> 0) & 0xF;
            color.g = (pixelData >> 4) & 0xF;
            color.b = (pixelData >> 8) & 0xF;
            color.a = (pixelData >> 12) & 0xF;
            
            if (color.a < 10) continue;
            color.a = 15;  // 强制不透明
            
            for (s32 dy = 0; dy < scale; dy++) {
                for (s32 dx = 0; dx < scale; dx++) {
                    renderer.SetPixel(x + col * scale + dx, y + row * scale + dy, color);
                }
            }
        }
    }
}

// 恢复系统输入焦点（模拟触屏点击屏幕右上角）
void NotificationManager::RestoreSystemInput() {
    HidTouchState touch = {0};
    touch.x = 1280 - 50;  // 屏幕右上角 X（距离右边 50 像素）
    touch.y = 50;         // 屏幕右上角 Y（距离顶部 50 像素）
    touch.finger_id = 0;
    touch.diameter_x = 15;
    touch.diameter_y = 15;
    
    hiddbgSetTouchScreenAutoPilotState(&touch, 1);
    svcSleepThread(20000000ULL);  // 20ms
    hiddbgUnsetTouchScreenAutoPilotState();
}

// 绘制通知内容（不包含动画）
void NotificationManager::DrawNotificationContent(s32 drawX, s32 drawY, const char* iconStr, const char* displayText) {
    // 面板布局
    s32 panelW = PANEL_WIDTH;
    s32 panelH = PANEL_HEIGHT;
    
    // 背景圆角绘制（带抗锯齿，消除硬件拉伸插值伪影）
    s32 cornerRadius = (s32)(PANEL_CORNER_RADIUS * SCALE);
    
    auto clampi = [](int v, int lo, int hi){ return v < lo ? lo : (v > hi ? hi : v); };
    auto distanceToRR = [&](int px, int py, int rx, int ry, int rw, int rh, int rr) -> float {
        if (rr <= 0) {
            // 矩形：返回到边界的距离
            int dx = (px < rx) ? (rx - px) : (px >= rx + rw) ? (px - rx - rw + 1) : 0;
            int dy = (py < ry) ? (ry - py) : (py >= ry + rh) ? (py - ry - rh + 1) : 0;
            return (dx == 0 && dy == 0) ? -1.0f : sqrtf(dx*dx + dy*dy);
        }
        int cx = clampi(px, rx + rr, rx + rw - rr);
        int cy = clampi(py, ry + rr, ry + rh - rr);
        int dx = px - cx;
        int dy = py - cy;
        return sqrtf(dx*dx + dy*dy) - rr;  // 负值=内部，正值=外部，0=边界
    };
    
    // 背景颜色（不透明浅蓝色，马里奥天空风格）
    Color bgColor = {7, 11, 15, 15};
    
    // 绘制圆角背景（带1像素抗锯齿过渡）
    for (int py = drawY; py < drawY + panelH; py++) {
        for (int px = drawX; px < drawX + panelW; px++) {
            float dist = distanceToRR(px, py, drawX, drawY, panelW, panelH, cornerRadius);
            
            if (dist <= 0.0f) {
                // 完全在内部，不透明
                m_Renderer.SetPixel(px, py, bgColor);
            } else if (dist < 1.5f) {
                // 边缘抗锯齿区域：使用背景色的RGB，调整alpha实现平滑过渡
                float alpha = 1.0f - (dist / 1.5f);  // 1.5像素过渡带
                Color aaColor = bgColor;
                aaColor.a = (u8)(bgColor.a * alpha);  // 渐变alpha
                m_Renderer.SetPixel(px, py, aaColor);
            }
            // dist >= 1.5f: 完全在外部，保持透明（不绘制）
        }
    }
    
    // 场景装饰：底部地面砖块
    s32 tileSize = 6;
    s32 groundY = drawY + panelH - tileSize - 2;  // 距离底部2像素
    s32 margin = 8;  // 距离边缘的边距
    s32 skipTiles = 2;  // 左右各跳过2块砖块
    s32 skipWidth = skipTiles * (tileSize + 1);  // 2块砖块的宽度（包括间距）
    for (s32 tx = drawX + margin + skipWidth; tx < drawX + panelW - margin - tileSize - skipWidth; tx += tileSize + 1) {
        DrawGroundTile(m_Renderer, tx, groundY, tileSize);
    }
    
    // 场景装饰：小山（左下和右下，向中心靠拢）
    s32 hillScale = 2;
    s32 hillW = 12 * hillScale;
    s32 hillX1 = drawX + panelW / 4 - hillW / 2;  // 左侧1/4位置
    s32 hillY1 = groundY - (8 * hillScale) + 4;
    DrawHill(m_Renderer, hillX1, hillY1, hillScale);
    
    s32 hillX2 = drawX + panelW * 3 / 4 - hillW / 2;  // 右侧3/4位置
    s32 hillY2 = groundY - (8 * hillScale) + 4;
    DrawHill(m_Renderer, hillX2, hillY2, hillScale);
    
    // 场景装饰：多个云朵
    s32 cloudScale = 2;
    // 右上角云朵（大）
    DrawSimpleCloud(m_Renderer, drawX + panelW - 60, drawY + 8, cloudScale);
    // 左上角云朵（小）
    DrawSimpleCloud(m_Renderer, drawX + 20, drawY + 5, 1);
    // 中间云朵（小）
    DrawSimpleCloud(m_Renderer, drawX + panelW / 2 - 15, drawY + 12, 1);
    
    // 马里奥小人（左侧）
    s32 marioScale = 2;
    s32 marioX = drawX + (s32)(12 * SCALE);
    s32 marioY = drawY + panelH - (MARIO_JUMP_H * marioScale) - tileSize - 4;  // 站在地面砖块上方
    DrawMarioJump(m_Renderer, marioX, marioY, marioScale);
    
    // 小花（马里奥上方偏右）
    s32 flowerScale = 3;  // 放大到3倍
    s32 flowerX = marioX + (MARIO_JUMP_W * marioScale) - (s32)(16 * SCALE);  // 再向左一点点
    s32 flowerY = marioY - (s32)(14 * SCALE);  // 再向上一点点
    DrawFlower(m_Renderer, flowerX, flowerY, flowerScale);
    
    // 公主（右侧，和马里奥同样大小）
    s32 princessScale = 2;  // 2倍缩放
    s32 princessX = drawX + panelW - (PRINCESS_W * princessScale) - (s32)(8 * SCALE);  // 距离右边8像素
    s32 princessY = drawY + panelH - (PRINCESS_H * princessScale) - tileSize - 2;  // 站在地面砖块上方
    DrawPrincess(m_Renderer, princessX, princessY, princessScale);
    
    // 小心形（在公主左侧居中）
    s32 heartScale = 2;
    s32 heartW = 7 * heartScale;
    s32 heartH = 6 * heartScale;
    s32 heartX = princessX - heartW - (s32)(6 * SCALE);  // 公主左侧，间距6像素
    s32 heartY = princessY + ((PRINCESS_H * princessScale) - heartH) / 2;  // 垂直居中
    DrawHeart(m_Renderer, heartX, heartY, heartScale);
    
    // 文本（加粗：重复偏移绘制，在马里奥和公主之间）
    s32 textX = marioX + (MARIO_JUMP_W * marioScale) + (s32)(8 * SCALE);
    s32 textW = panelW - (textX - drawX) - (PRINCESS_W * princessScale) - (s32)(22 * SCALE);  // 为公主留出更多空间
    s32 textY = drawY + (s32)(8 * SCALE);  // 上方留出云朵空间
    s32 textH = panelH - (s32)(16 * SCALE);
    Color brickRed = {12, 3, 2, 15};  // 砖红色
    m_Renderer.DrawText(displayText, textX, textY, textW, textH, PANEL_FONT_SIZE, brickRed, GraphicsRenderer::TextAlign::CENTER);
    m_Renderer.DrawText(displayText, textX + 1, textY, textW, textH, PANEL_FONT_SIZE, brickRed, GraphicsRenderer::TextAlign::CENTER);
    m_Renderer.DrawText(displayText, textX, textY + 1, textW, textH, PANEL_FONT_SIZE, brickRed, GraphicsRenderer::TextAlign::CENTER);
    m_Renderer.DrawText(displayText, textX + 1, textY + 1, textW, textH, PANEL_FONT_SIZE, brickRed, GraphicsRenderer::TextAlign::CENTER);
}

// 显示通知弹窗
void NotificationManager::Show(const char* text, NotificationPosition position, NotificationType type) {
    if (!m_Initialized) return;

    // 恢复系统输入焦点
    RestoreSystemInput();
    
    // 提前解析图标和文本
    char iconStr[4];
    if (type == INFO) strcpy(iconStr, "\uE137");       // 信息图标
    else if (type == ERROR) strcpy(iconStr, "\uE140"); // 错误图标
     
    const char* displayText = text;
    
    if (text && (u8)text[0] == 0xEE && ((u8)text[1] & 0xF0) == 0x80) {
        iconStr[0] = text[0];
        iconStr[1] = text[1];
        iconStr[2] = text[2];
        iconStr[3] = '\0';
        displayText = text + 3;
        while (*displayText == ' ') displayText++;
    }
    
    // 根据位置执行对应的动画
    s32 targetY = PANEL_MARGIN_TOP;
    
    switch (position) {
        case LEFT: {
            s32 targetX = PANEL_MARGIN_SIDE;
            AnimateFromLeft(targetX, targetY, iconStr, displayText);
            break;
        }
        case RIGHT: {
            s32 targetX = SCREEN_WIDTH - LAYER_DISPLAY_WIDTH - PANEL_MARGIN_SIDE;
            AnimateFromRight(targetX, targetY, iconStr, displayText);
            break;
        }
        case MIDDLE: {
            s32 targetX = (SCREEN_WIDTH - LAYER_DISPLAY_WIDTH) / 2;
            AnimateExpand(targetX, targetY, iconStr, displayText);
            break;
        }
        default: {
            s32 targetX = (SCREEN_WIDTH - LAYER_DISPLAY_WIDTH) / 2;
            viSetLayerPosition(&m_Layer, targetX, targetY);
            break;
        }
    }
    
    
}

// 隐藏通知弹窗
void NotificationManager::Hide() {
    if (!m_Initialized) return;
    
    // 清空双缓冲（确保彻底清除）
    for (int i = 0; i < 2; i++) {
        m_Renderer.StartFrame();
        m_Renderer.FillScreen({0, 0, 0, 0});
        m_Renderer.EndFrame();
    }
    
}



// 缓动函数：快进慢出（EaseOutCubic）
float NotificationManager::EaseOutCubic(float t) {
    float f = t - 1.0f;
    return f * f * f + 1.0f;
}
// 左边滑入动画（特斯拉逐帧绘制方式）
void NotificationManager::AnimateFromLeft(s32 targetX, s32 targetY, const char* iconStr, const char* displayText) {
    const int ANIMATION_FRAMES = 15;
    const s32 SLIDE_DURATION_MS = 250;  // 250ms 滑入时间
    
    // Layer 固定在目标位置
    viSetLayerPosition(&m_Layer, targetX, targetY);
    eventWait(&m_VsyncEvent, UINT64_MAX);
    
    // 动画循环
    u64 startTime = armTicksToNs(armGetSystemTick());
    for (int i = 0; i <= ANIMATION_FRAMES; i++) {
        u64 now = armTicksToNs(armGetSystemTick());
        u64 elapsedMs = (now - startTime) / 1'000'000ULL;
        float t = (float)elapsedMs / SLIDE_DURATION_MS;
        if (t > 1.0f) t = 1.0f;
        
        float progress = EaseOutCubic(t);
        
        // 计算绘制坐标（从 -PANEL_WIDTH 滑到 0）
        s32 drawX = (s32)(-PANEL_WIDTH + progress * PANEL_WIDTH);
        
        // 计算裁剪区域
        s32 scissorX = (drawX < 0) ? 0 : drawX;
        s32 scissorW = (drawX < 0) ? (PANEL_WIDTH + drawX) : PANEL_WIDTH;
        if (scissorW <= 0) {
            svcSleepThread(16666667);  // 16.6ms
            continue;
        }
        
        // 每帧清空+绘制
        m_Renderer.StartFrame();
        m_Renderer.FillScreen({0, 0, 0, 0});
        m_Renderer.EnableScissoring(scissorX, 0, scissorW, PANEL_HEIGHT);
        DrawNotificationContent(drawX, 0, iconStr, displayText);
        m_Renderer.DisableScissoring();
        m_Renderer.EndFrame();
        
        if (t >= 1.0f) break;
        svcSleepThread(16666667);  // 16.6ms
    }
}

// 右边滑入动画（特斯拉逐帧绘制方式）
void NotificationManager::AnimateFromRight(s32 targetX, s32 targetY, const char* iconStr, const char* displayText) {
    const int ANIMATION_FRAMES = 15;
    const s32 SLIDE_DURATION_MS = 250;  // 250ms 滑入时间
    
    // Layer 固定在目标位置
    viSetLayerPosition(&m_Layer, targetX, targetY);
    eventWait(&m_VsyncEvent, UINT64_MAX);
    
    // 动画循环
    u64 startTime = armTicksToNs(armGetSystemTick());
    for (int i = 0; i <= ANIMATION_FRAMES; i++) {
        u64 now = armTicksToNs(armGetSystemTick());
        u64 elapsedMs = (now - startTime) / 1'000'000ULL;
        float t = (float)elapsedMs / SLIDE_DURATION_MS;
        if (t > 1.0f) t = 1.0f;
        
        float progress = EaseOutCubic(t);
        
        // 计算绘制坐标（从 PANEL_WIDTH 滑到 0）
        s32 drawX = (s32)(PANEL_WIDTH - progress * PANEL_WIDTH);
        
        // 计算裁剪区域
        s32 scissorX = drawX;
        s32 scissorW = PANEL_WIDTH - drawX;
        if (scissorW <= 0 || scissorX >= (s32)PANEL_WIDTH) {
            svcSleepThread(16666667);  // 16.6ms
            continue;
        }
        
        // 每帧清空+绘制
        m_Renderer.StartFrame();
        m_Renderer.FillScreen({0, 0, 0, 0});
        m_Renderer.EnableScissoring(scissorX, 0, scissorW, PANEL_HEIGHT);
        DrawNotificationContent(drawX, 0, iconStr, displayText);
        m_Renderer.DisableScissoring();
        m_Renderer.EndFrame();
        
        if (t >= 1.0f) break;
        svcSleepThread(16666667);  // 16.6ms
    }
}

// 中间展开动画（从中心向两边扩展）
void NotificationManager::AnimateExpand(s32 targetX, s32 targetY, const char* iconStr, const char* displayText) {
    const int ANIMATION_FRAMES = 15;
    const s32 EXPAND_DURATION_MS = 400;  // 400ms 展开时间
    
    // Layer 固定在目标位置
    viSetLayerPosition(&m_Layer, targetX, targetY);
    eventWait(&m_VsyncEvent, UINT64_MAX);
    
    // 动画循环
    u64 startTime = armTicksToNs(armGetSystemTick());
    for (int i = 0; i <= ANIMATION_FRAMES; i++) {
        u64 now = armTicksToNs(armGetSystemTick());
        u64 elapsedMs = (now - startTime) / 1'000'000ULL;
        float t = (float)elapsedMs / EXPAND_DURATION_MS;
        if (t > 1.0f) t = 1.0f;
        
        float progress = EaseOutCubic(t);
        
        // 计算当前宽度（从 0 扩展到 PANEL_WIDTH）
        s32 currentWidth = (s32)(progress * PANEL_WIDTH);
        if (currentWidth <= 0) {
            svcSleepThread(16666667);
            continue;
        }
        
        // 计算绘制坐标（从中心开始，向左扩展）
        s32 drawX = (PANEL_WIDTH - currentWidth) / 2;
        
        // 计算裁剪区域（从中心向两边扩展）
        s32 scissorX = drawX;
        s32 scissorW = currentWidth;
        
        // 每帧清空+绘制
        m_Renderer.StartFrame();
        m_Renderer.FillScreen({0, 0, 0, 0});
        m_Renderer.EnableScissoring(scissorX, 0, scissorW, PANEL_HEIGHT);
        DrawNotificationContent(0, 0, iconStr, displayText);  // 完整内容在 x=0 处
        m_Renderer.DisableScissoring();
        m_Renderer.EndFrame();
        
        if (t >= 1.0f) break;
        svcSleepThread(16666667);  // 16.6ms
    }
}


