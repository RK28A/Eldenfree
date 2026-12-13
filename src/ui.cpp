#include "looks.h"
#include <algorithm>
#include "builds.h"
#include "overlay.h"
#include "features.h"
#include "config.h"
#include "game.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>

namespace ui {

static ImFont* g_body = nullptr;
static ImFont* g_title = nullptr;
static ImFont* g_small = nullptr;

static ImFont* g_head = nullptr;

static ImVec4 C_BG(0.055f, 0.051f, 0.047f, 0.97f);
static ImVec4 C_CARD(0.090f, 0.082f, 0.075f, 1.0f);
static ImVec4 C_LINE(0.235f, 0.204f, 0.153f, 1.0f);
static ImVec4 C_GOLD(0.784f, 0.631f, 0.353f, 1.0f);
static ImVec4 C_GOLD_HI(0.875f, 0.733f, 0.459f, 1.0f);
static ImVec4 C_GOLD_LO(0.478f, 0.380f, 0.212f, 1.0f);
static ImVec4 C_TEXT(0.914f, 0.882f, 0.812f, 1.0f);
static ImVec4 C_DIM(0.604f, 0.565f, 0.494f, 1.0f);
static const ImVec4 C_OK(0.502f, 0.690f, 0.420f, 1.0f);
static const ImVec4 C_BAD(0.784f, 0.333f, 0.239f, 1.0f);
static const ImVec4 C_WARN(0.851f, 0.596f, 0.290f, 1.0f);
static bool s_modern = false;

static ImFont* try_font(const char* file, float size) {
    static const ImWchar ranges[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0x2010, 0x205E, 0x2190, 0x21FF, 0x25A0, 0x25FF, 0};
    char path[MAX_PATH];
#ifdef EF_PREVIEW
    const char* alt = strstr(file, "georgia") ? "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
                    : strstr(file, "seguisb") ? "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"
                    : "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf";
    snprintf(path, sizeof(path), "%s", alt);
#else
    snprintf(path, sizeof(path), "C:\\Windows\\Fonts\\%s", file);
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return nullptr;
#endif
    return ImGui::GetIO().Fonts->AddFontFromFileTTF(path, size, nullptr, ranges);
}

static ImVec4 hsv(float h, float sat, float v, float a = 1.f) {
    ImVec4 r(0, 0, 0, a);
    ImGui::ColorConvertHSVtoRGB(h, std::clamp(sat, 0.f, 1.f), std::clamp(v, 0.f, 1.f), r.x, r.y, r.z);
    return r;
}

static void apply_theme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s_modern = !g_cfg.uiClassic;
    float round = s_modern ? std::clamp(g_cfg.uiRound, 0.f, 1.6f) : 1.f;
    s.WindowRounding = 12.f * round;
    s.ChildRounding = (s_modern ? 11.f : 9.f) * round;
    s.FrameRounding = (s_modern ? 7.f : 6.f) * round;
    s.GrabRounding = 6.f * round;
    s.PopupRounding = 8.f * round;
    s.TabRounding = 6.f * round;
    s.ScrollbarRounding = 8.f;
    s.WindowBorderSize = 1.f;
    s.ChildBorderSize = 1.f;
    s.FrameBorderSize = 0.f;
    s.WindowPadding = ImVec2(22, 18);
    s.FramePadding = ImVec2(12, 7);
    s.ItemSpacing = ImVec2(10, 10);
    s.ItemInnerSpacing = ImVec2(8, 6);
    s.ScrollbarSize = 10.f;
    s.GrabMinSize = 14.f;
    s.TabBarBorderSize = 1.f;
    ImGui::GetIO().FontGlobalScale = s_modern ? std::clamp(g_cfg.uiScale, 0.8f, 1.4f) : 1.f;

    float h = 0.108f, sa = 0.55f, v = 0.784f, k = 1.f, bgA = 0.97f;
    if (s_modern) {
        ImGui::ColorConvertRGBtoHSV(g_cfg.uiAccent[0], g_cfg.uiAccent[1], g_cfg.uiAccent[2], h, sa, v);
        v = std::max(v, 0.45f);
        k = (sa / 0.55f) * std::clamp(g_cfg.uiTint, 0.f, 1.5f);
        bgA = std::clamp(g_cfg.uiBgAlpha, 0.55f, 1.f);
    }
    auto surf = [&](float sat0, float val, float a = 1.f) { return hsv(h, std::min(sat0 * k, 0.62f), val, a); };
    C_GOLD = hsv(h, sa, v);
    C_GOLD_HI = hsv(h, sa * 0.86f, std::min(1.f, v + 0.10f));
    C_GOLD_LO = hsv(h, sa, v * 0.61f);
    C_BG = surf(0.145f, 0.055f, bgA);
    C_CARD = surf(0.167f, 0.090f, s_modern ? std::min(1.f, bgA + 0.02f) : 1.f);
    C_LINE = surf(0.35f, 0.235f);
    C_TEXT = surf(0.11f, 0.914f);
    C_DIM = surf(0.18f, 0.604f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = C_TEXT;
    c[ImGuiCol_TextDisabled] = C_DIM;
    c[ImGuiCol_WindowBg] = C_BG;
    c[ImGuiCol_ChildBg] = C_CARD;
    c[ImGuiCol_PopupBg] = surf(0.14f, 0.07f, 0.98f);
    c[ImGuiCol_Border] = C_LINE;
    c[ImGuiCol_FrameBg] = surf(0.215f, 0.135f);
    c[ImGuiCol_FrameBgHovered] = surf(0.28f, 0.180f);
    c[ImGuiCol_FrameBgActive] = surf(0.31f, 0.210f);
    c[ImGuiCol_CheckMark] = C_GOLD_HI;
    c[ImGuiCol_SliderGrab] = C_GOLD;
    c[ImGuiCol_SliderGrabActive] = C_GOLD_HI;
    c[ImGuiCol_Button] = surf(0.26f, 0.160f);
    c[ImGuiCol_ButtonHovered] = surf(0.35f, 0.235f);
    c[ImGuiCol_ButtonActive] = surf(0.40f, 0.300f);
    c[ImGuiCol_Header] = surf(0.26f, 0.160f);
    c[ImGuiCol_HeaderHovered] = surf(0.295f, 0.200f);
    c[ImGuiCol_HeaderActive] = surf(0.33f, 0.240f);
    c[ImGuiCol_Separator] = C_LINE;
    c[ImGuiCol_Tab] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabHovered] = surf(0.295f, 0.200f);
    c[ImGuiCol_TabSelected] = surf(0.26f, 0.160f);
    c[ImGuiCol_TabSelectedOverline] = C_GOLD;
    c[ImGuiCol_TabDimmed] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TabDimmedSelected] = surf(0.26f, 0.160f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = C_LINE;
    c[ImGuiCol_ScrollbarGrabHovered] = C_GOLD_LO;
    c[ImGuiCol_ScrollbarGrabActive] = C_GOLD;
    c[ImGuiCol_TableHeaderBg] = surf(0.18f, 0.110f);
    c[ImGuiCol_TableBorderLight] = surf(0.31f, 0.16f);
    c[ImGuiCol_TableBorderStrong] = C_LINE;
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 0.018f);
    c[ImGuiCol_NavCursor] = C_GOLD_HI;
}

void setup() {
    ImGuiIO& io = ImGui::GetIO();
    g_body = try_font("segoeui.ttf", 18.f);
    if (!g_body) g_body = io.Fonts->AddFontDefault();
    g_title = try_font("georgiab.ttf", 26.f);
    if (!g_title) g_title = try_font("seguisb.ttf", 26.f);
    if (!g_title) g_title = g_body;
    g_small = try_font("segoeui.ttf", 15.f);
    if (!g_small) g_small = g_body;
    g_head = try_font("seguisb.ttf", 19.f);
    if (!g_head) g_head = g_body;
    io.FontDefault = g_body;
    apply_theme();
}

static void save() { feat::post(feat::Act::SaveCfg); }

static bool slider_f(const char* label, float* v, float lo, float hi, const char* fmt, ImGuiSliderFlags flags = 0) {
    if (!s_modern) return ImGui::SliderFloat(label, v, lo, hi, fmt, flags);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::CalcItemWidth(), h = ImGui::GetFrameHeight(), r = ImGui::GetStyle().FrameRounding;
    float t = hi > lo ? std::clamp((*v - lo) / (hi - lo), 0.f, 1.f) : 0.f;
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), r);
    ImVec4 fill = C_GOLD_LO;
    fill.w = 0.55f;
    if (t > 0.001f) dl->AddRectFilled(p, ImVec2(p.x + std::max(r * 2, w * t), p.y + h), ImGui::GetColorU32(fill), r);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1, 1, 1, 0.04f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(1, 1, 1, 0.07f));
    bool c = ImGui::SliderFloat(label, v, lo, hi, fmt, flags);
    ImGui::PopStyleColor(3);
    return c;
}

static void rs_scroll() {
    float ry = overlay::pad_rstick_y();
    if (std::fabs(ry) < 0.2f) return;
    float v = (std::fabs(ry) - 0.2f) / 0.8f * (ry > 0 ? 1.f : -1.f);
    ImGui::SetScrollY(ImGui::GetScrollY() - v * 1400.f * ImGui::GetIO().DeltaTime);
}

static void pill(const char* text, const ImVec4& col) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::PushFont(g_small);
    ImVec2 ts = ImGui::CalcTextSize(text);
    ImVec2 p = ImGui::GetCursorScreenPos();
    float h = ts.y + 6, w = ts.x + 26;
    ImVec4 bg = col;
    bg.w = 0.14f;
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(bg), h * 0.5f);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(ImVec4(col.x, col.y, col.z, 0.45f)), h * 0.5f);
    dl->AddCircleFilled(ImVec2(p.x + 10, p.y + h * 0.5f), 3.2f, ImGui::GetColorU32(col));
    dl->AddText(ImVec2(p.x + 18, p.y + 3), ImGui::GetColorU32(col), text);
    ImGui::Dummy(ImVec2(w, h));
    ImGui::PopFont();
}

static float s_cardTitleY = 0;

