// AvatarMenu v0.1 - GTA SA 2.00 (armeabi-v7a) + AML. Tahap 1: UI menu + Change Avatar + ini.
// Tahap 2 (3D model + IDLE_stance + putar) ada di bagian TODO(3D).
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <string>

MYMOD(net.avatarmenu, AvatarMenu, 0.1, user)

struct V2 { float x, y; };
struct RGBA { unsigned char r, g, b, a; };
struct RwTexture;
struct RwTexDictionary;

static void* hGTASA;
// simbol yang sudah dicek ada di libGTASA.so v2.00:
static void (*MM_DrawSprite)(RwTexture*, V2*, V2*, RGBA*);              // MobileMenu::DrawSprite
static void (*MM_DrawQuad)(V2, V2, RGBA*);                              // MobileMenu::DrawQuad
static RwTexture* (*RwTextureRead)(const char*, const char*);          // RwTextureRead
static bool (*IsTouchDown)(int);                                        // CTouchInterface::IsTouchDown
static void (*PrepareToRender_orig)(void*);

struct Avatar { int id; std::string model, name, icon; RwTexture* tex = nullptr; };
static std::vector<Avatar> g_av;
static RwTexture *g_blank, *g_title;
static int g_sel = 0, g_scroll = 0, g_page = 0; // g_page: 0 = menu utama, 1 = Change Avatar
static float g_rot = 0;

static void LoadList(const char* path) {
    FILE* f = fopen(path, "r"); if (!f) { logger->Error("icon_list.csv tidak ada: %s", path); return; }
    char line[512]; fgets(line, sizeof line, f);
    while (fgets(line, sizeof line, f)) {
        char* t[4]; int n = 0; for (char* p = strtok(line, ",\r\n"); p && n < 4; p = strtok(nullptr, ",\r\n")) t[n++] = p;
        if (n < 4 || t[0][0] == '-') continue;
        g_av.push_back({atoi(t[0]), t[1], t[2], t[3]});
    }
    fclose(f);
}

static RwTexture* Tex(const char* n) { return RwTextureRead ? RwTextureRead(n, nullptr) : nullptr; }

static void DrawAvatarGrid(float sw, float sh) {
    const int cols = 6; const float sz = sh * 0.17f, gap = sz * 0.15f;
    float x0 = (sw - cols * (sz + gap)) * 0.5f, y0 = sh * 0.18f;
    for (size_t i = 0; i < g_av.size(); i++) {
        int c = i % cols, r = i / cols;
        V2 pos{x0 + c * (sz + gap), y0 + r * (sz + gap) - g_scroll}, size{sz, sz};
        if (pos.y < sh * 0.12f || pos.y > sh) continue;
        auto& a = g_av[i];
        if (!a.tex) a.tex = Tex(a.icon.c_str());
        RGBA w{255, 255, 255, 255};
        MM_DrawSprite(a.tex ? a.tex : g_blank, &pos, &size, &w);
    }
}

static void PrepareToRender_hook(void* self) {
    PrepareToRender_orig(self);
    if (!MM_DrawSprite) return;
    const float sw = 1280, sh = 720; // TODO: ambil resolusi asli
    if (g_page == 1) DrawAvatarGrid(sw, sh);
    else if (g_title) { V2 p{sw * 0.62f, sh * 0.58f}, s{sw * 0.3f, sw * 0.3f}; RGBA w{255,255,255,255}; MM_DrawSprite(g_title, &p, &s, &w); }
    // TODO(3D): render clump g_av[g_sel].model dengan anim IDLE_stance, putar g_rot (hanya modelnya)
    // TODO(tombol): tambah item "Change Avatar" di atas Quit Game (MenuScreen), set g_page=1; tombol Back set g_page=0
}

extern "C" void OnModLoad() {
    logger->SetTag("AvatarMenu");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    #define SYM(v, s) *(void**)&v = aml->GetSym(hGTASA, s)
    SYM(MM_DrawSprite, "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA");
    SYM(MM_DrawQuad, "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA");
    SYM(RwTextureRead, "_Z13RwTextureReadPKcS0_");
    SYM(IsTouchDown, "_ZN15CTouchInterface11IsTouchDownEi");
    LoadList("/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/config/icon_list.csv");
    void* pr = aml->GetSym(hGTASA, "_ZN10MobileMenu15PrepareToRenderEv");
    if (pr) aml->Hook(pr, (void*)PrepareToRender_hook, (void**)&PrepareToRender_orig);
    g_blank = Tex("sample"); g_title = Tex("titlecard");
    logger->Info("AvatarMenu loaded, %d avatar", (int)g_av.size());
}
