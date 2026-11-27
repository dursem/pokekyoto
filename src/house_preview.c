#include "global.h"
#include "bg.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "house_building.h"
#include "house_plot.h"
#include "main.h"
#include "menu.h"
#include "money.h"
#include "overworld.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

void HousePreview_Open(void);
void HousePreview_OpenDayCare(void);

EWRAM_DATA static bool8 sDayCarePreview = FALSE;

enum
{
    PREVIEW_WINDOW,
    ART_X = 8,
    ART_Y = 32,
    ART_WIDTH = 112,
    ART_HEIGHT = 96,
    DAY_CARE_WIDTH = 120,
    DAY_CARE_HEIGHT = 104,
    ART_PALETTE = 1,
};

enum
{
    COL_BACKDROP, COL_PAPER, COL_HEADER, COL_INK, COL_MUTED, COL_WHITE,
    COL_ACCENT, COL_LINE, COL_WARNING,
};

static const u16 sPanelPalette[16] =
{
    [COL_BACKDROP] = RGB(29, 30, 27),
    [COL_PAPER]    = RGB(29, 30, 27),
    [COL_HEADER]   = RGB(5, 10, 12),
    [COL_INK]      = RGB(4, 8, 9),
    [COL_MUTED]    = RGB(10, 14, 15),
    [COL_WHITE]    = RGB(31, 31, 29),
    [COL_ACCENT]   = RGB(24, 19, 10),
    [COL_LINE]     = RGB(22, 24, 21),
    [COL_WARNING]  = RGB(21, 6, 4),
};

static const u16 sHousePalette[] = INCGFX_U16("graphics/house_preview/house.pal", ".gbapal");
static const u32 sStarter[] = INCGFX_U32("graphics/house_preview/stage_1.png", ".4bpp");
static const u32 sLoft[] = INCGFX_U32("graphics/house_preview/stage_2.png", ".4bpp");
static const u32 sExpanded[] = INCGFX_U32("graphics/house_preview/stage_3.png", ".4bpp");
static const u16 sDayCarePalette[] = INCGFX_U16("graphics/house_preview/day_care.pal", ".gbapal");
static const u32 sDayCare[] = INCGFX_U32("graphics/house_preview/day_care.png", ".4bpp");

static const struct
{
    const u32 *tiles;
    const u8 *stage;
    const u8 *name;
} sHouses[HOUSE_MAX_STAGE] =
{
    { sStarter,  COMPOUND_STRING("Stage 1"), COMPOUND_STRING("Starter house")  },
    { sLoft,     COMPOUND_STRING("Stage 2"), COMPOUND_STRING("Loft house")     },
    { sExpanded, COMPOUND_STRING("Stage 3"), COMPOUND_STRING("Expanded house") },
};