static void inline_right_pill(const char* text, const ImVec4& col) {
    ImGui::PushFont(g_small);
    float w = ImGui::CalcTextSize(text).x + 26;
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - w);
    pill(text, col);
}

static void right_pill(const char* text, const ImVec4& col) {
    ImGui::PushFont(g_small);
    float w = ImGui::CalcTextSize(text).x + 26;
    ImGui::PopFont();
    ImVec2 back = ImGui::GetCursorPos();
    float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
    ImGui::SetCursorPos(ImVec2(right - w, s_cardTitleY));
    pill(text, col);
    ImGui::SetCursorPos(back);
}

static void hint(const char* text) {
    ImGui::PushFont(g_small);
    ImGui::PushStyleColor(ImGuiCol_Text, C_DIM);
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
    ImGui::PopFont();
}

static bool text_field(const char* id, const char* hintText, char* buf, size_t n) {
    bool pad = overlay::pad_mode();
    if (pad) ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
    bool r = ImGui::InputTextWithHint(id, hintText, buf, n);
    if (pad) ImGui::PopItemFlag();
    return r;
}

static bool popup_open() { return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel); }

static bool card_begin(const char* id, const char* title, const char* sub = nullptr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
    bool open = ImGui::BeginChild(id, ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleVar();
    s_cardTitleY = ImGui::GetCursorPosY();
    if (s_modern) {
        ImVec2 tp = ImGui::GetCursorScreenPos();
        ImGui::PushFont(g_head);
        float th = ImGui::GetFontSize();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(tp.x - 10, tp.y + 2), ImVec2(tp.x - 7, tp.y + th), ImGui::GetColorU32(C_GOLD), 2.f);
        ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
        ImGui::TextUnformatted(title);
        ImGui::PopStyleColor();
        ImGui::PopFont();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
        ImGui::TextUnformatted(title);
        ImGui::PopStyleColor();
    }
    if (sub) {
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 6);
        float availW = ImGui::GetContentRegionAvail().x;
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (availW > 460.f ? availW - 190.f : availW));
        ImGui::PushFont(g_small);
        ImGui::PushStyleColor(ImGuiCol_Text, C_DIM);
        ImGui::TextWrapped("%s", sub);
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::PopTextWrapPos();
    }
    return open;
}

static void card_end() {
    ImGui::EndChild();
    ImGui::Dummy(ImVec2(0, 2));
}

static bool primary(const char* label, bool enabled = true, float w = 0) {
    if (!enabled) ImGui::BeginDisabled();
    ImGui::PushStyleColor(ImGuiCol_Button, C_GOLD_LO);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, C_GOLD);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, C_GOLD_HI);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.07f, 0.06f, 0.05f, 1.f));
    bool r = ImGui::Button(label, ImVec2(w, 0));
    ImGui::PopStyleColor(4);
    if (!enabled) ImGui::EndDisabled();
    return r;
}

