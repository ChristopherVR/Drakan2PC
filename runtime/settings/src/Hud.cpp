// Host HUD layers shared by the D3D11 overlay and the portable renderer, see settings/Hud.h.
#include "settings/Hud.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "imgui.h"

namespace dsettings {

void HudLayers::set(HudSlot slot, HudLayer layer) {
    layers_[static_cast<int>(slot)] = std::move(layer);
}

bool HudLayers::anyActive(bool menuOpen) const {
    for (int i = 0; i < static_cast<int>(HudSlot::Count); ++i) {
        const auto& layer = layers_[i];
        if (menuOpen && i >= static_cast<int>(HudSlot::Crosshair))
            break;
        if (layer.draw && (!layer.active || layer.active()))
            return true;
    }
    return false;
}

void HudLayers::draw(const HudView& view, bool menuOpen) const {
    for (int i = 0; i < static_cast<int>(HudSlot::Count); ++i) {
        const auto& layer = layers_[i];
        if (menuOpen && i >= static_cast<int>(HudSlot::Crosshair))
            break;
        if (layer.draw && (!layer.active || layer.active()))
            layer.draw(view);
    }
}

HudLayers& hudLayers() {
    static HudLayers layers;
    return layers;
}

float hudScaleFor(float outputHeight) {
    return std::clamp(outputHeight / 1080.0f, 0.62f, 3.0f);
}

void drawStatsPanel(const std::vector<std::string>& lines, int corner, float w, float h, float scale) {
    if (lines.empty())
        return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float fs = std::max(13.0f, 17.0f * std::max(0.8f, scale));
    float tw = 0.0f;
    for (const auto& l : lines)
        tw = std::max(tw, font->CalcTextSizeA(fs, 100000.0f, 0.0f, l.c_str()).x);
    const float pad = fs * 0.45f, lh = fs * 1.2f;
    const float pw = tw + 2.0f * pad, ph = static_cast<float>(lines.size()) * lh + 2.0f * pad - (lh - fs);
    const float margin = fs * 0.7f;
    const float x0 = (corner == 1 || corner == 3) ? w - margin - pw : margin;
    const float y0 = (corner == 2 || corner == 3) ? h - margin - ph : margin;
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + pw, y0 + ph), IM_COL32(0, 0, 0, 150), fs * 0.25f);
    float y = y0 + pad;
    for (const auto& l : lines) {
        dl->AddText(font, fs, ImVec2(x0 + pad + 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 220), l.c_str());
        dl->AddText(font, fs, ImVec2(x0 + pad, y), IM_COL32(120, 255, 140, 255), l.c_str());
        y += lh;
    }
}

void drawDebugMenuPanel(const std::string& title, const std::vector<DebugMenuRow>& rows, int selected,
                        const std::string& help, float w, float, float scale) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float fs = std::max(13.0f, 17.0f * std::max(0.8f, scale));
    const float hs = fs * 0.8f; // help line
    const auto width = [&](const std::string& s, float size) {
        return font->CalcTextSizeA(size, 100000.0f, 0.0f, s.c_str()).x;
    };
    float nameW = 0.0f, valueW = 0.0f;
    for (const auto& r : rows) {
        nameW = std::max(nameW, width(r.name, fs));
        valueW = std::max(valueW, width(r.value, fs));
    }
    const float pad = fs * 0.45f, lh = fs * 1.2f, gap = fs * 1.5f;
    const float pw = std::max({nameW + gap + valueW, width(title, fs), width(help, hs)}) + 2.0f * pad;
    const float ph = (static_cast<float>(rows.size()) + 1.0f) * lh + hs * 1.4f + 2.0f * pad;
    const float margin = fs * 0.7f;
    const float x0 = w - margin - pw, y0 = margin;
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + pw, y0 + ph), IM_COL32(0, 0, 0, 170), fs * 0.25f);
    const auto text = [&](float x, float y, float size, ImU32 col, const std::string& s) {
        dl->AddText(font, size, ImVec2(x + 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 220), s.c_str());
        dl->AddText(font, size, ImVec2(x, y), col, s.c_str());
    };
    float y = y0 + pad;
    text(x0 + pad, y, fs, IM_COL32(240, 204, 110, 255), title);
    y += lh;
    for (size_t i = 0; i < rows.size(); ++i) {
        const bool sel = static_cast<int>(i) == selected;
        if (sel)
            dl->AddRectFilled(ImVec2(x0 + pad * 0.5f, y - fs * 0.1f), ImVec2(x0 + pw - pad * 0.5f, y + fs * 1.1f),
                              IM_COL32(90, 140, 255, 90), fs * 0.15f);
        const ImU32 col = sel ? IM_COL32(255, 255, 255, 255) : IM_COL32(120, 255, 140, 255);
        text(x0 + pad, y, fs, col, rows[i].name);
        text(x0 + pw - pad - width(rows[i].value, fs), y, fs, col, rows[i].value);
        y += lh;
    }
    text(x0 + pad, y + hs * 0.3f, hs, IM_COL32(200, 200, 200, 255), help);
}