static const struct BgTemplate sBackground[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .priority = 0 },
};
static const struct WindowTemplate sWindows[] =
{
    { .bg = 0, .width = 30, .height = 20, .paletteNum = 0, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

static void Print(u8 x, u8 y, u8 font, u8 ink, u8 paper, const u8 *text)
{
    // Match the shadow to the paper, so fine strokes stay crisp at GBA resolution.
    const u8 colors[] = {paper, ink, paper};
    AddTextPrinterParameterized3(PREVIEW_WINDOW, font, x, y, colors, TEXT_SKIP_DRAW, text);
}

static void PrintMoney(u8 x, u8 y, u8 ink, u32 amount)
{
    u8 digits[12], text[16], *src, *dst;
    u32 length;
    ConvertIntToDecimalStringN(digits, amount, STR_CONV_MODE_LEFT_ALIGN, 10);
    length = StringLength(digits);
    src = digits;
    dst = StringCopy(text, COMPOUND_STRING("¥"));
    while (length > 0)
    {
        *dst++ = *src++;
        if (--length > 0 && length % 3 == 0)
            *dst++ = CHAR_COMMA;
    }
    *dst = EOS;
    Print(x, y, FONT_NORMAL, ink, COL_PAPER, text);
}

static void DrawPreview(u8 owned)
{
    const u8 index = owned < HOUSE_MAX_STAGE ? owned : HOUSE_MAX_STAGE - 1;
    const u32 price = sDayCarePreview ? HOUSE_DAY_CARE_PRICE
        : (owned == 0 ? HOUSE_BUY_PRICE : House_GetUpgradePrice(HousePlot_GetProperty()));
    const u32 money = GetMoney(&gSaveBlock1Ptr->money);
    const bool32 complete = sDayCarePreview ? HouseDayCare_IsBuilt() : (owned == HOUSE_MAX_STAGE);
    const u16 width = sDayCarePreview ? DAY_CARE_WIDTH : ART_WIDTH;
    const u16 height = sDayCarePreview ? DAY_CARE_HEIGHT : ART_HEIGHT;
    const u8 *action;

    FillWindowPixelBuffer(PREVIEW_WINDOW, PIXEL_FILL(COL_PAPER));
    FillWindowPixelRect(PREVIEW_WINDOW, COL_HEADER, 0, 0, DISPLAY_WIDTH, 25);
    FillWindowPixelRect(PREVIEW_WINDOW, COL_ACCENT, 0, 25, DISPLAY_WIDTH, 2);
    FillWindowPixelRect(PREVIEW_WINDOW, COL_LINE, 130, 35, 1, 90);
    FillWindowPixelRect(PREVIEW_WINDOW, COL_HEADER, 0, 137, DISPLAY_WIDTH, 23);
    // The art has its own palette. Its transparent pixels reveal the paper backdrop.
    FillWindowPixelRect(PREVIEW_WINDOW, COL_BACKDROP, ART_X, ART_Y, width, height);
    BlitBitmapToWindow(PREVIEW_WINDOW, (const u8 *)(sDayCarePreview ? sDayCare : sHouses[index].tiles),
                       ART_X, ART_Y, width, height);
    Print(9, 4, FONT_NORMAL, COL_WHITE, COL_HEADER,
          sDayCarePreview ? COMPOUND_STRING("Route 103 Day Care") : COMPOUND_STRING("Route 103 house"));
    if (!sDayCarePreview)
        Print(185, 5, FONT_SMALL, COL_WHITE, COL_HEADER, sHouses[index].stage);
    Print(134, 34, FONT_NORMAL, COL_INK, COL_PAPER, sDayCarePreview ? COMPOUND_STRING("Day Care") : sHouses[index].name);
    if (complete)
    {
        Print(134, 68, FONT_SMALL, COL_MUTED, COL_PAPER,
              sDayCarePreview ? COMPOUND_STRING("Already open") : COMPOUND_STRING("Fully upgraded"));
        action = COMPOUND_STRING("{A_BUTTON} Back");
    }
    else
    {
        Print(134, 57, FONT_SMALL, COL_MUTED, COL_PAPER, COMPOUND_STRING("Price"));
        PrintMoney(134, 71, COL_INK, price);
        Print(134, 93, FONT_SMALL, COL_MUTED, COL_PAPER, COMPOUND_STRING("Your money"));
        PrintMoney(134, 107, money >= price ? COL_INK : COL_WARNING, money);
        if (sDayCarePreview)
            Print(134, 122, FONT_SMALL, COL_MUTED, COL_PAPER, COMPOUND_STRING("East of the road"));
        else if (owned == 1)
            Print(134, 122, FONT_SMALL, COL_MUTED, COL_PAPER, COMPOUND_STRING("Stairs to upper floor"));
        else if (owned == 2)
            Print(134, 122, FONT_SMALL, COL_MUTED, COL_PAPER, COMPOUND_STRING("Wider ground floor"));
        action = sDayCarePreview ? COMPOUND_STRING("{A_BUTTON} Open Day Care")
            : (owned == 0 ? COMPOUND_STRING("{A_BUTTON} Buy house") : COMPOUND_STRING("{A_BUTTON} Upgrade"));
    }
    Print(9, 140, FONT_NORMAL, COL_WHITE, COL_HEADER, action);
    Print(166, 140, FONT_NORMAL, COL_WHITE, COL_HEADER,
          complete ? COMPOUND_STRING("{B_BUTTON} Back") : COMPOUND_STRING("{B_BUTTON} Cancel"));

    PutWindowTilemap(PREVIEW_WINDOW);
    PutWindowRectTilemapOverridePalette(PREVIEW_WINDOW, ART_X / 8, ART_Y / 8,
                                        width / 8, height / 8, ART_PALETTE);
    CopyWindowToVram(PREVIEW_WINDOW, COPYWIN_FULL);
}

static void CB2_ClosePreview(void)
{
    if (UpdatePaletteFade())
        return;
    SetVBlankCallback(NULL);
    FreeAllWindowBuffers();
    SetMainCallback2(CB2_ReturnToFieldContinueScript);
}

static void CB2_ReadPreview(void)
{
    if (UpdatePaletteFade() || !JOY_NEW(A_BUTTON | B_BUTTON))
        return;
    gSpecialVar_Result = !JOY_NEW(B_BUTTON)
        && (sDayCarePreview ? !HouseDayCare_IsBuilt() : House_GetStage(HousePlot_GetProperty()) < HOUSE_MAX_STAGE);
    PlaySE(SE_SELECT);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    SetMainCallback2(CB2_ClosePreview);
}

static void CB2_InitPreview(void)
{
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ScanlineEffect_Stop();
    CleanupOverworldWindowsAndTilemaps();
    ResetTasks();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBackground, ARRAY_COUNT(sBackground));
    ResetPaletteFade();
    if (!InitWindows(sWindows))
    {
        gSpecialVar_Result = FALSE;
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
        return;
    }
    DeactivateAllTextPrinters();
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    LoadPalette(sPanelPalette, BG_PLTT_ID(0), sizeof(sPanelPalette));
    LoadPalette(sDayCarePreview ? sDayCarePalette : sHousePalette, BG_PLTT_ID(ART_PALETTE), PLTT_SIZE_4BPP);
    DrawPreview(House_GetStage(HousePlot_GetProperty()));
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(TransferPlttBuffer);
    ShowBg(0);
    SetMainCallback2(CB2_ReadPreview);
}

// Called with the script suspended and the field faded out.
void HousePreview_Open(void)
{
    sDayCarePreview = FALSE;
    SetMainCallback2(CB2_InitPreview);
}

void HousePreview_OpenDayCare(void)
{
    sDayCarePreview = TRUE;
    SetMainCallback2(CB2_InitPreview);
}
