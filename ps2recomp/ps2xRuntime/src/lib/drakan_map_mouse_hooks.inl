// Included inside drakan_input_glue.cpp's anonymous namespace after RecompGuest.
// Observe actual Map image submissions; preserve every chained native call.
constexpr uint32_t kMapDrawPc = 0x439b28u;
constexpr uint32_t kMapImagePc = 0x1c1e90u;
constexpr uint32_t kMapPrimitivePc = 0x1d9de8u;
constexpr uint32_t kMapMarkerReturn = 0x43a330u;
constexpr uint32_t kMapSpriteReturn = 0x1c2574u;
constexpr uint32_t kMapStripReturn = 0x1468a0u;

struct MapImageScope {
    bool open = false;
    uint32_t section = 0, index = 0, image = 0, entrySp = 0;
    int frame = -1;
};
MapImageScope g_mapImages[64];
PS2Runtime::RecompiledFunction g_origMapDraw = nullptr, g_origMapImage = nullptr, g_origMapPrimitive = nullptr;

bool mapMouseAllowed(uint8_t* ram) {
    return activeScreenId(ram) == 21 && module().frame().focused && !module().suspended();
}
MapImageScope* mapImageScope(PS2Runtime* rt) {
    const int thread = rt->eeScheduler().currentThreadId();
    return thread >= 0 && thread < 64 ? &g_mapImages[thread] : nullptr;
}
void hookMapDraw(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    static const uint32_t drawPc = drakan_region::guestAddress(kMapDrawPc);
    if (c->pc == drawPc) {
        if (auto* scope = mapImageScope(rt))
            *scope = {};
        if (mapMouseAllowed(ram)) {
            RecompGuest g(ram, c, rt);
            module().menuMouseRw().beginInventoryMap(g, getRegU32(c, 4));
        }
    }
    g_origMapDraw(ram, c, rt);
}
void hookMapImage(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    auto* scope = mapImageScope(rt);
    const uint32_t sp = getRegU32(c, 29) & 0x1fffffffu;
    static const uint32_t imagePc = drakan_region::guestAddress(kMapImagePc);
    static const uint32_t markerReturn = drakan_region::guestAddress(kMapMarkerReturn);
    if (c->pc == imagePc && scope) {
        *scope = {};
        // This call draws the marker with one scale for both dimensions.
        if (getRegU32(c, 31) == markerReturn && mapMouseAllowed(ram) && c->f[12] == 1 && c->f[13] == -1) {
            scope->open = true;
            scope->section = getRegU32(c, 22);
            scope->index = getRegU32(c, 19);
            scope->image = getRegU32(c, 4) & 0x1fffffffu;
            scope->entrySp = sp;
            scope->frame = module().frameNo();
        }
    }
    g_origMapImage(ram, c, rt);
    if (scope && scope->entrySp == sp && c->pc == markerReturn)
        scope->open = false;
}
void hookMapPrimitive(uint8_t* ram, R5900Context* c, PS2Runtime* rt) {
    static const uint32_t primitivePc = drakan_region::guestAddress(kMapPrimitivePc);
    auto* scope = mapImageScope(rt);
    if (c->pc == primitivePc && scope && scope->open && mapMouseAllowed(ram) &&
        scope->frame == module().frameNo()) {
        const uint32_t ra = getRegU32(c, 31), sp = getRegU32(c, 29) & 0x1fffffffu;
        static const uint32_t spriteReturn = drakan_region::guestAddress(kMapSpriteReturn);
        static const uint32_t stripReturn = drakan_region::guestAddress(kMapStripReturn);
        const bool sprite =
            ra == spriteReturn && sp + 0x170u == scope->entrySp && getRegU32(c, 5) == 6 && getRegU32(c, 7) == 2;
        const bool strip =
            ra == stripReturn && sp + 0x180u == scope->entrySp && getRegU32(c, 5) == 5 && getRegU32(c, 7) == 4;
        if (sprite || strip) {
            RecompGuest g(ram, c, rt);
            auto& mouse = module().menuMouseRw();
            const unsigned before = mouse.debug().mapCaptures;
            mouse.captureInventoryMapMarker(g, scope->section, scope->index, scope->image,
                                            getRegU32(c, 6) & 0x1fffffffu, getRegU32(c, 7));
            static unsigned capturesLogged = 0;
            if (mouse.debug().mapCaptures != before && capturesLogged++ < 8)
                ilog("[in-map] native marker frame=%d section=%x index=%u image=%x count=%u capture=%u\n",
                     module().frameNo(), scope->section, scope->index, scope->image, getRegU32(c, 7),
                     mouse.debug().mapCaptures);
        }
    }
    g_origMapPrimitive(ram, c, rt);
}
void installMapMouseHooks(PS2Runtime& rt) {
    if constexpr (!drakan_region::supports(drakan_region::Feature::MapMouse))
        return;
    const uint32_t draw = drakan_region::guestAddress(kMapDrawPc);
    const uint32_t image = drakan_region::guestAddress(kMapImagePc);
    const uint32_t primitive = drakan_region::guestAddress(kMapPrimitivePc);
    g_origMapDraw = rt.lookupFunction(draw);
    g_origMapImage = rt.lookupFunction(image);
    g_origMapPrimitive = rt.lookupFunction(primitive);
    if (!g_origMapDraw || !g_origMapImage || !g_origMapPrimitive ||
        !rt.hasFunction(drakan_region::guestAddress(0x3937c8u)))
        return;
    rt.replaceFunction(draw, &hookMapDraw);
    rt.replaceFunction(image, &hookMapImage);
    rt.replaceFunction(primitive, &hookMapPrimitive);
    module().menuMouseRw().setMapStateQuery([](IGuest& guest, uint32_t record, int& state) {
        return static_cast<RecompGuest&>(guest).mapMarkerState(record, state);
    });
}