void drawMenuCursor(float x, float y, float scale) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float s = std::max(0.8f, scale) * 22.0f; // arrow height in pixels
    // classic arrow, tip at (x, y): gold fill, dark outline, soft shadow (matches the game's brass menu frame)
    const ImVec2 pts[7] = {ImVec2(0.0f, 0.0f),   ImVec2(0.0f, 0.86f),  ImVec2(0.22f, 0.66f), ImVec2(0.38f, 1.0f),
                           ImVec2(0.52f, 0.94f), ImVec2(0.36f, 0.62f), ImVec2(0.64f, 0.62f)};
    ImVec2 p[7], sh[7];
    for (int i = 0; i < 7; ++i) {
        p[i] = ImVec2(x + pts[i].x * s, y + pts[i].y * s);
        sh[i] = ImVec2(p[i].x + s * 0.07f, p[i].y + s * 0.07f);
    }
    dl->AddTriangleFilled(sh[0], sh[1], sh[2], IM_COL32(0, 0, 0, 80));
    dl->AddTriangleFilled(sh[0], sh[2], sh[6], IM_COL32(0, 0, 0, 80));
    const ImU32 gold = IM_COL32(240, 204, 110, 255);
    dl->AddTriangleFilled(p[0], p[1], p[2], gold);
    dl->AddTriangleFilled(p[0], p[2], p[6], gold);
    dl->AddTriangleFilled(p[2], p[5], p[6], gold);
    dl->AddTriangleFilled(p[2], p[3], p[4], gold);
    dl->AddTriangleFilled(p[2], p[4], p[5], gold);
    dl->AddPolyline(p, 7, IM_COL32(20, 14, 8, 255), ImDrawFlags_Closed, std::max(1.2f, s * 0.06f));
}

void drawCrosshair(float x, float y, float scale) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float s = std::max(0.8f, scale) * 9.0f; // arm length in pixels
    const float gap = s * 0.45f, th = std::max(1.5f, s * 0.2f);
    const ImU32 ink = IM_COL32(240, 204, 110, 230), shadow = IM_COL32(0, 0, 0, 150);
    const auto arms = [&](float ox, float oy, ImU32 c, float t) {
        dl->AddLine(ImVec2(x + ox - s - gap, y + oy), ImVec2(x + ox - gap, y + oy), c, t);
        dl->AddLine(ImVec2(x + ox + gap, y + oy), ImVec2(x + ox + gap + s, y + oy), c, t);
        dl->AddLine(ImVec2(x + ox, y + oy - s - gap), ImVec2(x + ox, y + oy - gap), c, t);
        dl->AddLine(ImVec2(x + ox, y + oy + gap), ImVec2(x + ox, y + oy + gap + s), c, t);
    };
    arms(1.0f, 1.0f, shadow, th + 1.0f);
    arms(0.0f, 0.0f, ink, th);
    dl->AddCircleFilled(ImVec2(x, y), th * 0.75f, ink);
}