static bool toggle(const char* label, bool* v) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float h = ImGui::GetFrameHeight() * 0.78f, w = h * 1.85f;
    float y = p.y + (ImGui::GetFrameHeight() - h) * 0.5f;
    bool changed = false;
    if (ImGui::InvisibleButton(label, ImVec2(w + 12 + ImGui::CalcTextSize(label, nullptr, true).x, ImGui::GetFrameHeight()), ImGuiButtonFlags_EnableNav)) {
        *v = !*v;
        changed = true;
    }
    ImGuiStorage* st = ImGui::GetStateStorage();
    ImGuiID id = ImGui::GetItemID();
    float t = st->GetFloat(id, *v ? 1.f : 0.f);
    t += ((*v ? 1.f : 0.f) - t) * std::min(1.f, ImGui::GetIO().DeltaTime * 14.f);
    st->SetFloat(id, t);
    ImVec4 off = ImVec4(0.20f, 0.18f, 0.15f, 1.f);
    ImVec4 bg = ImLerp(off, C_GOLD_LO, t);
    if (ImGui::IsItemHovered() || ImGui::IsItemFocused()) bg = ImLerp(bg, C_GOLD, 0.25f);
    dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + w, y + h), ImGui::GetColorU32(bg), h * 0.5f);
    float r = h * 0.5f - 3;
    dl->AddCircleFilled(ImVec2(p.x + h * 0.5f + t * (w - h), y + h * 0.5f), r, ImGui::GetColorU32(ImLerp(C_DIM, C_GOLD_HI, t)));
    const char* end = ImGui::FindRenderedTextEnd(label);
    dl->AddText(ImVec2(p.x + w + 12, p.y + (ImGui::GetFrameHeight() - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(C_TEXT), label, end);
    return changed;
}

static bool mult_slider(const char* label, float* v) {
    ImGui::PushItemWidth(-1);
    char fmt[32];
    snprintf(fmt, sizeof(fmt), "%s  x%%.2f", label);
    bool c = slider_f((std::string("##") + label).c_str(), v, 1.f, 3.f, fmt, ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopItemWidth();
    return c;
}

static void status_row(const char* name, bool ok, const char* detail = nullptr) {
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(name);
    ImGui::TableNextColumn();
    pill(ok ? "OK" : "Introuvable", ok ? C_OK : C_BAD);
    ImGui::TableNextColumn();
    if (detail) {
        ImGui::PushStyleColor(ImGuiCol_Text, C_DIM);
        ImGui::TextUnformatted(detail);
        ImGui::PopStyleColor();
    }
}

static void tab_boss(const feat::Status& st) {
    card_begin("greyoll", "Dragon ancien Greyoll", "Butte des dragons de Greyoll  \xC2\xB7  flags 1050400800 / 1050407800 / 1050400599");
    right_pill(st.greyoll == 1 ? "Vaincu" : st.greyoll == 0 ? "En vie" : "Inconnu",
               st.greyoll == 1 ? C_WARN : st.greyoll == 0 ? C_OK : C_DIM);
    ImGui::Dummy(ImVec2(0, 2));
    if (toggle("R\xC3\xA9" "apparition infinie", &g_cfg.greyollRespawn)) save();
    ImGui::PushItemWidth(-1);
    if (!g_cfg.greyollRespawn) ImGui::BeginDisabled();
    slider_f("##delay", &g_cfg.respawnDelay, 3.f, 60.f, "R\xC3\xA9" "apparition %.0f s apr\xC3\xA8s sa mort");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    if (!g_cfg.greyollRespawn) ImGui::EndDisabled();
    ImGui::PopItemWidth();
    if (primary("Faire r\xC3\xA9" "appara\xC3\xAEtre maintenant", st.flags)) feat::post(feat::Act::ResetGreyoll);
    hint("Remet les 3 flags de Greyoll \xC3\xA0 z\xC3\xA9ro puis te t\xC3\xA9l\xC3\xA9porte \xC3\xA0 la gr\xC3\xA2" "ce du Fort Faroth pour recharger la zone : le dragon revient couch\xC3\xA9, avec sa barre de vie et son butin.");
    card_end();
}

static void patch_toggle(const char* label, bool* v, bool found) {
    if (!found) ImGui::BeginDisabled();
    if (toggle(label, v)) save();
    if (!found) {
        ImGui::EndDisabled();
        ImGui::SameLine();
        pill("Signature introuvable", C_BAD);
    }
}

static void tab_world(const feat::Status& st) {
    card_begin("travel", "D\xC3\xA9placements", "Carte et voyage rapide m\xC3\xAAme avec des ennemis proches, Torrent dans les donjons, t\xC3\xA9l\xC3\xA9portation depuis les mini-donjons.");
    patch_toggle("Carte et voyage rapide en combat", &g_cfg.mapCombat, st.pMap);
    patch_toggle("Torrent partout (donjons)", &g_cfg.rideAnywhere, st.pRide);
    if (toggle("Voyage rapide depuis les mini-donjons", &g_cfg.dungeonWarp)) save();
    card_end();

    card_begin("map", "Carte", "R\xC3\xA9v\xC3\xA8le les fragments de carte. D\xC3\xA9sactiver les cache et fait r\xC3\xA9" "appara\xC3\xAEtre les fragments au pied des st\xC3\xA8les (recharge la zone pour les voir).");
    bool mb = st.mapBase, md = st.mapDlc;
    if (toggle("Carte du jeu de base (surface + souterrain)", &mb)) feat::post(feat::Act::MapBase, mb ? 1 : 0);
    if (toggle("Carte du DLC (Royaume de l'Ombre)", &md)) feat::post(feat::Act::MapDlc, md ? 1 : 0);
    card_end();

    card_begin("graces", "Sites de gr\xC3\xA2" "ce", "Active les sites de gr\xC3\xA2" "ce pour la t\xC3\xA9l\xC3\xA9portation. D\xC3\xA9sactiver les reverrouille tous : recharge ensuite la zone (menu principal puis recharger) pour pouvoir les red\xC3\xA9" "couvrir.");
    bool gb = st.gracesBase, gd = st.gracesDlc;
    if (toggle("Gr\xC3\xA2" "ces du jeu de base (314)", &gb)) feat::post(feat::Act::GracesBase, gb ? 1 : 0);
    if (toggle("Gr\xC3\xA2" "ces du DLC (105)", &gd)) feat::post(feat::Act::GracesDlc, gd ? 1 : 0);
    hint("Fais une copie de ta sauvegarde avant : ces changements sont enregistr\xC3\xA9s dans ta partie.");
    card_end();

    card_begin("bells", "Table ronde  \xC2\xB7  S\xC5\x93urs jumelles", "Les 9 cloches de mineur (pierres de forge [1-4] + pierres sombres [1-5]), comme si tu les avais donn\xC3\xA9" "es.");
    if (primary("D\xC3\xA9" "bloquer la vente des pierres de forge", st.flags)) feat::post(feat::Act::UnlockBells);
    hint("Les pierres, perles et souvenirs \xC3\xA0 obtenir sont dans l'onglet Give.");
    card_end();
}

static char g_filter[64] = "";

static void tab_weapons(const feat::Status& st) {
    feat::g_wantWeapons = true;
    card_begin("dupinfo", "Duplication d'armes", "Seulement les armes pr\xC3\xA9sentes dans ton inventaire, 3 exemplaires maximum par arme (m\xC3\xAAme niveau, m\xC3\xAAme affinit\xC3\xA9).");
    if (!st.itemGib) pill("Fonction d'obtention introuvable", C_BAD);
    ImGui::PushItemWidth(-110);
    text_field("##f", "Rechercher une arme\xE2\x80\xA6", g_filter, sizeof(g_filter));
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if (ImGui::Button("Actualiser", ImVec2(-1, 0))) feat::post(feat::Act::RefreshInv);
    card_end();

    auto rows = feat::weapons();
    if (rows.empty()) {
        hint(st.player ? "Lecture de l'inventaire\xE2\x80\xA6" : "Charge ta partie pour voir ton inventaire.");
        return;
    }
    std::string f = g_filter;
    for (auto& ch : f) ch = (char)tolower((unsigned char)ch);
    ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("weps", 3, tf)) {
        ImGui::TableSetupColumn("Arme", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Exemplaires", ImGuiTableColumnFlags_WidthFixed, 110);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 110);
        ImGui::TableHeadersRow();
        for (auto& r : rows) {
            if (!f.empty()) {
                std::string n = r.name;
                for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                if (n.find(f) == std::string::npos) continue;
            }
            ImGui::PushID((int)r.id);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(r.name.c_str());
            ImGui::TableNextColumn();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float cy = p.y + ImGui::GetFrameHeight() * 0.5f;
            for (int i = 0; i < 3; ++i) {
                ImVec2 c(p.x + 10 + i * 20, cy);
                if (i < r.count) dl->AddCircleFilled(c, 5.5f, ImGui::GetColorU32(r.count >= 3 ? C_WARN : C_GOLD));
                else dl->AddCircle(c, 5.5f, ImGui::GetColorU32(C_LINE), 0, 1.5f);
            }
            ImGui::Dummy(ImVec2(70, ImGui::GetFrameHeight()));
            ImGui::TableNextColumn();
            bool can = r.count < 3 && st.itemGib;
            if (primary(r.count >= 3 ? "Max" : "Dupliquer", can, -1)) feat::post(feat::Act::DupWeapon, r.id);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}

static void tab_menus(const feat::Status& st) {
    auto& menus = feat::game_menus();
    if (!st.menus) pill("Fonction des menus du jeu introuvable", C_BAD);
    ImGui::Dummy(ImVec2(0, 4));
    const char* group = nullptr;
    int col = 0;
    float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    for (size_t i = 0; i < menus.size(); ++i) {
        auto& m = menus[i];
        if (!group || strcmp(group, m.group) != 0) {
            if (group) ImGui::Dummy(ImVec2(0, 4));
            group = m.group;
            col = 0;
            ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
            ImGui::TextUnformatted(m.group);
            ImGui::PopStyleColor();
        }
        if (col == 1) ImGui::SameLine();
        ImGui::PushID((int)i);
        bool first = i == 0 || i == 4;
        bool clicked = first ? primary(m.label, st.menus && st.player, w) : (([&] {
            if (!(st.menus && st.player)) ImGui::BeginDisabled();
            bool r = ImGui::Button(m.label, ImVec2(w, 0));
            if (!(st.menus && st.player)) ImGui::EndDisabled();
            return r;
        })());
        if (clicked) {
            feat::post(feat::Act::OpenMenu, (uint32_t)i);
            feat::g_menuOpen = false;
        }
        ImGui::PopID();
        col ^= 1;
    }
    ImGui::Dummy(ImVec2(0, 4));
    hint("Le panneau se ferme et le menu du jeu s'ouvre, comme \xC3\xA0 un site de gr\xC3\xA2" "ce. La renaissance demande une Larme larvaire, comme chez Rennala.");
    ImGui::Dummy(ImVec2(0, 4));
    card_begin("dupe", "Duplication de cendres gratuite", "Dupliquer une cendre de guerre ne consomme plus de Cendres de guerre perdues.");
    right_pill(st.dupeRows > 0 ? (st.dupeFree ? "Gratuit" : "Co\xC3\xBBt normal") : "Liste introuvable", st.dupeRows > 0 ? (st.dupeFree ? C_OK : C_DIM) : C_BAD);
    if (toggle("Duplication gratuite", &g_cfg.freeAshDupe)) save();
    card_end();
}

static void tab_builds(const feat::Status& st) {
    static char name[48] = "";
    auto list = builds::list();
    card_begin("bsave", "Enregistrer", "Sauvegarde tes stats, ton armure (casque, plastron, gants, jambi\xC3\xA8res) et tes sorts m\xC3\xA9moris\xC3\xA9s.");
    right_pill(st.buildsReady ? "Pr\xC3\xAAt" : "Fonctions du jeu introuvables", st.buildsReady ? C_OK : C_BAD);
    ImGui::PushItemWidth(-1);
    text_field("##bn", "Nom du build (optionnel)", name, sizeof(name));
    ImGui::PopItemWidth();
    if (primary("Enregistrer le build actuel", st.player)) {
        feat::build_save(name, -1);
        name[0] = 0;
    }
    if (toggle("Restaurer aussi les stats au chargement", &g_cfg.buildStats)) save();
    hint("Au chargement, seules les pi\xC3\xA8" "ces et sorts pr\xC3\xA9sents dans ton inventaire sont \xC3\xA9quip\xC3\xA9s : rien n'est cr\xC3\xA9\xC3\xA9. Les armes, talismans et objets ne sont pas touch\xC3\xA9s.");
    card_end();

    if (list.empty()) hint("Aucun build enregistr\xC3\xA9.");
    static const char* sn[8] = {"VIG", "ESP", "END", "FOR", "DEX", "INT", "FOI", "ARC"};
    for (size_t i = 0; i < list.size(); ++i) {
        auto& b = list[i];
        ImGui::PushID((int)i);
        char sub[256], lv[32];
        int o = 0;
        for (int k = 0; k < 8; ++k) o += snprintf(sub + o, sizeof(sub) - o, "%s%s %d", k ? "  " : "", sn[k], b.stats[k]);
        snprintf(lv, sizeof(lv), "Niveau %d", b.level());
        card_begin("b", b.name.c_str(), sub);
        right_pill(lv, C_DIM);
        if (!b.summary.empty()) hint(b.summary.c_str());
        float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.f;
        if (primary("Charger", st.player && st.buildsReady && !st.buildBusy, w)) feat::post(feat::Act::BuildLoad, (uint32_t)i);
        ImGui::SameLine();
        if (!st.player) ImGui::BeginDisabled();
        if (ImGui::Button("\xC3\x89" "craser", ImVec2(w, 0))) feat::build_save(b.name, (int)i);
        if (!st.player) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Supprimer", ImVec2(w, 0))) feat::post(feat::Act::BuildDelete, (uint32_t)i);
        card_end();
        ImGui::PopID();
    }
}

static std::string look_label(int cat) {
    static const char* slot[4] = {"Casque", "Plastron", "Gants", "Jambi\xC3\xA8res"};
    static const uint32_t bare[4] = {10000, 10100, 10200, 10300};
    uint32_t id = g_cfg.look[cat];
    std::string n = id == 0 ? "R\xC3\xA9" "el" : id == bare[cat] ? "Invisible" : looks::piece_name(id);
    if (n.empty()) n = "#" + std::to_string(id);
    if (n.size() > 30) n = n.substr(0, 28) + "\xE2\x80\xA6";
    return std::string(slot[cat]) + "\n" + n;
}

static bool s_cosNow = false, s_cosPrev = false, s_cosHoleOk = false, s_cosRestore = false;
static ImVec4 s_cosHole;
static ImVec2 s_cosSavedPos, s_cosSavedSize;

static void tab_cosmetic(const feat::Status& st) {
    static char filter[48] = "";
    static const uint32_t bare[4] = {10000, 10100, 10200, 10300};
    s_cosNow = true;
    feat::g_cosPreviewT = feat::now();
    ImGuiIO& io = ImGui::GetIO();
    int ls = looks::state();
    ImVec2 o = ImGui::GetCursorScreenPos(), av = ImGui::GetContentRegionAvail();
    float hh = std::clamp(io.DisplaySize.y * 0.66f, 300.f, std::max(300.f, av.y - 130.f));
    float hw = std::clamp(hh * 0.60f, 220.f, std::max(220.f, av.x * 0.42f));
    float cx = io.DisplaySize.x * 0.5f;
    if (cx - hw * 0.5f < o.x + 236.f) cx = o.x + 236.f + hw * 0.5f;
    if (cx + hw * 0.5f > o.x + av.x - 236.f) cx = o.x + av.x * 0.5f;
    float y0 = std::max(o.y + 62.f, io.DisplaySize.y * 0.52f - hh * 0.5f);
    if (y0 + hh + 76.f > o.y + av.y) y0 = std::max(o.y + 62.f, o.y + av.y - hh - 76.f);
    ImVec2 h0(cx - hw * 0.5f, y0), h1(cx + hw * 0.5f, y0 + hh);
    s_cosHole = ImVec4(h0.x, h0.y, h1.x, h1.y);
    s_cosHoleOk = true;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRect(h0, h1, ImGui::GetColorU32(C_GOLD), 6, 0, 2.f);
    float midY = (h0.y + h1.y) * 0.5f;
    float leftW = h0.x - 16 - o.x, rightX = h1.x + 16, rightW = o.x + av.x - rightX;
    float bw = std::clamp(std::min(leftW, rightW), 140.f, 280.f);
    ImVec2 pos[4] = {ImVec2(cx - bw * 0.5f, h0.y - 58), ImVec2(h0.x - 16 - bw, midY - 28), ImVec2(rightX, midY - 28), ImVec2(cx - bw * 0.5f, h1.y + 8)};

    ImGui::SetCursorScreenPos(o);
    ImGui::BeginChild("cl", ImVec2(leftW, std::max(60.f, midY - 40 - o.y)), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    card_begin("look", "Apparence de l'armure", "Change seulement ce qu'on voit : stats, poids et inventaire restent ceux de l'armure r\xC3\xA9" "ellement port\xC3\xA9" "e. Remis automatiquement \xC3\xA0 chaque lancement.");
    right_pill(ls == 1 ? (g_cfg.lookOn ? "Actif" : "Inactif") : ls == 0 ? "Initialisation" : "Indisponible", ls == 1 ? (g_cfg.lookOn ? C_OK : C_DIM) : ls == 0 ? C_WARN : C_BAD);
    if (toggle("Apparence personnalis\xC3\xA9" "e", &g_cfg.lookOn)) save();
    {
        static char sfilter[48] = "";
        bool can = ls == 1 && looks::catalog_ready();
        if (primary("Choisir un ensemble complet\xE2\x80\xA6", can)) {
            sfilter[0] = 0;
            ImGui::OpenPopup("fullset");
        }
        ImGui::SetNextWindowSize(ImVec2(std::min(620.f, io.DisplaySize.x * 0.5f), std::min(720.f, io.DisplaySize.y * 0.75f)));
        if (ImGui::BeginPopup("fullset")) {
            ImGui::PushFont(g_title);
            ImGui::TextUnformatted("Ensembles complets");
            ImGui::PopFont();
            ImGui::PushItemWidth(-1);
            text_field("##sf", "Rechercher un ensemble\xE2\x80\xA6", sfilter, sizeof(sfilter));
            ImGui::PopItemWidth();
            ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.f, 0.5f));
            if (ImGui::Selectable("Tout remettre en r\xC3\xA9" "el", false, 0, ImVec2(0, 38))) {
                for (int c = 0; c < 4; ++c) g_cfg.look[c] = 0;
                save();
                ImGui::CloseCurrentPopup();
            }
            ImGui::Separator();
            ImGui::BeginChild("slist", ImVec2(0, 0), ImGuiChildFlags_NavFlattened);
            rs_scroll();
            std::string f = sfilter;
            for (auto& ch : f) ch = (char)tolower((unsigned char)ch);
            auto& fs = looks::full_sets();
            for (size_t i = 0; i < fs.size(); ++i) {
                if (!f.empty()) {
                    std::string n = fs[i].name;
                    for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                    if (n.find(f) == std::string::npos) continue;
                }
                ImGui::PushID((int)i);
                char lab[160];
                snprintf(lab, sizeof(lab), "%s  (%d pi\xC3\xA8" "ces)", fs[i].name.c_str(), fs[i].pieces);
                if (ImGui::Selectable(lab, false, 0, ImVec2(0, 38))) {
                    looks::apply_full_set(i);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }
    }
    if (ImGui::Button("R\xC3\xA9" "appliquer l'apparence", ImVec2(-1, 0))) looks::request_refresh();
    if (ls != 1 || !looks::catalog_ready()) {
        std::string stx = "\xC3\x89tat : " + looks::status_text();
        hint(stx.c_str());
    }
    card_end();
    ImGui::EndChild();

    ImGui::SetCursorScreenPos(ImVec2(o.x, midY + 40));
    ImGui::BeginChild("clb", ImVec2(leftW, std::max(40.f, o.y + av.y - midY - 40)), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    card_begin("lhelp", "Aper\xC3\xA7u", "Le cadre montre ton vrai personnage en jeu, tourn\xC3\xA9 vers la cam\xC3\xA9ra. Sous le cadre : fl\xC3\xA8" "ches pour le faire pivoter, - et + pour reculer ou rapprocher la cam\xC3\xA9ra.");
    ImGui::PushItemWidth(-1);
    slider_f("##cd", &g_cfg.cosDist, 1.5f, 10.f, "Distance cam\xC3\xA9ra  %.1f m");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    card_end();
    ImGui::EndChild();

    ImGui::SetCursorScreenPos(ImVec2(rightX, o.y));
    ImGui::BeginChild("cr", ImVec2(rightW, std::max(60.f, midY - 40 - o.y)), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    card_begin("lsave", "Enregistrer la tenue", "Garde l'apparence actuelle sous un nom.");
    static char name[48] = "";
    ImGui::PushItemWidth(-1);
    text_field("##ln", "Nom de la tenue (optionnel)", name, sizeof(name));
    ImGui::PopItemWidth();
    if (primary("Enregistrer", true)) {
        looks::add_set(name);
        name[0] = 0;
    }
    card_end();
    ImGui::EndChild();

    ImGui::SetCursorScreenPos(ImVec2(rightX, midY + 40));
    ImGui::BeginChild("crb", ImVec2(rightW, std::max(40.f, o.y + av.y - midY - 40)), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    card_begin("lsets", "Tenues enregistr\xC3\xA9" "es");
    auto sets = looks::sets();
    if (sets.empty()) hint("Aucune tenue enregistr\xC3\xA9" "e.");
    for (size_t i = 0; i < sets.size(); ++i) {
        ImGui::PushID((int)i);
        if (i) ImGui::Separator();
        ImGui::TextUnformatted(sets[i].name.c_str());
        float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (ImGui::Button("Charger", ImVec2(w, 0))) looks::load_set(i);
        ImGui::SameLine();
        if (ImGui::Button("Supprimer", ImVec2(w, 0))) looks::remove_set(i);
        ImGui::PopID();
    }
    card_end();
    ImGui::EndChild();

    for (int cat = 0; cat < 4; ++cat) {
        ImGui::SetCursorScreenPos(pos[cat]);
        ImGui::PushID(cat);
        if (ls != 1) ImGui::BeginDisabled();
        bool custom = g_cfg.lookOn && g_cfg.look[cat];
        if (custom) ImGui::PushStyleColor(ImGuiCol_Button, C_GOLD_LO);
        if (ImGui::Button(look_label(cat).c_str(), ImVec2(bw, 50))) {
            filter[0] = 0;
            ImGui::OpenPopup("pick");
        }
        if (custom) ImGui::PopStyleColor();
        if (ls != 1) ImGui::EndDisabled();
        ImGui::SetNextWindowSize(ImVec2(std::min(620.f, io.DisplaySize.x * 0.5f), std::min(720.f, io.DisplaySize.y * 0.75f)));
        if (ImGui::BeginPopup("pick")) {
            ImGui::PushFont(g_title);
            ImGui::TextUnformatted(look_label(cat).substr(0, look_label(cat).find('\n')).c_str());
            ImGui::PopFont();
            ImGui::PushItemWidth(-1);
            text_field("##pf", "Rechercher une pi\xC3\xA8" "ce\xE2\x80\xA6", filter, sizeof(filter));
            ImGui::PopItemWidth();
            auto choose = [&](uint32_t id) {
                g_cfg.look[cat] = id;
                if (id) g_cfg.lookOn = true;
                save();
                ImGui::CloseCurrentPopup();
            };
            ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.f, 0.5f));
            const ImVec2 rowSz(0, 38);
            if (ImGui::Selectable("R\xC3\xA9" "el (pas de changement)", g_cfg.look[cat] == 0, 0, rowSz)) choose(0);
            if (ImGui::Selectable("Invisible", g_cfg.look[cat] == bare[cat], 0, rowSz)) choose(bare[cat]);
            ImGui::Separator();
            ImGui::BeginChild("plist", ImVec2(0, 0), ImGuiChildFlags_NavFlattened);
            rs_scroll();
            if (!looks::catalog_ready()) {
                std::string stx = "Liste pas encore pr\xC3\xAAte : " + looks::status_text();
                hint(stx.c_str());
            } else if (looks::catalog(cat).empty()) {
                hint("Aucune pi\xC3\xA8" "ce trouv\xC3\xA9" "e pour cet emplacement.");
            } else {
                std::string f = filter;
                for (auto& ch : f) ch = (char)tolower((unsigned char)ch);
                for (auto& p : looks::catalog(cat)) {
                    if (!f.empty()) {
                        std::string n = p.name;
                        for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                        if (n.find(f) == std::string::npos) continue;
                    }
                    ImGui::PushID((int)p.id);
                    if (ImGui::Selectable(p.name.c_str(), g_cfg.look[cat] == p.id, 0, rowSz)) choose(p.id);
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    float dt = io.DeltaTime;
    float fh = ImGui::GetFrameHeight();
    ImGui::SetCursorScreenPos(ImVec2(h0.x, h1.y + 8));
    ImGui::ArrowButton("rotl", ImGuiDir_Left);
    if (ImGui::IsItemActive()) feat::g_cosYaw = feat::g_cosYaw.load() - 2.5f * dt;
    ImGui::SetCursorScreenPos(ImVec2(h0.x, h1.y + 12 + fh));
    ImGui::Button("-##zo", ImVec2(fh, fh));
    if (ImGui::IsItemActive()) g_cfg.cosDist = std::min(10.f, g_cfg.cosDist + 3.f * dt);
    if (ImGui::IsItemDeactivated()) save();
    ImGui::SetCursorScreenPos(ImVec2(h1.x - fh, h1.y + 8));
    ImGui::ArrowButton("rotr", ImGuiDir_Right);
    if (ImGui::IsItemActive()) feat::g_cosYaw = feat::g_cosYaw.load() + 2.5f * dt;
    ImGui::SetCursorScreenPos(ImVec2(h1.x - fh, h1.y + 12 + fh));
    ImGui::Button("+##zi", ImVec2(fh, fh));
    if (ImGui::IsItemActive()) g_cfg.cosDist = std::max(1.5f, g_cfg.cosDist - 3.f * dt);
    if (ImGui::IsItemDeactivated()) save();
    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(av);
    (void)st;
}

static void tab_torrent(const feat::Status& st) {
    card_begin("tor", "Vitesse de Torrent", "Un seul multiplicateur pour toutes les allures de Torrent (marche, trot, galop). Limit\xC3\xA9 \xC3\xA0 x3.");
    right_pill(!st.player ? "Hors partie" : st.mounted ? "\xC3\x80 cheval" : "\xC3\x80 pied", st.mounted ? C_OK : C_DIM);
    if (toggle("Activer", &g_cfg.torrentSpeed)) save();
    ImGui::Dummy(ImVec2(0, 2));
    mult_slider("Vitesse", &g_cfg.torrentMult);
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    card_end();

    card_begin("torfly", "Vol", "Sur Torrent : maintiens Saut (F / A) pour voler, maintiens encore pour atterrir. Torrent regarde l\xC3\xA0 o\xC3\xB9 regarde la cam\xC3\xA9ra : la cam\xC3\xA9ra choisit la direction, le stick de d\xC3\xA9placement sert seulement \xC3\xA0 avancer ou reculer.");
    right_pill(st.flying ? "En vol" : "Au sol", st.flying ? C_OK : C_DIM);
    if (toggle("Vol sur Torrent", &g_cfg.torrentFly)) save();
    hint("Vitesse : course normale de Torrent (x le multiplicateur de vitesse s'il est activ\xC3\xA9).");
    card_end();

    card_begin("torjump", "Saut infini", "Torrent peut sauter \xC3\xA0 nouveau en l'air, sans limite.");
    patch_toggle("Saut infini sur Torrent", &g_cfg.torrentInfJump, st.pJump);
    hint("Sauter pendant une chute annule la vitesse de chute.");
    card_end();

    card_begin("torjh", "Hauteur de saut", "Multiplie la hauteur des sauts de Torrent. Ind\xC3\xA9pendant du saut infini.");
    if (toggle("Hauteur de saut augment\xC3\xA9" "e", &g_cfg.jumpHeightOn)) save();
    ImGui::PushItemWidth(-1);
    slider_f("##jh", &g_cfg.jumpHeight, 1.f, 10.f, "Hauteur de saut  x%.1f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    card_end();

}

static void tab_player(const feat::Status& st) {
    card_begin("fall", "D\xC3\xA9g\xC3\xA2ts de chute", "Aucun d\xC3\xA9g\xC3\xA2t de chute, \xC3\xA0 pied et sur Torrent, sans limite de hauteur.");
    right_pill(st.fallProtect ? "En chute" : "Pr\xC3\xAAt", st.fallProtect ? C_WARN : C_DIM);
    if (toggle("Aucun d\xC3\xA9g\xC3\xA2t de chute", &g_cfg.noFallDamage)) save();
    hint("Le minuteur de chute du jeu est remis \xC3\xA0 z\xC3\xA9ro en continu, le sol est trait\xC3\xA9 comme sans d\xC3\xA9g\xC3\xA2t de chute, et le personnage (et Torrent) est intouchable pendant la chute et l'atterrissage.");
    card_end();

    card_begin("sprint", "Sprint au stick gauche", "Comme dans Nightreign : clique le stick gauche en te d\xC3\xA9pla\xC3\xA7" "ant pour sprinter sans tenir B, et plus vite que le sprint normal. Manette uniquement.");
    right_pill(st.sprintFast ? "Sprint rapide" : st.sprintLock ? "Sprint verrouill\xC3\xA9" : "Inactif", st.sprintFast ? C_OK : st.sprintLock ? C_WARN : C_DIM);
    if (toggle("Sprint au clic du stick gauche", &g_cfg.fastSprint)) save();
    ImGui::PushItemWidth(-1);
    slider_f("##spm", &g_cfg.sprintMult, 1.f, 3.f, "Vitesse du sprint au stick  x%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    hint("L'acc\xC3\xA9l\xC3\xA9ration part d\xC3\xA8s le clic. Le sprint s'arr\xC3\xAAte quand tu l\xC3\xA2" "ches le stick ou recliques dessus. B fait toujours la roulade. Tant que l'option est activ\xC3\xA9" "e, le clic du stick ne fait plus s'accroupir. Tenir B donne le sprint normal, sans bonus.");
    card_end();

    card_begin("cast", "Cast rapide des buffs", "Acc\xC3\xA9l\xC3\xA8re uniquement les buffs : sorts / incantations de buff, cendres de guerre de buff (hurlements...) et la Fiole merveilleuse. Les attaques gardent leur vitesse normale.");
    char cb[64];
    snprintf(cb, sizeof(cb), "%d cendre(s) buff", st.castAttack);
    right_pill(st.casting ? "Cast en cours" : cb, st.casting ? C_WARN : C_DIM);
    if (toggle("Cast rapide", &g_cfg.fastCast)) save();
    ImGui::PushItemWidth(-1);
    slider_f("##cs", &g_cfg.castSpeed, 2.f, 10.f, "Vitesse du cast  x%.1f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    hint("Sorts : type lu dans les donn\xC3\xA9" "es du jeu. Cendres de guerre : au 1er usage, si un effet durable appara\xC3\xAEt sur toi c'est un buff. Rapide d\xC3\xA8s le 2e lancement.");
    if (ImGui::Button("Oublier les sorts appris")) feat::post(feat::Act::ResetCast);
    card_end();

    card_begin("runes", "Runes \xC3\xA0 la mort", "Tu gardes tes runes quand tu meurs. La tache de sang ne contient rien : pas de duplication.");
    char buf[64];
    snprintf(buf, sizeof(buf), "%u runes", st.runes);
    right_pill(buf, C_GOLD);
    if (toggle("Garder les runes \xC3\xA0 la mort", &g_cfg.keepRunes)) save();
    if (st.runesPending) {
        snprintf(buf, sizeof(buf), "%u runes en attente de restitution\xE2\x80\xA6", st.runesSaved);
        hint(buf);
    }
    card_end();
}

static void give_list_card(const feat::Status& st, int kind, const char* id, const char* title, const char* sub, const char* searchHint, char* filter, size_t fsz) {
    auto al = feat::give_list(kind);
    bool unlocked = st.malenia == 1;
    static const uint32_t cat[2] = {0x40000000u, 0x20000000u};
    card_begin(id, title, sub);
    right_pill(unlocked ? "Malenia vaincue" : st.malenia == 0 ? "Verrouill\xC3\xA9 : bats Malenia" : "\xC3\x89tat inconnu", unlocked ? C_OK : st.malenia == 0 ? C_WARN : C_DIM);
    if (al.empty()) hint(st.player ? "Liste en cours de chargement\xE2\x80\xA6" : "Charge ta partie pour voir la liste.");
    if (!al.empty()) {
        ImGui::PushItemWidth(-1);
        text_field("##f", searchHint, filter, fsz);
        ImGui::PopItemWidth();
        float hw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (primary("Tout le jeu de base", unlocked && st.player, hw)) feat::post(feat::Act::GiveAllKind, (uint32_t)(kind * 2));
        ImGui::SameLine();
        if (primary("Tout le DLC", unlocked && st.player, hw)) feat::post(feat::Act::GiveAllKind, (uint32_t)(kind * 2 + 1));
    }
    std::string af = filter;
    for (auto& ch : af) ch = (char)tolower((unsigned char)ch);
    float w3 = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.f;
    for (int pass = 0; pass < 2; ++pass) {
        int col = 0;
        bool header = false;
        for (auto& e : al) {
            if (e.dlc != (pass == 1)) continue;
            if (!af.empty()) {
                std::string n = e.name;
                for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                if (n.find(af) == std::string::npos) continue;
            }
            if (!header) {
                header = true;
                ImGui::Dummy(ImVec2(0, 4));
                ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
                ImGui::TextUnformatted(pass ? "DLC  \xC2\xB7  Shadow of the Erdtree" : "Jeu de base");
                ImGui::PopStyleColor();
            }
            if (col) ImGui::SameLine();
            ImGui::PushID((int)e.id);
            if (!(unlocked && st.player)) ImGui::BeginDisabled();
            if (ImGui::Button(e.name.c_str(), ImVec2(w3, 0))) feat::post(feat::Act::GiveItem, cat[kind] | e.id);
            if (!(unlocked && st.player)) ImGui::EndDisabled();
            ImGui::PopID();
            col = (col + 1) % 3;
        }
    }
    card_end();
}

static void tab_give(const feat::Status& st) {
    card_begin("gstones", "Pierres de forge", "Pierres de forge [1-8], sombres [1-9] et les deux pierres de dragon ancien (pour +25 et +10).");
    if (primary("Mettre toutes les pierres de forge \xC3\xA0 99", st.player)) feat::post(feat::Act::GiveStones);
    card_end();

    card_begin("grem", "Souvenirs de boss", "Met chaque souvenir de boss \xC3\xA0 99 (ou au maximum autoris\xC3\xA9 par le jeu s'il est plus bas).");
    {
        float hw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (primary("Souvenirs du jeu de base \xC3\xA0 99", st.player, hw)) feat::post(feat::Act::GiveRemembrances, 0);
        ImGui::SameLine();
        if (primary("Souvenirs du DLC \xC3\xA0 99", st.player, hw)) feat::post(feat::Act::GiveRemembrances, 1);
    }
    card_end();

    if (st.dumpling == 0) {
        std::string dt = st.dumplingName.empty() ? "Black Dumpling" : st.dumplingName + "  (Black Dumpling)";
        card_begin("gdump", dt.c_str(), "Casque au taux de butin de 0,5 %. Un seul exemplaire : ce bouton dispara\xC3\xAEt d\xC3\xA8s que tu l'as dans ton inventaire.");
        if (primary("Obtenir ce casque", st.player)) feat::post(feat::Act::GiveDumpling);
        card_end();
    } else if (st.dumpling == 1) {
        hint("Black Dumpling : d\xC3\xA9j\xC3\xA0 dans ton inventaire.");
    } else if (st.dumpling == -1) {
        hint("Black Dumpling : casque introuvable dans les param\xC3\xA8tres du jeu.");
    }

    card_begin("gbell", "Cloche d'invocation d'esprits", "Si tu t'es donn\xC3\xA9 la cloche avec un outil de triche, le jeu n'a pas not\xC3\xA9 que tu l'as obtenue et refuse les invocations. Ce bouton active ce marqueur (et donne la cloche si elle manque).");
    if (primary("R\xC3\xA9parer la cloche d'invocation", st.player && st.flags)) feat::post(feat::Act::FixBell);
    card_end();

    auto fams = feat::bell_families();
    char title[64];
    snprintf(title, sizeof(title), "Perles clochettes (%zu familles)", fams.size());
    card_begin("gbells", title, "Donne les perles d'une famille (celles que tu n'as pas d\xC3\xA9j\xC3\xA0). Il reste \xC3\xA0 les remettre aux S\xC5\x93urs jumelles \xC3\xA0 la Table ronde pour d\xC3\xA9" "bloquer la vente.");
    if (fams.empty()) hint(st.player ? "Liste des perles en cours de chargement\xE2\x80\xA6" : "Charge ta partie pour voir les perles.");
    static char bfilter[48] = "";
    if (fams.size() > 10) {
        ImGui::PushItemWidth(-1);
        text_field("##bf", "Rechercher une famille de perles\xE2\x80\xA6", bfilter, sizeof(bfilter));
        ImGui::PopItemWidth();
    } else {
        bfilter[0] = 0;
    }
    std::string bf = bfilter;
    for (auto& ch : bf) ch = (char)tolower((unsigned char)ch);
    float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    int shown = 0;
    for (int pass = 0; pass < 2; ++pass) {
        int col = 0;
        bool header = false;
        for (size_t i = 0; i < fams.size(); ++i) {
            if (fams[i].dlc != (pass == 1)) continue;
            if (!bf.empty()) {
                std::string n = fams[i].label;
                for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                if (n.find(bf) == std::string::npos) continue;
            }
            if (!header) {
                header = true;
                ImGui::Dummy(ImVec2(0, 4));
                ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
                ImGui::TextUnformatted(pass ? "DLC  \xC2\xB7  Shadow of the Erdtree" : "Jeu de base");
                ImGui::PopStyleColor();
            }
            if (col) ImGui::SameLine();
            ImGui::PushID((int)i);
            char lab[160];
            if (fams[i].ids.size() > 1) snprintf(lab, sizeof(lab), "%s  \xC3\x97%zu", fams[i].label.c_str(), fams[i].ids.size());
            else snprintf(lab, sizeof(lab), "%s", fams[i].label.c_str());
            if (!st.player) ImGui::BeginDisabled();
            if (ImGui::Button(lab, ImVec2(w, 0))) feat::post(feat::Act::GiveBells, (uint32_t)i);
            if (!st.player) ImGui::EndDisabled();
            ImGui::PopID();
            col ^= 1;
            ++shown;
        }
    }
    if (!fams.empty() && !shown) hint("Aucune famille ne correspond \xC3\xA0 la recherche.");
    card_end();

    {
        auto al = feat::ashes();
        bool unlocked = st.malenia == 1;
        card_begin("gash", "Cendres de guerre", "Toutes les cendres de guerre du jeu, \xC3\xA0 l'unit\xC3\xA9. Seule condition : avoir vaincu Malenia. Les comp\xC3\xA9tences propres aux armes de boss ne sont pas des cendres et n'en font pas partie.");
        right_pill(unlocked ? "Malenia vaincue" : st.malenia == 0 ? "Verrouill\xC3\xA9 : bats Malenia" : "\xC3\x89tat inconnu", unlocked ? C_OK : st.malenia == 0 ? C_WARN : C_DIM);
        if (al.empty()) hint(st.player ? "Liste des cendres en cours de chargement\xE2\x80\xA6" : "Charge ta partie pour voir les cendres.");
        static char afilter[48] = "";
        if (!al.empty()) {
            ImGui::PushItemWidth(-1);
            text_field("##af", "Rechercher une cendre de guerre\xE2\x80\xA6", afilter, sizeof(afilter));
            ImGui::PopItemWidth();
            float hw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (primary("Toutes celles du jeu de base", unlocked && st.player, hw)) feat::post(feat::Act::GiveAllAshes, 0);
            ImGui::SameLine();
            if (primary("Toutes celles du DLC", unlocked && st.player, hw)) feat::post(feat::Act::GiveAllAshes, 1);
        }
        std::string af = afilter;
        for (auto& ch : af) ch = (char)tolower((unsigned char)ch);
        float w3 = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.f;
        for (int pass = 0; pass < 2; ++pass) {
            int col = 0;
            bool header = false;
            for (auto& e : al) {
                if (e.dlc != (pass == 1)) continue;
                if (!af.empty()) {
                    std::string n = e.name;
                    for (auto& ch : n) ch = (char)tolower((unsigned char)ch);
                    if (n.find(af) == std::string::npos) continue;
                }
                if (!header) {
                    header = true;
                    ImGui::Dummy(ImVec2(0, 4));
                    ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
                    ImGui::TextUnformatted(pass ? "DLC  \xC2\xB7  Shadow of the Erdtree" : "Jeu de base");
                    ImGui::PopStyleColor();
                }
                if (col) ImGui::SameLine();
                ImGui::PushID((int)e.id);
                if (!(unlocked && st.player)) ImGui::BeginDisabled();
                if (ImGui::Button(e.name.c_str(), ImVec2(w3, 0))) feat::post(feat::Act::GiveAsh, e.id);
                if (!(unlocked && st.player)) ImGui::EndDisabled();
                ImGui::PopID();
                col = (col + 1) % 3;
            }
        }
        card_end();
    }
    {
        static char sf[48] = "", tf[48] = "";
        give_list_card(st, 0, "gspells", "Sorts et incantations", "Tous les sorts \xC3\xA0 l'unit\xC3\xA9 ou par lot. Seule condition : avoir vaincu Malenia.", "Rechercher un sort\xE2\x80\xA6", sf, sizeof(sf));
        give_list_card(st, 1, "gtalis", "Talismans", "Tous les talismans \xC3\xA0 l'unit\xC3\xA9 ou par lot. Seule condition : avoir vaincu Malenia.", "Rechercher un talisman\xE2\x80\xA6", tf, sizeof(tf));
    }
}

static void tab_plus(const feat::Status& st) {
    card_begin("flail", "Fl\xC3\xA9" "au : rotation acc\xC3\xA9l\xC3\xA9r\xC3\xA9" "e", "Uniquement avec un fl\xC3\xA9" "au en main droite : rotation beaucoup plus rapide (plus de coups par seconde) sans changer ta vitesse de marche, et aucune consommation de PC ni d'endurance. Tout redevient normal d\xC3\xA8s que tu le ranges.");
    right_pill(st.flailActive ? "En rotation" : st.flailHeld ? "Fl\xC3\xA9" "au en main" : "Pas de fl\xC3\xA9" "au", st.flailActive ? C_WARN : st.flailHeld ? C_OK : C_DIM);
    if (toggle("Activer", &g_cfg.flailSpin)) save();
    ImGui::PushItemWidth(-1);
    slider_f("##fm", &g_cfg.flailMult, 1.f, 20.f, "Vitesse de rotation  x%.1f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    hint("Rotation du Fl\xC3\xA9" "au d'armes reconnue directement ; les autres fl\xC3\xA9" "aux sont appris \xC3\xA0 la 1re utilisation.");
    if (ImGui::Button("Oublier les animations du fl\xC3\xA9" "au")) feat::post(feat::Act::ResetFlail);
    card_end();

    card_begin("bloodboil", "Ar\xC3\xB4me de sang bouillant", "Remplit ton inventaire au maximum autoris\xC3\xA9 par le jeu. Rappuie apr\xC3\xA8s en avoir utilis\xC3\xA9 pour recompl\xC3\xA9ter.");
    if (primary("Obtenir le maximum", st.itemGib && st.player)) feat::post(feat::Act::GiveBloodboil);
    card_end();

    card_begin("weight", "Charge d'\xC3\xA9quipement", "Augmente ton poids d'\xC3\xA9quipement maximal (roulade l\xC3\xA9g\xC3\xA8re avec des armures lourdes).");
    char b[64];
    snprintf(b, sizeof(b), "%.1f max", st.equipLoad);
    right_pill(b, C_GOLD);
    ImGui::PushItemWidth(-1);
    slider_f("##wm", &g_cfg.weightMult, 1.f, 10.f, "Multiplicateur  x%.1f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    hint(st.equipLoadBase > 0 ? "Appliqu\xC3\xA9 comme un vrai effet de jeu (m\xC3\xAAme m\xC3\xA9" "canisme que le talisman de la Jarre g\xC3\xA9" "ante)." : "Effet du talisman de la Jarre g\xC3\xA9" "ante introuvable pour l'instant (charge ta partie).");
    card_end();
}

static void tab_diag(const feat::Status& st) {
    if (ImGui::BeginTable("diag", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 130);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
        char b[64];
        {
            char db[48];
            snprintf(db, sizeof(db), "%d", st.deaths);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Nombre de morts");
            ImGui::TableNextColumn();
            pill(st.deaths >= 0 ? db : "?", C_GOLD);
            ImGui::TableNextColumn();
        }
        status_row("Signatures de base", st.core);
        status_row("Event flags", st.flags);
        snprintf(b, sizeof(b), "%zu tables", st.paramCount);
        status_row("Params", st.params, b);
        snprintf(b, sizeof(b), "WorldChrMan+0x%X", st.playerOff < 0 ? 0 : st.playerOff);
        status_row("Personnage", st.player, st.playerOff >= 0 ? b : "charge ta partie");
        status_row("ItemGib", st.itemGib);
        status_row("Menus du jeu", st.menus);
        status_row("T\xC3\xA9l\xC3\xA9portation", st.warp);
        status_row("Patch carte en combat", st.pMap);
        status_row("Patch Torrent partout", st.pRide);
        status_row("Patch Torrent zones sp\xC3\xA9" "ciales", st.pRide2);
        status_row("Patch Torrent sur objets (monde ouvert)", st.pRide3);
        char rg[48];
        snprintf(rg, sizeof(rg), "%d acc\xC3\xA8s rep\xC3\xA9r\xC3\xA9s", st.rideGuardHits);
        status_row("Garde anti-disparition de Torrent", st.rideGuard, st.rideGuard ? rg : "d\xC3\xA9sactiv\xC3\xA9" "e (plus n\xC3\xA9" "cessaire)");
        status_row("Patch saut infini", st.pJump);
        char gm[64];
        snprintf(gm, sizeof(gm), "droite %d  \xC2\xB7  gauche %d", (int)st.gemR, (int)st.gemL);
        status_row("Cendres en main", st.gemR != 0xFFFFFFFF, gm);
        status_row("Duplication de cendres", st.dupeRows > 0);
        status_row("Builds (fonctions d'\xC3\xA9quipement)", st.buildsReady);
        status_row("Cosm\xC3\xA9tique", looks::state() == 1, looks::state() == 0 ? "initialisation" : nullptr);
        status_row("Noms d'armes", st.names);
        status_row("Torrent", st.torrentFound, st.mounted ? "mont\xC3\xA9" : "appelle Torrent pour le d\xC3\xA9tecter");
        ImGui::EndTable();
    }
    if (ImGui::Button("Copier le log dans le presse-papiers", ImVec2(-1, 0))) {
        std::string all = "EldenFree " EF_VERSION "\n";
        for (auto& l : log_tail()) all += l + "\n";
        ImGui::SetClipboardText(all.c_str());
    }
    hint("Journal (EldenFree.log dans %LOCALAPPDATA%\\EldenFree) :");
    ImGui::PushFont(g_small);
    ImGui::BeginChild("logtail", ImVec2(0, 0), ImGuiChildFlags_Borders);
    rs_scroll();
    for (auto& l : log_tail()) ImGui::TextWrapped("%s", l.c_str());
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4) ImGui::SetScrollHereY(1.f);
    ImGui::EndChild();
    ImGui::PopFont();
}

static void tab_interface(const feat::Status&) {
    card_begin("uistyle", "Style du panneau", "Le nouveau style range les sections dans une barre lat\xC3\xA9rale. Le style classique remet les onglets en haut, exactement comme avant.");
    if (toggle("Style classique (onglets en haut)", &g_cfg.uiClassic)) save();
    card_end();

    if (g_cfg.uiClassic) {
        hint("Les r\xC3\xA9glages de couleurs ci-dessous s'appliquent au nouveau style.");
        return;
    }
    card_begin("uicol", "Couleurs", "Choisis un th\xC3\xA8me tout fait ou ta propre couleur d'accent. Les fonds et les bordures se teintent automatiquement.");
    struct Preset { const char* name; float r, g, b; };
    static const Preset presets[] = {{"Or ancien", 0.784f, 0.631f, 0.353f}, {"Braise", 0.890f, 0.455f, 0.220f}, {"Sang", 0.800f, 0.235f, 0.260f},
                                     {"Rose", 0.870f, 0.420f, 0.640f},      {"Am\xC3\xA9thyste", 0.640f, 0.470f, 0.900f}, {"Glace", 0.380f, 0.690f, 0.930f},
                                     {"\xC3\x89meraude", 0.330f, 0.760f, 0.540f}, {"Lune", 0.700f, 0.760f, 0.860f}};
    const int np = (int)(sizeof(presets) / sizeof(presets[0]));
    float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 3) / 4.f;
    for (int i = 0; i < np; ++i) {
        if (i % 4) ImGui::SameLine();
        ImGui::PushID(i);
        ImVec2 p = ImGui::GetCursorScreenPos();
        bool cur = std::fabs(g_cfg.uiAccent[0] - presets[i].r) + std::fabs(g_cfg.uiAccent[1] - presets[i].g) + std::fabs(g_cfg.uiAccent[2] - presets[i].b) < 0.02f;
        if (ImGui::Button("##p", ImVec2(w, 40))) {
            g_cfg.uiAccent[0] = presets[i].r;
            g_cfg.uiAccent[1] = presets[i].g;
            g_cfg.uiAccent[2] = presets[i].b;
            save();
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 pc = ImGui::GetColorU32(ImVec4(presets[i].r, presets[i].g, presets[i].b, 1.f));
        dl->AddCircleFilled(ImVec2(p.x + 20, p.y + 20), 8.f, pc, 20);
        if (cur) dl->AddRect(p, ImVec2(p.x + w, p.y + 40), pc, ImGui::GetStyle().FrameRounding, 0, 2.f);
        dl->AddText(ImVec2(p.x + 36, p.y + (40 - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(C_TEXT), presets[i].name);
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0, 2));
    ImGui::PushItemWidth(-1);
    ImGui::ColorEdit3("##acc", g_cfg.uiAccent, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_NoLabel);
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    slider_f("##tint", &g_cfg.uiTint, 0.f, 1.5f, "Teinte des fonds  x%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    card_end();

    card_begin("uishape", "Forme et taille");
    ImGui::PushItemWidth(-1);
    slider_f("##alpha", &g_cfg.uiBgAlpha, 0.55f, 1.f, "Opacit\xC3\xA9 du fond  %.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    slider_f("##round", &g_cfg.uiRound, 0.f, 1.6f, "Arrondi des coins  x%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    slider_f("##scale", &g_cfg.uiScale, 0.8f, 1.4f, "Taille du texte  x%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit()) save();
    ImGui::PopItemWidth();
    if (ImGui::Button("R\xC3\xA9initialiser l'apparence", ImVec2(-1, 0))) {
        g_cfg.uiAccent[0] = 0.784f;
        g_cfg.uiAccent[1] = 0.631f;
        g_cfg.uiAccent[2] = 0.353f;
        g_cfg.uiBgAlpha = 0.97f;
        g_cfg.uiRound = g_cfg.uiScale = g_cfg.uiTint = 1.f;
        save();
    }
    card_end();
}

struct Section {
    const char* label;
    const char* group;
    const char* sub;
    void (*fn)(const feat::Status&);
};

static const Section kSections[] = {
    {"Boss", "Jeu", "R\xC3\xA9" "apparition des boss", tab_boss},
    {"Monde", "Jeu", "Carte, gr\xC3\xA2" "ces et d\xC3\xA9placements", tab_world},
    {"Torrent", "Jeu", "Vitesse, sauts et vol", tab_torrent},
    {"Joueur", "Jeu", "Chute, runes et cast rapide", tab_player},
    {"Armes", "Objets", "Duplication d'armes", tab_weapons},
    {"Give", "Objets", "Pierres, perles, cendres, sorts et talismans", tab_give},
    {"Builds", "Objets", "Armure, stats et sorts enregistr\xC3\xA9s", tab_builds},
    {"Cosm\xC3\xA9tique", "Apparence", "Apparence de l'armure", tab_cosmetic},
    {"Menus", "Outils", "Menus du jeu \xC3\xA0 distance", tab_menus},
    {"Plus", "Outils", "Charge, fl\xC3\xA9" "au et ar\xC3\xB4me", tab_plus},
    {"Diagnostic", "Outils", "\xC3\x89tat du mod et journal", tab_diag},
    {"Interface", "Outils", "Style et couleurs du panneau", tab_interface},
};
static const int kSectionCount = (int)(sizeof(kSections) / sizeof(kSections[0]));
static const int kClassicOrder[] = {0, 1, 8, 4, 6, 7, 5, 2, 3, 9, 10, 11};
static int s_cur = 0, s_want = -1;

#ifdef EF_PREVIEW
void preview_select(int i) { s_want = i; }
#endif

static bool nav_item(const char* label, bool selected) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x, h = ImGui::GetFontSize() + 18.f;
    bool clicked = ImGui::InvisibleButton(label, ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    bool hov = ImGui::IsItemHovered() || (ImGui::IsItemFocused() && GImGui->NavCursorVisible);
    float r = ImGui::GetStyle().FrameRounding;
    if (selected) {
        ImVec4 bg = C_GOLD_LO;
        bg.w = 0.32f;
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(bg), r);
        dl->AddRectFilled(ImVec2(p.x, p.y + 8), ImVec2(p.x + 3, p.y + h - 8), ImGui::GetColorU32(C_GOLD_HI), 2.f);
    } else if (hov) {
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.05f)), r);
    }
    dl->AddText(ImVec2(p.x + 16, p.y + (h - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(selected ? C_GOLD_HI : hov ? C_TEXT : C_DIM), label);
    return clicked;
}

static void draw_classic(const feat::Status& st, bool navKeys) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    dl->AddRectFilledMultiColor(wp, ImVec2(wp.x + ws.x, wp.y + 90), ImGui::GetColorU32(ImVec4(0.16f, 0.12f, 0.06f, 0.55f)),
                                ImGui::GetColorU32(ImVec4(0.10f, 0.08f, 0.05f, 0.25f)), ImGui::GetColorU32(ImVec4(0, 0, 0, 0)),
                                ImGui::GetColorU32(ImVec4(0, 0, 0, 0)));
    ImGui::PushFont(g_title);
    ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
    ImGui::TextUnformatted("EldenFree");
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::TextColored(C_DIM, EF_VERSION);
    inline_right_pill(st.player ? "En jeu" : st.core ? "En attente de la partie" : "Initialisation", st.player ? C_OK : C_WARN);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 8);
    hint("F10 ou maintenir Menu (manette) pour ouvrir/fermer  \xC2\xB7  LB/RB : onglets  \xC2\xB7  A : valider  \xC2\xB7  B : retour / fermer  \xC2\xB7  curseurs : A puis gauche/droite, B pour finir  \xC2\xB7  stick droit : d\xC3\xA9" "filer");
    ImVec2 lp = ImGui::GetCursorScreenPos();
    dl->AddLine(ImVec2(lp.x, lp.y), ImVec2(lp.x + ImGui::GetContentRegionAvail().x, lp.y), ImGui::GetColorU32(C_GOLD_LO), 1.f);
    ImGui::Dummy(ImVec2(0, 4));

    ImGui::BeginChild("body", ImVec2(0, -34), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    int pos = 0;
    for (int i = 0; i < kSectionCount; ++i)
        if (kClassicOrder[i] == s_cur) pos = i;
    if (navKeys) {
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false)) s_want = kClassicOrder[(pos + kSectionCount - 1) % kSectionCount];
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false)) s_want = kClassicOrder[(pos + 1) % kSectionCount];
    }
    if (ImGui::BeginTabBar("tabs")) {
        for (int i = 0; i < kSectionCount; ++i) {
            int me = kClassicOrder[i];
            ImGuiTabItemFlags fl = (s_want == me) ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(kSections[me].label, nullptr, fl)) {
                s_cur = me;
                ImGui::Dummy(ImVec2(0, 4));
                ImGui::BeginChild("scroll", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
                rs_scroll();
                kSections[me].fn(st);
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
        s_want = -1;
    }
    ImGui::EndChild();
}

static void draw_modern(const feat::Status& st, bool navKeys) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    ImVec4 g0 = C_GOLD_LO, g1 = C_GOLD_LO;
    g0.w = 0.34f;
    g1.w = 0.f;
    ImU32 z = ImGui::GetColorU32(ImVec4(0, 0, 0, 0));
    dl->AddRectFilledMultiColor(wp, ImVec2(wp.x + ws.x * 0.7f, wp.y + 84), ImGui::GetColorU32(g0), z, z, ImGui::GetColorU32(g1));

    ImGui::PushFont(g_title);
    ImGui::PushStyleColor(ImGuiCol_Text, C_GOLD_HI);
    ImGui::TextUnformatted("EldenFree");
    ImGui::PopStyleColor();
    float titleH = ImGui::GetFontSize();
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + titleH - ImGui::GetFontSize() - 2);
    ImGui::TextColored(C_DIM, EF_VERSION);
    inline_right_pill(st.player ? "En jeu" : st.core ? "En attente de la partie" : "Initialisation", st.player ? C_OK : C_WARN);
    ImVec2 lp = ImGui::GetCursorScreenPos();
    float lw = ImGui::GetContentRegionAvail().x;
    dl->AddRectFilledMultiColor(lp, ImVec2(lp.x + lw, lp.y + 2), ImGui::GetColorU32(C_GOLD), z, z, ImGui::GetColorU32(C_GOLD));
    ImGui::Dummy(ImVec2(0, 8));

    if (navKeys) {
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false)) s_want = (s_cur + kSectionCount - 1) % kSectionCount;
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false)) s_want = (s_cur + 1) % kSectionCount;
    }
    static int shown = -1;
    if (s_want >= 0 && s_want < kSectionCount) s_cur = s_want;
    s_want = -1;
    bool pad = overlay::pad_mode();

    float scale = ImGui::GetIO().FontGlobalScale;
    ImGui::BeginChild("body", ImVec2(0, -34), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 12));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 3));
    ImGui::BeginChild("nav", ImVec2(196.f * scale, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoNav);
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
    const char* group = nullptr;
    for (int i = 0; i < kSectionCount; ++i) {
        if (!group || strcmp(group, kSections[i].group) != 0) {
            group = kSections[i].group;
            if (i) ImGui::Dummy(ImVec2(0, 6));
            ImGui::PushFont(g_small);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 6);
            std::string up = group;
            for (auto& ch : up) ch = (char)toupper((unsigned char)ch);
            ImGui::TextColored(C_GOLD_LO, "%s", up.c_str());
            ImGui::PopFont();
        }
        if (nav_item(kSections[i].label, i == s_cur)) s_cur = i;
    }
    ImGui::PopItemFlag();
    {
        ImGui::PushFont(g_small);
        const char* keys = "F10 / Menu : ouvrir\nLB RB : changer de section\nCroix : s\xC3\xA9lectionner\nA : valider   B : retour\nStick droit : d\xC3\xA9" "filer";
        float kh = ImGui::CalcTextSize(keys).y;
        float yb = ImGui::GetWindowHeight() - kh - 14.f;
        if (yb > ImGui::GetCursorPosY() + 8.f) {
            ImGui::SetCursorPos(ImVec2(16.f, yb));
            ImGui::TextColored(C_DIM, "%s", keys);
        }
        ImGui::PopFont();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::SameLine();
    ImGui::BeginChild("content", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    ImGui::PushFont(g_title);
    ImGui::TextUnformatted(kSections[s_cur].label);
    float th = ImGui::GetFontSize();
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + th - ImGui::GetFontSize() - 3);
    ImGui::TextColored(C_DIM, "%s", kSections[s_cur].sub);
    ImGui::Dummy(ImVec2(0, 2));
    ImGui::PushID(s_cur);
    ImGui::BeginChild("scroll", ImVec2(0, 0), ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoBackground);
    if (shown != s_cur) {
        shown = s_cur;
        if (pad) {
            ImGui::FocusWindow(ImGui::GetCurrentWindow());
            ImGui::NavInitWindow(ImGui::GetCurrentWindow(), true);
        }
    }
    rs_scroll();
    kSections[s_cur].fn(st);
    ImGui::EndChild();
    ImGui::PopID();
    ImGui::EndChild();
    ImGui::EndChild();
}

bool draw_menu_button() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 sz(300, 52);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.075f, io.DisplaySize.y * 0.885f));
    ImGui::SetNextWindowSize(sz);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::Begin("##efbtn", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##open", sz, ImGuiButtonFlags_EnableNav);
    bool hov = ImGui::IsItemHovered();
    ImU32 l = ImGui::GetColorU32(ImVec4(0.f, 0.f, 0.f, hov ? 0.55f : 0.35f));
    ImU32 r = ImGui::GetColorU32(ImVec4(0.f, 0.f, 0.f, 0.f));
    dl->AddRectFilledMultiColor(p, ImVec2(p.x + sz.x, p.y + sz.y), l, r, r, l);
    dl->AddLine(ImVec2(p.x, p.y + sz.y - 1), ImVec2(p.x + sz.x * 0.8f, p.y + sz.y - 1), ImGui::GetColorU32(ImVec4(0.6f, 0.52f, 0.36f, 0.45f)));
    ImGui::PushFont(g_title);
    dl->AddText(ImVec2(p.x + 14, p.y + (sz.y - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(hov ? C_GOLD_HI : C_TEXT), "EldenFree");
    ImGui::PopFont();
    ImGui::PushFont(g_small);
    dl->AddText(ImVec2(p.x + 170, p.y + (sz.y - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(C_DIM), "R3 / clic");
    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleVar(2);
    return clicked;
}

void draw() {
    apply_theme();
    ImGuiIO& io = ImGui::GetIO();
    static bool wasPad = false;
    bool padNow = overlay::pad_mode();
    if (padNow && !wasPad) {
        ImGui::SetNextWindowFocus();
        ImGui::SetNavCursorVisible(true);
    }
    wasPad = padNow;
    feat::Status st = feat::status();
    feat::g_wantWeapons = false;
    ImVec2 size(std::clamp(io.DisplaySize.x * 0.55f, 900.f, 1150.f), std::clamp(io.DisplaySize.y * 0.78f, 640.f, 1000.f));
    if (size.x > io.DisplaySize.x * 0.96f) size.x = io.DisplaySize.x * 0.96f;
    if (size.y > io.DisplaySize.y * 0.94f) size.y = io.DisplaySize.y * 0.94f;
    ImGuiWindowFlags wf = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
    bool cos = s_cosPrev;
    if (cos) {
        ImVec2 csz(std::min(io.DisplaySize.x * 0.94f, std::max(1100.f, io.DisplaySize.x * 0.8f)), io.DisplaySize.y * 0.97f);
        ImGui::SetNextWindowSize(csz, ImGuiCond_Always);
        float shift = s_modern ? std::min((196.f * io.FontGlobalScale + 10.f) * 0.5f, std::max(0.f, (io.DisplaySize.x - csz.x) * 0.5f - 4.f)) : 0.f;
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f - shift, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        wf |= ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
    } else if (s_cosRestore) {
        s_cosRestore = false;
        ImGui::SetNextWindowSize(s_cosSavedSize, ImGuiCond_Always);
        ImGui::SetNextWindowPos(s_cosSavedPos, ImGuiCond_Always);
    } else {
        ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSizeConstraints(ImVec2(480, 420), ImVec2(1800, 1400));
    }
    ImGui::Begin("EldenFree", nullptr, wf);
    if (!cos) {
        s_cosSavedPos = ImGui::GetWindowPos();
        s_cosSavedSize = ImGui::GetWindowSize();
    } else {
        ImDrawList* bg = ImGui::GetWindowDrawList();
        ImVec2 a0 = ImGui::GetWindowPos(), a1(a0.x + ImGui::GetWindowSize().x, a0.y + ImGui::GetWindowSize().y);
        ImU32 bc = ImGui::GetColorU32(C_BG);
        if (s_cosHoleOk && s_cosHole.x > a0.x && s_cosHole.z < a1.x && s_cosHole.y > a0.y && s_cosHole.w < a1.y) {
            bg->AddRectFilled(a0, ImVec2(a1.x, s_cosHole.y), bc);
            bg->AddRectFilled(ImVec2(a0.x, s_cosHole.w), a1, bc);
            bg->AddRectFilled(ImVec2(a0.x, s_cosHole.y), ImVec2(s_cosHole.x, s_cosHole.w), bc);
            bg->AddRectFilled(ImVec2(s_cosHole.z, s_cosHole.y), ImVec2(a1.x, s_cosHole.w), bc);
        } else {
            bg->AddRectFilled(a0, a1, bc);
        }
        bg->AddRect(a0, a1, ImGui::GetColorU32(C_GOLD_LO));
    }

    static bool popupPrev = false;
    bool popupNow = popup_open();
    bool anyPopup = popupNow || popupPrev;
    popupPrev = popupNow;
    bool navKeys = !ImGui::IsKeyDown(ImGuiKey_GamepadBack) && !anyPopup && !ImGui::IsAnyItemActive();
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) && !ImGui::IsAnyItemActive() && !anyPopup) {
        feat::g_menuOpen = false;
        if (!feat::g_fromGameMenu) overlay::block_inputs_until_release();
    }
    if (s_modern) draw_modern(st, navKeys);
    else draw_classic(st, navKeys);
    if (s_cosPrev && !s_cosNow) s_cosRestore = true;
    s_cosPrev = s_cosNow;
    s_cosNow = false;

    double age = feat::now() - st.msgTime;
    if (!st.msg.empty() && age < 8.0) {
        float a = age > 6.0 ? (float)(1.0 - (age - 6.0) / 2.0) : 1.f;
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a);
        ImGui::AlignTextToFramePadding();
        {
            ImVec2 dp = ImGui::GetCursorScreenPos();
            float fs = ImGui::GetFontSize(), cy = dp.y + ImGui::GetStyle().FramePadding.y + fs * 0.5f, d = 5.f;
            ImGui::GetWindowDrawList()->AddQuadFilled(ImVec2(dp.x + d, cy - d), ImVec2(dp.x + d * 2, cy), ImVec2(dp.x + d, cy + d), ImVec2(dp.x, cy), ImGui::GetColorU32(C_GOLD_HI));
            ImGui::Dummy(ImVec2(d * 2, fs));
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(st.msg.c_str());
        ImGui::PopStyleVar();
    }
    ImGui::End();
}

}
