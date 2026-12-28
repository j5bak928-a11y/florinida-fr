// The shapes behind the radio, the cards and the MDT (api.h FlorinidaShape): rounded panels, row icons and pad buttons.
// Icons are flat, ivory with one gold part, like the wheel's own.
namespace shapes {
const ImU32 kIvory = IM_COL32(244,242,236,255), kGold = IM_COL32(224,169,46,255), kCap = IM_COL32(24,29,40,255);

ImU32 Fade(ImU32 col, float a) {
    return (col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(((col >> IM_COL32_A_SHIFT) & 0xFF) * a) << IM_COL32_A_SHIFT);
}

// c: centre, g: half size.
void MenuIcon(ImDrawList* dl, std::uint32_t icon, ImVec2 c, float g, float alpha) {
    const ImU32 ink = Fade(kIvory, alpha), gold = Fade(kGold, alpha);
    const float t = (std::max)(1.2f, g * .2f);
    auto at = [&](float u, float v) { return ImVec2(c.x + u * g, c.y + v * g); };
    auto box = [&](float l, float u, float r, float b, ImU32 col, float round = 0) { dl->AddRectFilled(at(l, u), at(r, b), col, round * g); };
    switch (icon) {
        case FlorinidaMenuRadio:
            box(-.45f, -.35f, .45f, .95f, ink, .16f);
            dl->AddLine(at(-.28f, -.3f), at(-.28f, -.98f), ink, t);
            box(-.28f, -.18f, .28f, .16f, gold);
            break;
        case FlorinidaMenuPin: {
            dl->AddCircleFilled(at(0, -.3f), g * .6f, ink, 28);
            const ImVec2 tip[]{at(-.52f, -.02f), at(.52f, -.02f), at(0, .95f)};
            dl->AddTriangleFilled(tip[0], tip[1], tip[2], ink);
            dl->AddCircleFilled(at(0, -.3f), g * .25f, gold, 20);
            break;
        }
        case FlorinidaMenuGear:
            for (int i = 0; i < 4; ++i) {
                const float a = i * .7853982f, x = std::cos(a) * .92f, y = std::sin(a) * .92f;
                dl->AddLine(at(-x, -y), at(x, y), ink, g * .3f);
            }
            dl->AddCircleFilled(c, g * .66f, ink, 28);
            dl->AddCircleFilled(c, g * .28f, gold, 20);
            break;
        case FlorinidaMenuNotebook:
            box(-.62f, -.9f, .68f, .9f, ink, .12f);
            box(-.62f, -.9f, -.34f, .9f, gold);
            for (float v : {-.42f, -.04f, .34f}) box(-.12f, v, .46f, v + .13f, Fade(kCap, alpha));
            break;
        case FlorinidaMenuLight:
            box(-.92f, .42f, .92f, .72f, ink, .1f);
            dl->PathArcTo(at(0, .42f), g * .56f, -3.14159f, 0, 24);
            dl->PathFillConvex(gold);
            for (float u : {-.72f, 0.f, .72f}) dl->AddLine(at(u * .95f, u ? -.42f : -.42f), at(u * 1.25f, u ? -.8f : -.95f), ink, t);
            break;
        case FlorinidaMenuFire: {
            const ImVec2 out[]{at(.05f,-.98f), at(.5f,-.4f), at(.68f,.2f), at(.5f,.72f), at(0,.95f), at(-.5f,.72f), at(-.68f,.2f), at(-.42f,-.25f), at(-.15f,-.05f)};
            dl->AddConcavePolyFilled(out, 9, ink);
            const ImVec2 in[]{at(.05f,-.02f), at(.34f,.42f), at(.2f,.74f), at(-.18f,.74f), at(-.32f,.42f)};
            dl->AddConvexPolyFilled(in, 5, gold);
            break;
        }
        case FlorinidaMenuCheck: {
            const ImVec2 mark[]{at(-.8f, .05f), at(-.22f, .62f), at(.85f, -.6f)};
            dl->AddPolyline(mark, 3, gold, 0, g * .3f);
            break;
        }
        case FlorinidaMenuCross:
            dl->AddLine(at(-.62f, -.62f), at(.62f, .62f), ink, g * .28f);
            dl->AddLine(at(.62f, -.62f), at(-.62f, .62f), ink, g * .28f);
            break;
        case FlorinidaMenuClock:
            dl->AddCircle(c, g * .84f, ink, 32, g * .2f);
            dl->AddLine(at(0, .06f), at(0, -.52f), gold, g * .2f);
            dl->AddLine(at(-.06f, 0), at(.42f, 0), gold, g * .2f);
            break;
        case FlorinidaMenuPistol: {
            const ImVec2 body[]{at(-1,-.6f), at(1,-.6f), at(1,-.12f), at(.92f,.8f), at(.4f,.8f), at(.3f,-.08f), at(-1,-.08f)};
            dl->AddConcavePolyFilled(body, 7, ink);
            const ImVec2 guard[]{at(-.22f,-.08f), at(-.12f,.32f), at(.34f,.32f)};
            dl->AddPolyline(guard, 3, gold, 0, g * .14f);
            break;
        }
        case FlorinidaMenuShirt: {
            const ImVec2 shirt[]{at(-.34f,-.8f), at(0,-.48f), at(.34f,-.8f), at(.62f,-.68f), at(.98f,-.16f), at(.7f,.12f), at(.52f,-.1f),
                                 at(.52f,.84f), at(-.52f,.84f), at(-.52f,-.1f), at(-.7f,.12f), at(-.98f,-.16f), at(-.62f,-.68f)};
            dl->AddConcavePolyFilled(shirt, 13, ink);
            dl->AddCircleFilled(at(.24f, -.12f), g * .15f, gold, 14);
            break;
        }
        case FlorinidaMenuWrench:
            dl->AddLine(at(-.68f, .68f), at(.2f, -.2f), ink, g * .38f);
            dl->AddCircleFilled(at(-.68f, .68f), g * .19f, ink, 16);
            dl->PathArcTo(at(.42f, -.42f), g * .4f, -.35f, 5.06f, 24);
            dl->PathStroke(gold, g * .3f);
            break;
        case FlorinidaMenuList:
            for (float v : {-.58f, 0.f, .58f}) {
                dl->AddCircleFilled(at(-.74f, v), g * .15f, gold, 14);
                box(-.4f, v - .11f, .88f, v + .11f, ink, .1f);
            }
            break;
        case FlorinidaMenuStation:
            dl->AddTriangleFilled(at(-.98f, -.28f), at(0, -.95f), at(.98f, -.28f), ink);
            for (float u : {-.66f, -.12f, .42f}) box(u, -.16f, u + .24f, .56f, ink);
            box(-.92f, .64f, .92f, .88f, gold);
            break;
        case FlorinidaMenuCone: {
            const ImVec2 cone[]{at(-.14f, -.9f), at(.14f, -.9f), at(.56f, .62f), at(-.56f, .62f)};
            dl->AddConvexPolyFilled(cone, 4, gold);
            const ImVec2 band[]{at(-.26f, -.42f), at(.26f, -.42f), at(.37f, -.02f), at(-.37f, -.02f)};
            dl->AddConvexPolyFilled(band, 4, ink);
            box(-.88f, .62f, .88f, .86f, ink, .08f);
            break;
        }
    }
}

// value: one or more XINPUT_GAMEPAD_* bits. D-pad bits light the arms of one cross; every other button is drawn alone.
bool PadButton(ImDrawList* dl, ImFont* bold, std::uint32_t value, ImVec2 a, ImVec2 b, float alpha) {
    const ImVec2 c((a.x + b.x) * .5f, (a.y + b.y) * .5f);
    const float r = (b.y - a.y) * .5f;
    const ImU32 cap = Fade(kCap, alpha), ivory = Fade(kIvory, alpha), rim = Fade(IM_COL32(244,242,236,120), alpha);
    auto label = [&](const char* s, float size, ImU32 col) { radial::Centred(dl, bold, size, c, col, s, s + std::strlen(s)); };
    auto face = [&](const char* s, ImU32 col) {
        dl->AddCircleFilled(c, r, cap, 32);
        dl->AddCircle(c, r - r * .07f, Fade(col, alpha), 32, (std::max)(1.f, r * .15f));
        label(s, r * 1.32f, Fade(col, alpha));
        return true;
    };
    if (value && !(value & ~0xFu)) {
        const float arm = r * .36f, tip = r * .96f;
        dl->AddRectFilled({c.x - arm, c.y - tip}, {c.x + arm, c.y + tip}, rim, r * .14f);
        dl->AddRectFilled({c.x - tip, c.y - arm}, {c.x + tip, c.y + arm}, rim, r * .14f);
        dl->AddRectFilled({c.x - arm * .8f, c.y - tip * .94f}, {c.x + arm * .8f, c.y + tip * .94f}, cap, r * .1f);
        dl->AddRectFilled({c.x - tip * .94f, c.y - arm * .8f}, {c.x + tip * .94f, c.y + arm * .8f}, cap, r * .1f);
        const float in = arm * .72f, reach = tip * .86f;
        if (value & 1) dl->AddRectFilled({c.x - in, c.y - reach}, {c.x + in, c.y - in}, ivory, r * .06f);
        if (value & 2) dl->AddRectFilled({c.x - in, c.y + in}, {c.x + in, c.y + reach}, ivory, r * .06f);
        if (value & 4) dl->AddRectFilled({c.x - reach, c.y - in}, {c.x - in, c.y + in}, ivory, r * .06f);
        if (value & 8) dl->AddRectFilled({c.x + in, c.y - in}, {c.x + reach, c.y + in}, ivory, r * .06f);
        return true;
    }
    auto pill = [&](const char* s) {
        const float in = r * .22f;
        dl->AddRectFilled({a.x, a.y + in}, {b.x, b.y - in}, ivory, r * .34f);
        label(s, r * 1.05f, cap);
        return true;
    };
    auto stick = [&](const char* s) {
        dl->AddCircleFilled(c, r, ivory, 32);
        dl->AddCircleFilled(c, r * .84f, cap, 32);
        dl->AddCircle(c, r * .66f, rim, 32, (std::max)(1.f, r * .08f));
        label(s, r * .92f, ivory);
        return true;
    };
    switch (value) {
        case 0x1000: return face("A", IM_COL32(120,205,92,255));
        case 0x2000: return face("B", IM_COL32(240,92,82,255));
        case 0x4000: return face("X", IM_COL32(88,165,245,255));
        case 0x8000: return face("Y", IM_COL32(242,196,58,255));
        case 0x0100: return pill("LB");
        case 0x0200: return pill("RB");
        case 0x0040: return stick("LS");
        case 0x0080: return stick("RS");
        case 0x0010:  // Menu
            dl->AddCircleFilled(c, r, cap, 32);dl->AddCircle(c, r * .93f, rim, 32, (std::max)(1.f, r * .1f));
            for (float v : {-.34f, 0.f, .34f}) dl->AddLine({c.x - r * .42f, c.y + v * r}, {c.x + r * .42f, c.y + v * r}, ivory, (std::max)(1.f, r * .14f));
            return true;
        case 0x0020:  // View
            dl->AddCircleFilled(c, r, cap, 32);dl->AddCircle(c, r * .93f, rim, 32, (std::max)(1.f, r * .1f));
            dl->AddRect({c.x - r * .46f, c.y - r * .4f}, {c.x + r * .16f, c.y + r * .16f}, ivory, 0, 0, (std::max)(1.f, r * .12f));
            dl->AddRectFilled({c.x - r * .16f, c.y - r * .14f}, {c.x + r * .48f, c.y + r * .42f}, ivory);
            return true;
    }
    return false;
}

void Draw(ImDrawList* dl, ImFont* bold, const draw::Item& it, float W, float H) {
    const ImVec2 a(it.x * W, it.y * H), b((it.x + it.w) * W, (it.y + it.h) * H);
    const auto kind = static_cast<std::uint32_t>(it.token >> 32), value = static_cast<std::uint32_t>(it.token);
    const float alpha = (it.rgba & 0xFF) / 255.f;
    if (kind == FlorinidaShapeRound) dl->AddRectFilled(a, b, Col(it.rgba), value * .1f * H / 1080.f);
    else if (kind == FlorinidaShapeIcon) {
        const ImVec2 c((a.x + b.x) * .5f, (a.y + b.y) * .5f);
        const float g = (std::min)(b.x - a.x, b.y - a.y) * .5f;
        if (value < FlorinidaIconCount) radial::Icon(dl, value, c, g, alpha > .6f);
        else MenuIcon(dl, value, c, g * .8f, alpha);
    } else if (kind == FlorinidaShapePad) PadButton(dl, bold, value, a, b, alpha);
}
}  // namespace shapes