namespace {
// The translucent full-width text band of the subtitles; `top` puts it near the top of the output instead.
void drawBand(const std::string& s, float alpha, float w, float h, float sizeFactor, bool top) {
    if (s.empty() || alpha <= 0.0f)
        return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!(w > 0 && h > 0))
        return;
    const float factor = std::isfinite(sizeFactor) && sizeFactor > 0 ? std::clamp(sizeFactor, 0.5f, 3.0f) : 1.0f;
    // Whole-pixel size and positions: ImGui snaps glyphs to the pixel grid, so a
    // fractional size/position puts letters on different phases and they look jumpy.
    float fs = std::floor(std::max(12.0f, h * 0.040f * factor));
    std::vector<std::string> lines;
    auto wrap = [&]() {
        lines.clear();
        const float maxW = std::min(w * 0.80f, fs * 40.0f);
        const char* p = s.c_str();
        const char* end = p + s.size();
        while (p < end) {
            const char* nl = static_cast<const char*>(memchr(p, '\n', end - p));
            const char* paragraphEnd = nl ? nl : end;
            if (p == paragraphEnd)
                lines.emplace_back();
            while (p < paragraphEnd) {
                const char* cut = font->CalcWordWrapPositionA(fs / font->FontSize, p, paragraphEnd, maxW);
                if (cut <= p) { // guarantee progress without splitting UTF-8
                    cut = p + 1;
                    while (cut < paragraphEnd && (static_cast<unsigned char>(*cut) & 0xc0) == 0x80)
                        ++cut;
                }
                const char* inkEnd = cut;
                while (inkEnd > p && (inkEnd[-1] == ' ' || inkEnd[-1] == '\r' || inkEnd[-1] == '\t'))
                    --inkEnd;
                lines.emplace_back(p, inkEnd);
                p = cut;
                while (p < paragraphEnd && (*p == ' ' || *p == '\t'))
                    ++p;
            }
            p = nl ? nl + 1 : end;
        }
    };
    wrap();
    // Reflow at a smaller size if a long cue would cover the whole image.
    for (int i = 0; i < 12 && fs > 8 && (lines.size() * 1.25f + 1.1f) * fs > h * 0.90f; ++i) {
        fs = std::max(8.0f, fs * 0.85f);
        wrap();
    }
    const float padY = fs * 0.55f;
    const float bandH = lines.empty() ? 2 * padY : fs + (lines.size() - 1) * fs * 1.25f + 2 * padY;
    // Leave a little air under the last line: the host font's descenders and its 1 px
    // shadow reach below the nominal line box, and the clip rect was cutting them.
    const float bandLift = fs * 0.18f;
    const float y0 = top ? h * 0.06f : h * 0.965f - bandH - bandLift, y1 = y0 + bandH + bandLift;
    const int a = static_cast<int>(255.0f * std::clamp(alpha, 0.0f, 1.0f));
    dl->AddRectFilled(ImVec2(0.0f, y0), ImVec2(w, y1), IM_COL32(0, 0, 0, a * 165 / 255));
    // centre every line on its own
    float y = y0 + padY;
    dl->PushClipRect(ImVec2(0, std::max(0.0f, y0)), ImVec2(w, y1), true);
    for (const auto& line : lines) {
        const char* p = line.c_str();
        const char* le = p + line.size();
        const ImVec2 ls = font->CalcTextSizeA(fs, 100000.0f, 0.0f, p, le);
        const ImVec2 pos(std::floor((w - ls.x) * 0.5f), std::floor(y));
        dl->AddText(font, fs, ImVec2(pos.x + 2.0f, pos.y + 2.0f), IM_COL32(0, 0, 0, a), p, le);
        dl->AddText(font, fs, pos, IM_COL32(245, 245, 240, a), p, le);
        y += fs * 1.25f;
    }
    dl->PopClipRect();
}
} // namespace

