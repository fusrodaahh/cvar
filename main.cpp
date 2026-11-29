#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.local.vcaspectratio, VC Aspect Ratio Changer, 1.0, local)
NEEDGAME(com.rockstargames.gtavc)

static float* ms_fAspectRatio = NULL; // CDraw::ms_fAspectRatio
static float  g_fTarget = 0.0f;       // 0 = leave the game's own value alone

// Accepts "16:9", "21:9", "4:3" or a plain number such as "1.7778". Returns 0 if unusable.
static float ParseRatio(const char* s)
{
    float a = 0.0f, b = 0.0f;
    if(sscanf(s, "%f:%f", &a, &b) == 2 && b > 0.0f) return a / b;
    if(sscanf(s, "%f", &a) == 1) return a;
    return 0.0f;
}

// CTimer::Update runs every frame. Let the game do its work, then put our value back.
DECL_HOOKv(CTimer_Update)
{
    CTimer_Update();
    if(g_fTarget > 0.0f) *ms_fAspectRatio = g_fTarget;
}

ON_MOD_LOAD()
{
    logger->SetTag("VC Aspect Ratio");

    void* hGTAVC = aml->GetLibHandle("libGTAVC.so");
    if(!hGTAVC) { logger->Error("libGTAVC.so not found"); return; }

    // Both symbol names are the ones JPatch (AML mod for VC) resolves from libGTAVC.so.
    ms_fAspectRatio = (float*)aml->GetSym(hGTAVC, "_ZN5CDraw15ms_fAspectRatioE");
    uintptr_t fnTimerUpdate = aml->GetSym(hGTAVC, "_ZN6CTimer6UpdateEv");
    if(!ms_fAspectRatio || !fnTimerUpdate) { logger->Error("Needed symbols not found"); return; }

    ConfigEntry* e = cfg->Bind("AspectRatio", "0"); // 0 = off. Examples: 16:9, 21:9, 4:3, 1.7778
    g_fTarget = ParseRatio(e->GetString());
    cfg->ClearLast();
    cfg->Save();

    if(g_fTarget != 0.0f && (g_fTarget < 0.5f || g_fTarget > 5.0f))
    {
        logger->Error("AspectRatio out of range (0.5 to 5), ignoring it");
        g_fTarget = 0.0f;
    }

    HOOK(CTimer_Update, fnTimerUpdate);
    logger->Info("Loaded, forcing aspect ratio %.4f (0 = off)", g_f
Target);
}