void drawInputDisplay(const InputDisplayState& s, float w, float h, float scale) {
    if (!(w > 0 && h > 0))
        return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float u = std::max(0.7f, scale); // design units: the diagram is 300 x 150 at 1080p
    const float fs = std::max(13.0f, 16.0f * u);
    std::string keys;
    for (const auto& k : s.keys)
        keys += (keys.empty() ? "" : " + ") + k;
    if (keys.empty())
        keys = s.padConnected ? "-" : "No controller";
    const float keysW = font->CalcTextSizeA(fs, 100000.0f, 0.0f, keys.c_str()).x;
    const float padH = s.padConnected ? 150.0f * u : 0.0f;
    const float pw = std::max(300.0f * u, keysW + 24.0f * u), ph = padH + fs + 20.0f * u;
    const float margin = 18.0f * u;
    const float x0 = w - margin - pw, y0 = h * 0.80f - ph; // above the subtitle band
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + pw, y0 + ph), IM_COL32(0, 0, 0, 150), 8.0f * u);
    const ImU32 off = IM_COL32(255, 255, 255, 70), lit = IM_COL32(255, 205, 90, 255),
                text = IM_COL32(240, 240, 235, 255);
    const ImU32 dark = IM_COL32(20, 20, 20, 255);
    if (s.padConnected) {
        const float ox = x0 + (pw - 300.0f * u) * 0.5f, oy = y0;
        const auto P = [&](float x, float y) { return ImVec2(ox + x * u, oy + y * u); };
        const auto button = [&](float x0d, float y0d, float x1d, float y1d, bool on, const char* label) {
            dl->AddRectFilled(P(x0d, y0d), P(x1d, y1d), on ? lit : IM_COL32(255, 255, 255, 25), 3.0f * u);
            dl->AddRect(P(x0d, y0d), P(x1d, y1d), on ? lit : off, 3.0f * u, 0, 1.5f * u);
            if (label) {
                const float ls = fs * 0.8f;
                const ImVec2 ts = font->CalcTextSizeA(ls, 1000.0f, 0.0f, label);
                const ImVec2 c((P(x0d, 0).x + P(x1d, 0).x - ts.x) * 0.5f, (P(0, y0d).y + P(0, y1d).y - ts.y) * 0.5f);
                dl->AddText(font, ls, c, on ? dark : text, label);
            }
        };
        // Shoulders.
        button(16, 10, 84, 26, s.l2, "L2");
        button(16, 30, 84, 46, s.l1, "L1");
        button(216, 10, 284, 26, s.r2, "R2");
        button(216, 30, 284, 46, s.r1, "R1");
        // D-pad.
        button(43, 56, 57, 72, s.up, nullptr);
        button(43, 88, 57, 104, s.down, nullptr);
        button(27, 73, 43, 87, s.left, nullptr);
        button(57, 73, 73, 87, s.right, nullptr);
        // Select / Start.
        button(118, 62, 142, 72, s.select, nullptr);
        button(158, 62, 182, 72, s.start, nullptr);
        // Face buttons in their PlayStation colours, the symbol drawn on top.
        const auto face = [&](float cx, float cy, bool on, ImU32 colour, int shape) {
            const ImVec2 c = P(cx, cy);
            const float r = 10.0f * u, k = 4.5f * u;
            dl->AddCircleFilled(c, r, on ? colour : IM_COL32(255, 255, 255, 25));
            dl->AddCircle(c, r, on ? colour : off, 0, 1.5f * u);
            const ImU32 sc = on ? dark : colour;
            switch (shape) {
                case 0:
                    dl->AddTriangle(ImVec2(c.x, c.y - k), ImVec2(c.x - k, c.y + k * 0.75f),
                                    ImVec2(c.x + k, c.y + k * 0.75f), sc, 1.5f * u);
                    break;
                case 1:
                    dl->AddCircle(c, k, sc, 0, 1.5f * u);
                    break;
                case 2:
                    dl->AddLine(ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k), sc, 1.5f * u);
                    dl->AddLine(ImVec2(c.x - k, c.y + k), ImVec2(c.x + k, c.y - k), sc, 1.5f * u);
                    break;
                default:
                    dl->AddRect(ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k), sc, 0, 0, 1.5f * u);
                    break;
            }
        };
        face(250, 60, s.triangle, IM_COL32(80, 220, 170, 255), 0);
        face(272, 80, s.circle, IM_COL32(255, 100, 110, 255), 1);
        face(250, 100, s.cross, IM_COL32(120, 170, 255, 255), 2);
        face(228, 80, s.square, IM_COL32(240, 140, 220, 255), 3);
        // Sticks: the ring (lit while clicked) and the stick's position.
        const auto stick = [&](float cx, float cy, float x, float y, bool click) {
            const ImVec2 c = P(cx, cy);
            const float r = 22.0f * u, travel = 14.0f * u;
            dl->AddCircleFilled(c, r, IM_COL32(255, 255, 255, click ? 70 : 20));
            dl->AddCircle(c, r, click ? lit : off, 0, 1.5f * u);
            const float m = std::sqrt(x * x + y * y);
            const float sx = m > 1.0f ? x / m : x, sy = m > 1.0f ? y / m : y;
            const ImVec2 d(c.x + sx * travel, c.y - sy * travel);
            if (m > 0.05f)
                dl->AddLine(c, d, lit, 2.0f * u);
            dl->AddCircleFilled(d, 7.0f * u, m > 0.05f || click ? lit : IM_COL32(200, 200, 200, 160));
        };
        stick(110, 118, s.lx, s.ly, s.l3);
        stick(190, 118, s.rx, s.ry, s.r3);
    }
    const ImVec2 kp(x0 + 12.0f * u, y0 + padH + 10.0f * u);
    dl->AddText(font, fs, ImVec2(kp.x + 1.0f, kp.y + 1.0f), IM_COL32(0, 0, 0, 220), keys.c_str());
    dl->AddText(font, fs, kp, s.keys.empty() ? IM_COL32(200, 200, 200, 160) : text, keys.c_str());
}

void drawSubtitleBand(const std::string& s, float alpha, float w, float h, float sizeFactor) {
    drawBand(s, alpha, w, h, sizeFactor, false);
}

void drawNoticeBand(const std::string& s, float alpha, float w, float h) {
    drawBand(s, alpha, w, h, 1.0f, true);
}

} // namespace dsettings
