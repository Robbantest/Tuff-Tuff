#include "world/room_90s.hpp"

static void buildFloor(MeshBuilder& mb, f32 y) {
    // Huge pine plank floor 38 x 32 centered at origin
    MatStyle st = MatStyle::wood(0xF6EBDCu, 0.62f, 0.28f);
    mb.addQuad({-19, y, 16}, {19, y, 16}, {19, y, -16}, {-19, y, -16}, {0,1,0}, {0,0}, {38,32}, st);
}

static void addFramedPoster(MeshBuilder& frames, MeshBuilder& art, const Vec3& center,
                            f32 w, f32 h, f32 rotY) {
    Mat4 m = Mat4::translate(center) * Mat4::rotateY(rotY);
    frames.setTransform(m);
    art.setTransform(m);
    MatStyle fSt = MatStyle::matte(0x2B303Au, 0.45f);
    f32 ft = 0.14f, fd = 0.10f;
    // Frame bars
    frames.addBox({0, h*0.5f + ft*0.5f, fd*0.5f}, {w + ft*2, ft, fd}, fSt);
    frames.addBox({0, -h*0.5f - ft*0.5f, fd*0.5f}, {w + ft*2, ft, fd}, fSt);
    frames.addBox({-w*0.5f - ft*0.5f, 0, fd*0.5f}, {ft, h, fd}, fSt);
    frames.addBox({w*0.5f + ft*0.5f, 0, fd*0.5f}, {ft, h, fd}, fSt);
    // Poster quad facing +Z
    MatStyle aSt = MatStyle::matte(0xFFFFFFu, 0.65f);
    art.addQuadUV({-w*0.5f, -h*0.5f, fd*0.65f}, {w*0.5f, -h*0.5f, fd*0.65f},
                  {w*0.5f, h*0.5f, fd*0.65f}, {-w*0.5f, h*0.5f, fd*0.65f},
                  {0,0}, {1,0}, {1,1}, {0,1}, aSt);
    frames.resetTransform();
    art.resetTransform();
}

void Room90s::init() {
    MeshBuilder mb; mb.init();

    // 1. Pine floors (Brio sits right on the pine floor at Y=0; Märklin sits on a diorama board at Y=0)
    buildFloor(mb, -0.004f);
    floorBrio = mb.upload();

    mb.clear();
    buildFloor(mb, -0.45f);
    floorMarklin = mb.upload();

    // 2. Märklin green grass diorama table board (21 x 17, top surface at Y = -0.002)
    mb.clear();
    MatStyle grassSt = {rgba_hex(0xFFFFFFu), 0.92f, 0.0f, 0.22f};
    mb.addQuad({-10.6f, -0.002f, 8.6f}, {10.6f, -0.002f, 8.6f},
               {10.6f, -0.002f, -8.6f}, {-10.6f, -0.002f, -8.6f},
               {0,1,0}, {0,0}, {21.2f, 17.2f}, grassSt);
    grassBoard = mb.upload();

    mb.clear();
    MatStyle rim = MatStyle::wood(0xDFC49Bu, 0.58f, 0.35f);
    MatStyle pineWall = MatStyle::wood(0xE8CCA2u, 0.62f, 0.32f);
    MatStyle metalClasp = MatStyle::metal(0xCBD5E1u, 0.25f, 0.88f);
    // Low front (+Z) and right (+X) rims so the default camera view from (+X,+Z) stays unobstructed
    mb.addBox({0, -0.23f, 8.78f}, {21.92f, 0.48f, 0.36f}, rim);
    mb.addBox({10.78f, -0.23f, 0}, {0.36f, 0.48f, 17.2f}, rim);
    // Raised raw pinewood back (-Z) and left (-X) diorama tray walls (like the reference Märklin table!)
    mb.addBox({0, 0.50f, -8.78f}, {21.92f, 1.94f, 0.36f}, pineWall);
    mb.addBox({-10.78f, 0.50f, 0}, {0.36f, 1.94f, 17.2f}, pineWall);
    // Silver metal latch clasp along the back wooden tray wall
    mb.addBox({-0.1f, 0.92f, -8.56f}, {0.72f, 0.22f, 0.08f}, metalClasp);
    mb.addCylinder({-0.38f, 0.92f, -8.52f}, 0.08f, 0.08f, 0.12f, 8, 2, metalClasp);
    // Subtle pinewood moulding strips framing the inset scenic backdrop board
    MatStyle trimWood = MatStyle::wood(0xB89364u, 0.65f, 0.30f);
    mb.addBox({0.33f, 0.72f, -8.56f}, {0.10f, 1.44f, 0.08f}, trimWood);          // vertical divider beside switch boxes
    mb.addBox({5.46f, 1.37f, -8.56f}, {10.28f, 0.07f, 0.08f}, trimWood);         // back top trim
    mb.addBox({-10.56f, 1.37f, 0.0f}, {0.08f, 0.07f, 17.2f}, trimWood);          // left top trim
    mb.addBox({-10.55f, 0.72f, -8.55f}, {0.12f, 1.44f, 0.12f}, trimWood);        // back-left corner moulding
    mb.addBox({0, -0.32f, 0}, {21.2f, 0.26f, 17.2f}, MatStyle::wood(0xA47E56u, 0.72f, 0.25f));
    boardFrame = mb.upload();

    // Painted diorama sky & rolling hills backdrop lining the back-right & left raised pine walls
    mb.clear();
    MatStyle bdSt = {rgba_hex(0xFFFFFFu), 0.90f, 0.0f, 1.0f};
    // Back wall (-Z, right side behind hills)
    mb.addQuadUV({0.38f, 0.0f, -8.57f}, {10.58f, 0.0f, -8.57f},
                 {10.58f, 1.34f, -8.57f}, {0.38f, 1.34f, -8.57f},
                 {0,0}, {1.6f,0}, {1.6f,1}, {0,1}, bdSt);
    // Left wall (-X, full length)
    mb.addQuadUV({-10.57f, 0.0f, 8.58f}, {-10.57f, 0.0f, -8.58f},
                 {-10.57f, 1.34f, -8.58f}, {-10.57f, 1.34f, 8.58f},
                 {0,0}, {2.4f,0}, {2.4f,1}, {0,1}, bdSt);
    marklinBackdrop = mb.upload();

    // Two classic royal-blue Märklin 280 transformers + two grey switch control boxes on the back edge
    MeshBuilder trBody, trFace;
    trBody.init(); trFace.init();
    MatStyle trBlue = MatStyle::paint(0x184CA1u, 0.28f, 0.22f);
    MatStyle trDark = MatStyle::matte(0x181B20u, 0.42f);
    MatStyle trKnobW = MatStyle::matte(0xF1F5F9u, 0.45f);
    MatStyle trGrey = MatStyle::paint(0x5B626Bu, 0.48f, 0.15f);
    MatStyle btnRed = MatStyle::paint(0xDC2626u, 0.30f);
    MatStyle btnGrn = MatStyle::paint(0x16A34Au, 0.30f);
    MatStyle termRed = MatStyle::paint(0xC82824u, 0.35f);
    MatStyle termYel = MatStyle::paint(0xEAB308u, 0.35f);
    MatStyle termBrn = MatStyle::matte(0x5C3A21u, 0.55f);

    const f32 trXs[] = {-7.6f, -5.2f};
    for (f32 tx : trXs) {
        Mat4 tm = Mat4::translate({tx, 0.0f, -7.75f});
        trBody.setTransform(tm);
        trFace.setTransform(tm);
        // Beveled blue steel transformer casing
        trBody.addBeveledBox({0, 0.44f, 0}, {1.72f, 0.88f, 1.48f}, 0.08f, trBlue);
        // Slight raised faceplate rim tilted forward toward the camera
        Mat4 fm = tm * Mat4::translate({0, 0.90f, 0.02f}) * Mat4::rotateX(0.22f);
        trFace.setTransform(fm);
        trFace.addQuadUV({-0.78f, 0.01f, 0.64f}, {0.78f, 0.01f, 0.64f},
                         {0.78f, 0.01f, -0.64f}, {-0.78f, 0.01f, -0.64f},
                         {0,0}, {1,0}, {1,1}, {0,1}, MatStyle::matte(0xFFFFFFu, 0.36f));
        // Black rotary speed dial knob & white pointer notch
        trBody.setTransform(fm);
        trBody.addCylinder({0, 0.14f, -0.10f}, 0.24f, 0.20f, 0.26f, 14, 1, trDark);
        trBody.addBox({0, 0.27f, -0.20f}, {0.04f, 0.03f, 0.16f}, trKnobW);
        // Wire binding posts along right side
        trBody.setTransform(tm);
        trBody.addCylinder({0.90f, 0.24f, 0.32f}, 0.06f, 0.06f, 0.18f, 8, 0, termRed);
        trBody.addCylinder({0.90f, 0.24f, 0.00f}, 0.06f, 0.06f, 0.18f, 8, 0, termYel);
        trBody.addCylinder({0.90f, 0.24f, -0.32f}, 0.06f, 0.06f, 0.18f, 8, 0, termBrn);
        trBody.resetTransform();
        trFace.resetTransform();
    }

    // Two classic grey Märklin switch control boxes (ställpultar) with red & green pushbuttons
    const f32 swXs[] = {-2.8f, -1.0f};
    for (f32 sx : swXs) {
        trBody.addBox({sx, 0.16f, -7.95f}, {1.42f, 0.32f, 0.86f}, trGrey);
        for (int b = 0; b < 4; ++b) {
            f32 bx = sx - 0.46f + b * 0.31f;
            trBody.addBox({bx, 0.34f, -7.78f}, {0.11f, 0.08f, 0.11f}, btnRed);
            trBody.addBox({bx, 0.34f, -8.10f}, {0.11f, 0.08f, 0.11f}, btnGrn);
        }
    }
    // Terminal distribution block (kopplingsplint) & color-coded Märklin wires along backboard
    trBody.addBox({-3.95f, 0.12f, -8.28f}, {0.58f, 0.24f, 0.28f}, trGrey);
    trBody.addCylinder({-4.10f, 0.26f, -8.28f}, 0.045f, 0.045f, 0.08f, 8, 1, termRed);
    trBody.addCylinder({-3.95f, 0.26f, -8.28f}, 0.045f, 0.045f, 0.08f, 8, 1, termYel);
    trBody.addCylinder({-3.80f, 0.26f, -8.28f}, 0.045f, 0.045f, 0.08f, 8, 1, termBrn);
    // Horizontal wire bundle running neatly along pine backboard linking transformers -> terminal -> switch boxes
    trBody.addBox({-4.30f, 0.06f, -8.48f}, {6.80f, 0.032f, 0.032f}, termRed);
    trBody.addBox({-4.30f, 0.11f, -8.48f}, {6.80f, 0.032f, 0.032f}, termYel);
    trBody.addBox({-4.30f, 0.16f, -8.48f}, {6.80f, 0.032f, 0.032f}, termBrn);
    // Short stub leads from right transformer binding posts to terminal block
    trBody.addBox({-4.13f, 0.24f, -7.82f}, {0.035f, 0.035f, 0.78f}, termRed);
    trBody.addBox({-3.96f, 0.24f, -7.98f}, {0.035f, 0.035f, 0.62f}, termYel);
    trBody.addBox({-3.79f, 0.24f, -8.14f}, {0.035f, 0.035f, 0.44f}, termBrn);
    // Short drops into both switch control boxes
    for (f32 sx : swXs) {
        trBody.addBox({sx - 0.12f, 0.08f, -8.38f}, {0.032f, 0.032f, 0.22f}, termRed);
        trBody.addBox({sx + 0.04f, 0.08f, -8.38f}, {0.032f, 0.032f, 0.22f}, termYel);
        trBody.addBox({sx + 0.20f, 0.08f, -8.38f}, {0.032f, 0.032f, 0.22f}, termBrn);
    }
    marklinTransformers = trBody.upload();
    marklinTransFaces = trFace.upload();
    trBody.freeAll(); trFace.freeAll();

    // 3. 90s light-blue pinstriped bedroom walls (from Y=-0.46 to Y=22)
    mb.clear();
    MatStyle wallSt = {rgba_hex(0xFFFFFFu), 0.88f, 0.0f, 0.22f};
    // Back wall (-Z)
    mb.addQuad({-19, -0.5f, -16}, {19, -0.5f, -16}, {19, 22, -16}, {-19, 22, -16}, {0,0,1}, {0,0}, {38, 22.5f}, wallSt);
    // Front wall (+Z)
    mb.addQuad({19, -0.5f, 16}, {-19, -0.5f, 16}, {-19, 22, 16}, {19, 22, 16}, {0,0,-1}, {0,0}, {38, 22.5f}, wallSt);
    // Left wall (-X)
    mb.addQuad({-19, -0.5f, 16}, {-19, -0.5f, -16}, {-19, 22, -16}, {-19, 22, 16}, {1,0,0}, {0,0}, {32, 22.5f}, wallSt);
    // Right wall (+X)
    mb.addQuad({19, -0.5f, -16}, {19, -0.5f, 16}, {19, 22, 16}, {19, 22, -16}, {-1,0,0}, {0,0}, {32, 22.5f}, wallSt);
    walls = mb.upload();

    // 4. Classic Swedish woven trasmatta rag rug (placed to the front-right side)
    mb.clear();
    MatStyle rugSt = {rgba_hex(0xFFFFFFu), 0.94f, 0.0f, 0.25f};
    mb.addQuad({-17.0f, 0.015f, 12.8f}, {-9.2f, 0.015f, 12.8f},
               {-9.2f, 0.015f, 5.2f}, {-17.0f, 0.015f, 5.2f},
               {0,1,0}, {0,0}, {3.0f, 6.0f}, rugSt);
    // Subtle raised second rug near bed
    mb.addQuad({8.5f, 0.015f, 13.8f}, {15.5f, 0.015f, 13.8f},
               {15.5f, 0.015f, 9.4f}, {8.5f, 0.015f, 9.4f},
               {0,1,0}, {0,0}, {2.5f, 4.5f}, rugSt);
    rug = mb.upload();

    // 5. Furniture & Decor (White/Colored painted mesh + Wood mesh)
    MeshBuilder dw, dwood, pVM, pHock, pCar;
    dw.init(); dwood.init(); pVM.init(); pHock.init(); pCar.init();

    MatStyle whiteTrim = MatStyle::matte(0xF1EFEAu, 0.52f);
    MatStyle pineWood  = MatStyle::wood(0xE8C89Au, 0.52f, 0.45f);
    MatStyle darkWood  = MatStyle::wood(0x9E7348u, 0.62f, 0.45f);

    // Baseboards (golvlist)
    dw.addBox({0, 0.1f, -15.86f}, {38, 1.1f, 0.28f}, whiteTrim);
    dw.addBox({0, 0.1f, 15.86f}, {38, 1.1f, 0.28f}, whiteTrim);
    dw.addBox({-18.86f, 0.1f, 0}, {0.28f, 1.1f, 32}, whiteTrim);
    dw.addBox({18.86f, 0.1f, 0}, {0.28f, 1.1f, 32}, whiteTrim);
    // Ceiling
    dw.addQuad({-19, 22, -16}, {19, 22, -16}, {19, 22, 16}, {-19, 22, 16}, {0,-1,0}, {0,0}, {1,1}, MatStyle::matte(0xF6F4EFu, 0.90f));

    // --- Swedish Window on Left Wall (-X) with Sunlit Glass, Curtains & Radiator ---
    f32 wz = -1.5f;
    // Window frame
    dw.addBox({-18.78f, 10.2f, wz}, {0.42f, 0.42f, 10.2f}, whiteTrim);
    dw.addBox({-18.78f, 16.8f, wz}, {0.42f, 0.42f, 10.2f}, whiteTrim);
    dw.addBox({-18.78f, 13.5f, wz - 4.9f}, {0.42f, 6.8f, 0.42f}, whiteTrim);
    dw.addBox({-18.78f, 13.5f, wz + 4.9f}, {0.42f, 6.8f, 0.42f}, whiteTrim);
    dw.addBox({-18.78f, 13.5f, wz}, {0.36f, 6.6f, 0.24f}, whiteTrim); // mullion
    dw.addBox({-18.78f, 14.3f, wz}, {0.36f, 0.22f, 9.8f}, whiteTrim); // transom
    dw.addBox({-18.45f, 10.0f, wz}, {1.05f, 0.26f, 10.8f}, whiteTrim); // window sill
    // Blue-and-yellow striped Swedish curtains
    MatStyle curtBlue = MatStyle::matte(0x2D5D9Cu, 0.88f);
    MatStyle curtYel  = MatStyle::matte(0xE8BE2Eu, 0.88f);
    dw.addBox({-18.0f, 12.6f, wz - 5.45f}, {0.45f, 9.4f, 1.4f}, curtBlue);
    dw.addBox({-17.95f, 12.6f, wz - 4.95f}, {0.48f, 9.4f, 0.28f}, curtYel);
    dw.addBox({-18.0f, 12.6f, wz + 5.45f}, {0.45f, 9.4f, 1.4f}, curtBlue);
    dw.addBox({-17.95f, 12.6f, wz + 4.95f}, {0.48f, 9.4f, 0.28f}, curtYel);
    dw.addCylinder({-18.0f, 17.5f, wz}, 0.14f, 0.14f, 13.8f, 10, 2, pineWood);
    // White ribbed radiator under window
    dw.addBox({-18.4f, 2.7f, wz}, {0.48f, 3.8f, 8.2f}, MatStyle::paint(0xE6E6E2u, 0.35f, 0.15f));
    for (int i = -7; i <= 7; ++i) {
        dw.addBox({-18.14f, 2.7f, wz + i * 0.50f}, {0.10f, 3.5f, 0.24f}, MatStyle::paint(0xDCDCD8u, 0.35f, 0.15f));
    }

    // Window sunlit glass glow
    MeshBuilder wg; wg.init();
    wg.addQuad({-18.92f, 10.35f, wz + 4.7f}, {-18.92f, 10.35f, wz - 4.7f},
               {-18.92f, 16.65f, wz - 4.7f}, {-18.92f, 16.65f, wz + 4.7f},
               {1,0,0}, {0,0}, {1,1}, MatStyle::matte(0xFFF3D4u, 0.2f));
    windowGlow = wg.upload();
    wg.freeAll();

    // --- Three iconic 90s Swedish framed posters on walls ---
    addFramedPoster(dw, pVM,   {-4.5f, 11.4f, -15.92f}, 5.2f, 6.8f, 0.0f);
    addFramedPoster(dw, pHock, {3.8f,  11.8f, -15.92f}, 5.2f, 6.8f, 0.0f);
    addFramedPoster(dw, pCar,  {18.92f, 11.5f, -3.5f},  6.6f, 4.8f, -HALF_PI);

    // --- Wall Clock (classic round Swedish kitchen/bedroom clock) ---
    dw.addCylinder({-11.2f, 13.8f, -15.86f}, 1.35f, 1.35f, 0.24f, 20, 2, MatStyle::paint(0xD43B32u, 0.35f));
    dw.addCylinder({-11.2f, 13.8f, -15.72f}, 1.15f, 1.15f, 0.08f, 20, 2, MatStyle::matte(0xFAFAF5u, 0.65f));
    dw.addBoxRotated({-11.2f, 14.15f, -15.65f}, {0.10f, 0.72f, 0.06f}, 0.0f, MatStyle::matte(0x181818u));
    dw.addBoxRotated({-10.95f, 13.8f, -15.65f}, {0.62f, 0.08f, 0.06f}, 0.0f, MatStyle::matte(0x181818u));

    // --- Yellow & Blue Swedish Pennant (Vimpel) on Back Wall ---
    dw.addBox({11.5f, 13.6f, -15.85f}, {3.8f, 0.55f, 0.08f}, MatStyle::matte(0x14539Eu, 0.85f));
    dw.addBox({11.5f, 13.05f, -15.85f}, {3.8f, 0.55f, 0.08f}, MatStyle::matte(0xF3C619u, 0.85f));
    dw.addBox({11.5f, 14.0f, -15.80f}, {4.1f, 0.14f, 0.14f}, pineWood);

    // --- Corkboard (Anslagstavla) with pinned notes ---
    dwood.addBox({-12.5f, 9.8f, -15.86f}, {4.6f, 3.2f, 0.14f}, MatStyle::wood(0xB88754u, 0.90f));
    dw.addBox({-13.5f, 10.4f, -15.76f}, {0.95f, 0.95f, 0.04f}, MatStyle::matte(0xFFE66Du, 0.82f));
    dw.addBox({-12.2f, 10.1f, -15.76f}, {1.15f, 1.35f, 0.04f}, MatStyle::matte(0xFFFFFFu, 0.82f));
    dw.addBox({-11.0f, 10.6f, -15.76f}, {0.85f, 0.85f, 0.04f}, MatStyle::matte(0x7FE0A4u, 0.82f));
    dw.addBox({-13.2f, 9.0f, -15.76f}, {1.25f, 0.82f, 0.04f}, MatStyle::matte(0xFF9EB5u, 0.82f));

    // --- Hanging Ceiling Lamp ---
    dw.addCylinder({0, 19.6f, 0}, 0.10f, 0.10f, 4.8f, 8, 1, MatStyle::matte(0x282A2Eu, 0.6f));
    dw.addCylinder({0, 17.0f, 0}, 2.4f, 0.65f, 1.3f, 20, 1, MatStyle::paint(0xE8B93Bu, 0.38f, 0.15f), false);
    MeshBuilder bulb; bulb.init();
    bulb.addSphere({0, 16.5f, 0}, 0.55f, 10, 14, MatStyle::matte(0xFFF3CCu, 0.15f));
    ceilingLampBulb = bulb.upload();
    bulb.freeAll();

    // --- Wooden Pine Bed (Right-Back Corner) ---
    f32 bx = 13.8f, bz = -9.6f;
    dwood.addBox({bx, 0.95f, bz}, {6.4f, 1.4f, 11.2f}, pineWood);
    dwood.addBox({bx, 2.25f, bz - 5.45f}, {6.6f, 4.6f, 0.45f}, pineWood); // headboard
    dwood.addBox({bx, 1.65f, bz + 5.45f}, {6.6f, 3.0f, 0.45f}, pineWood); // footboard
    // Blue-and-white checkered 90s duvet
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 4; ++c) {
            bool alt = ((r + c) & 1) == 0;
            MatStyle quilt = MatStyle::matte(alt ? 0x2B5FA3u : 0xEFF4FAu, 0.88f);
            dw.addBox({bx - 2.15f + c * 1.43f, 2.02f, bz - 2.6f + r * 1.52f}, {1.44f, 0.78f, 1.53f}, quilt);
        }
    }
    // White pillow
    dw.addBeveledBox({bx, 2.55f, bz - 4.1f}, {4.4f, 0.62f, 2.1f}, 0.2f, MatStyle::matte(0xF8F7F2u, 0.90f));

    // --- 90s Computer Desk (Left-Back Corner) with Beige CRT Monitor & PC Tower ---
    f32 dx = -12.6f, dz = -12.5f;
    dwood.addBox({dx, 3.4f, dz}, {8.2f, 0.34f, 4.2f}, pineWood); // desktop
    dwood.addBox({dx - 3.85f, 1.45f, dz}, {0.34f, 3.8f, 3.9f}, pineWood); // left leg
    dwood.addBox({dx + 3.85f, 1.45f, dz}, {0.34f, 3.8f, 3.9f}, pineWood); // right leg
    dwood.addBox({dx + 2.75f, 1.5f, dz}, {2.0f, 2.7f, 3.5f}, darkWood);   // drawer unit
    // Beige desktop PC case + chunky CRT monitor
    MatStyle beige = MatStyle::paint(0xDDD4BEu, 0.56f, 0.04f);
    MatStyle beigeDark = MatStyle::matte(0xB8AE98u, 0.65f);
    dw.addBox({dx - 0.6f, 4.15f, dz - 0.4f}, {3.2f, 1.0f, 2.5f}, beige); // horizontal desktop PC
    dw.addBox({dx - 0.6f, 5.75f, dz - 0.45f}, {2.8f, 2.2f, 2.2f}, beige); // CRT body
    dw.addBox({dx - 0.6f, 5.75f, dz - 1.75f}, {2.0f, 1.6f, 1.1f}, beigeDark); // CRT rear tube
    dw.addBox({dx - 0.6f, 3.72f, dz + 1.2f}, {2.8f, 0.16f, 0.95f}, beige); // keyboard
    dw.addBox({dx + 1.35f, 3.70f, dz + 1.25f}, {0.42f, 0.18f, 0.62f}, beige); // mouse
    // Desk lamp (red 90s architect lamp)
    dw.addCylinder({dx - 3.2f, 3.72f, dz + 0.5f}, 0.48f, 0.48f, 0.18f, 12, 1, MatStyle::paint(0xC9322Au, 0.35f));
    dw.addCylinder({dx - 3.0f, 4.8f, dz + 0.3f}, 0.07f, 0.07f, 2.2f, 8, 1, MatStyle::metal(0xC9322Au, 0.35f, 0.5f));
    dw.addCylinder({dx - 2.35f, 5.7f, dz + 0.2f}, 0.48f, 0.18f, 0.58f, 12, 1, MatStyle::paint(0xC9322Au, 0.32f));
    // Glowing CRT screen
    MeshBuilder crt; crt.init();
    crt.addQuadUV({dx - 1.75f, 4.9f, dz + 0.68f}, {dx + 0.55f, 4.9f, dz + 0.68f},
                  {dx + 0.55f, 6.55f, dz + 0.68f}, {dx - 1.75f, 6.55f, dz + 0.68f},
                  {0,0}, {1,0}, {1,1}, {0,1}, MatStyle::matte(0xFFFFFFu, 0.2f));
    crtScreen = crt.upload();
    crt.freeAll();

    // --- Pine Bookshelf (Back Wall Center-Right) with 90s Comics & Board Games ---
    f32 sx = 8.4f, sz = -14.7f;
    dwood.addBox({sx - 1.9f, 4.2f, sz}, {0.26f, 9.2f, 1.8f}, pineWood);
    dwood.addBox({sx + 1.9f, 4.2f, sz}, {0.26f, 9.2f, 1.8f}, pineWood);
    for (int i = 0; i < 4; ++i) {
        dwood.addBox({sx, 0.8f + i * 2.4f, sz}, {3.8f, 0.22f, 1.8f}, pineWood);
    }
    dwood.addBox({sx, 8.7f, sz}, {4.06f, 0.26f, 1.9f}, pineWood);
    u32 bookCols[] = {0xD93829u, 0x2665B5u, 0xF2BF24u, 0x2E8C4Fu, 0x7A49A5u, 0xEB7B23u, 0xE8E4DAu};
    for (int sh = 0; sh < 3; ++sh) {
        f32 sy = 0.92f + sh * 2.4f;
        for (int b = 0; b < 8; ++b) {
            f32 bh = 1.25f + (f32)((b * 7 + sh * 3) % 5) * 0.12f;
            dw.addBox({sx - 1.45f + b * 0.40f, sy + bh * 0.5f, sz + 0.15f},
                      {0.33f, bh, 1.15f}, MatStyle::matte(bookCols[(b + sh * 2) % 7], 0.72f));
        }
    }

    // --- TV Bench + Chunky CRT TV + Retro 8-bit Console + VHS Tapes (Right Wall) ---
    f32 tx = 16.2f, tz = 4.5f;
    dwood.addBox({tx, 1.25f, tz}, {3.2f, 2.2f, 7.2f}, darkWood);
    dw.addBox({tx, 3.65f, tz - 1.0f}, {2.6f, 2.6f, 3.0f}, MatStyle::paint(0x2B2E36u, 0.45f)); // CRT TV body
    dw.addBox({tx - 1.32f, 3.7f, tz - 1.0f}, {0.08f, 1.95f, 2.3f}, MatStyle::glass(0x1E2E3Du, 0.08f)); // TV screen
    // Retro grey/red game console + 2 controllers
    dw.addBox({tx - 0.35f, 2.58f, tz + 1.6f}, {1.6f, 0.46f, 2.0f}, MatStyle::paint(0xB8BABEu, 0.48f));
    dw.addBox({tx - 0.95f, 2.62f, tz + 1.6f}, {0.42f, 0.42f, 1.85f}, MatStyle::matte(0x323438u, 0.65f));
    dw.addBox({tx - 1.1f, 2.60f, tz + 1.0f}, {0.14f, 0.22f, 0.44f}, MatStyle::paint(0xD62828u, 0.3f));
    // VHS tape stack
    for (int v = 0; v < 4; ++v) {
        dw.addBox({tx + 0.35f, 2.50f + v * 0.24f, tz - 3.0f}, {1.1f, 0.21f, 1.65f}, MatStyle::matte(0x1C1E22u, 0.65f));
        dw.addBox({tx - 0.21f, 2.50f + v * 0.24f, tz - 3.0f}, {0.04f, 0.14f, 1.1f}, MatStyle::matte(v & 1 ? 0xE63946u : 0xF4D35Eu, 0.7f));
    }

    // --- 90s Silver Boombox (Stereo) near the trasmatta ---
    f32 stx = -14.2f, stz = 7.4f;
    dw.addBoxRotated({stx, 0.65f, stz}, {3.2f, 1.25f, 1.05f}, 0.42f, MatStyle::metal(0xA6AEB8u, 0.34f, 0.65f));
    dw.addBoxRotated({stx, 0.58f, stz + 0.08f}, {1.0f, 0.65f, 1.02f}, 0.42f, MatStyle::matte(0x1D2026u, 0.55f));
    dw.addCylinder({stx - 0.95f, 0.65f, stz + 0.55f}, 0.42f, 0.42f, 0.16f, 14, 2, MatStyle::matte(0x1C1E22u, 0.72f));
    dw.addCylinder({stx + 0.95f, 0.65f, stz - 0.22f}, 0.42f, 0.42f, 0.16f, 14, 2, MatStyle::matte(0x1C1E22u, 0.72f));

    // --- Scattered 90s Toys around the perimeter (visible in BOTH build & first-person!) ---
    // 1. Classic black-and-white football (near left-front rug)
    dw.addSphere({-12.5f, 0.72f, 10.6f}, 0.72f, 12, 16, MatStyle::matte(0xF5F5F0u, 0.52f));
    dw.addBox({-12.5f, 1.38f, 10.6f}, {0.42f, 0.16f, 0.42f}, MatStyle::matte(0x181818u, 0.55f));
    dw.addBox({-12.02f, 0.85f, 10.2f}, {0.26f, 0.32f, 0.32f}, MatStyle::matte(0x181818u, 0.55f));
    dw.addBox({-12.98f, 0.85f, 10.95f}, {0.26f, 0.32f, 0.32f}, MatStyle::matte(0x181818u, 0.55f));

    // 2. Ice hockey stick & puck leaning on front-right edge
    dw.addBoxRotated({11.8f, 0.16f, 11.4f}, {0.18f, 0.32f, 1.6f}, -0.35f, MatStyle::matte(0x1A1C20u, 0.6f));
    dw.addBoxRotated({12.9f, 1.95f, 10.6f}, {0.16f, 4.4f, 0.24f}, -0.35f, MatStyle::wood(0xDFBC82u, 0.52f));
    dw.addCylinder({10.6f, 0.08f, 12.1f}, 0.28f, 0.28f, 0.14f, 12, 1, MatStyle::matte(0x151517u, 0.5f));

    // 3. Colorful LEGO-style brick tower & loose bricks (front-left near mat)
    u32 legoCols[] = {0xD92B2Bu, 0xF5C61Du, 0x1D5EC2u, 0x229944u, 0xF0F0ECu};
    for (int i = 0; i < 4; ++i) {
        f32 ly = 0.28f + i * 0.54f;
        dw.addBox({-12.4f, ly, -3.5f}, {1.6f, 0.52f, 1.0f}, MatStyle::paint(legoCols[i % 5], 0.26f, 0.02f));
        for (int s = 0; s < 2; ++s) {
            dw.addCylinder({-12.8f + s * 0.8f, ly + 0.32f, -3.5f}, 0.18f, 0.18f, 0.16f, 8, 1, MatStyle::paint(legoCols[i % 5], 0.26f));
        }
    }
    dw.addBoxRotated({-13.9f, 0.26f, -2.1f}, {1.1f, 0.52f, 0.65f}, 0.5f, MatStyle::paint(0xF5C61Du, 0.26f));
    dw.addBoxRotated({-12.0f, 0.26f, -1.7f}, {0.9f, 0.52f, 0.65f}, -0.35f, MatStyle::paint(0x1D5EC2u, 0.26f));

    // 4. Yellow/black plastic toy dump truck (front-center-right)
    f32 dtx = 5.4f, dtz = 11.4f;
    dw.addBoxRotated({dtx, 0.62f, dtz}, {2.4f, 0.5f, 1.3f}, -0.25f, MatStyle::matte(0x202226u, 0.65f));
    dw.addBoxRotated({dtx - 0.82f, 1.18f, dtz - 0.20f}, {0.95f, 0.92f, 1.25f}, -0.25f, MatStyle::paint(0xF5C218u, 0.30f));
    dw.addBoxRotated({dtx + 0.42f, 1.22f, dtz + 0.10f}, {1.55f, 0.95f, 1.42f}, -0.25f, MatStyle::paint(0xF5C218u, 0.30f));
    dw.addCylinder({dtx - 0.72f, 0.42f, dtz + 0.52f}, 0.42f, 0.42f, 0.28f, 12, 2, MatStyle::matte(0x1A1A1Cu, 0.8f));
    dw.addCylinder({dtx - 0.72f, 0.42f, dtz - 0.88f}, 0.42f, 0.42f, 0.28f, 12, 2, MatStyle::matte(0x1A1A1Cu, 0.8f));
    dw.addCylinder({dtx + 0.68f, 0.42f, dtz + 0.88f}, 0.42f, 0.42f, 0.28f, 12, 2, MatStyle::matte(0x1A1A1Cu, 0.8f));
    dw.addCylinder({dtx + 0.68f, 0.42f, dtz - 0.52f}, 0.42f, 0.42f, 0.28f, 12, 2, MatStyle::matte(0x1A1A1Cu, 0.8f));

    // 5. Green Toy Dinosaur (right side near diorama board)
    f32 dnx = 13.0f, dnz = 2.6f;
    MatStyle dinoG = MatStyle::paint(0x3B8E42u, 0.48f);
    dw.addBox({dnx, 0.88f, dnz}, {1.5f, 0.75f, 0.72f}, dinoG);
    dw.addBox({dnx - 0.95f, 1.48f, dnz}, {0.72f, 0.52f, 0.48f}, dinoG);
    dw.addBox({dnx + 1.05f, 0.75f, dnz}, {0.95f, 0.34f, 0.34f}, dinoG);
    dw.addBox({dnx - 0.42f, 0.32f, dnz + 0.26f}, {0.32f, 0.64f, 0.26f}, dinoG);
    dw.addBox({dnx + 0.38f, 0.32f, dnz - 0.26f}, {0.32f, 0.64f, 0.26f}, dinoG);
    dw.addBox({dnx - 0.42f, 0.32f, dnz - 0.26f}, {0.32f, 0.64f, 0.26f}, dinoG);
    dw.addBox({dnx + 0.38f, 0.32f, dnz + 0.26f}, {0.32f, 0.64f, 0.26f}, dinoG);

    // 6. Rubik's cube (front-left)
    dw.addBoxRotated({-4.6f, 0.36f, 11.2f}, {0.72f, 0.72f, 0.72f}, 0.55f, MatStyle::paint(0x1E1E22u, 0.35f));
    dw.addBoxRotated({-4.6f, 0.73f, 11.2f}, {0.58f, 0.04f, 0.58f}, 0.55f, MatStyle::paint(0xF5C61Du, 0.28f));

    // 7. Hanging Model Propeller Airplane from ceiling
    MeshBuilder pl; pl.init();
    MatStyle planeRed = MatStyle::paint(0xD93829u, 0.28f, 0.1f);
    MatStyle planeYel = MatStyle::paint(0xF5C61Du, 0.30f);
    pl.addBox({0, 0, 0}, {0.42f, 0.42f, 2.4f}, planeRed);
    pl.addBox({0, 0.12f, 0.2f}, {3.2f, 0.10f, 0.68f}, planeYel);
    pl.addBox({0, 0.18f, -1.05f}, {1.2f, 0.08f, 0.42f}, planeYel);
    pl.addBox({0, 0.42f, -1.05f}, {0.10f, 0.55f, 0.42f}, planeRed);
    pl.addBox({0, 0, 1.28f}, {1.05f, 0.12f, 0.08f}, MatStyle::metal(0x28282Au, 0.3f, 0.8f));
    hangingPlane = pl.upload();
    pl.freeAll();

    decorWhite = dw.upload();
    decorWood = dwood.upload();
    posterVM94 = pVM.upload();
    posterHockey = pHock.upload();
    posterCar = pCar.upload();

    mb.freeAll(); dw.freeAll(); dwood.freeAll(); pVM.freeAll(); pHock.freeAll(); pCar.freeAll();
}

void Room90s::draw(Renderer& r, bool isMarklin, f32 time) {
    Mat4 id = Mat4::identity();
    if (isMarklin) {
        r.submit(floorMarklin, TEX_PINE_FLOOR, id, 0, 0, 0, 1, false);
        r.submit(grassBoard, TEX_GRASS_MAT, id, 0, 0, 0, 1, false);
        r.submit(boardFrame, TEX_BEECHWOOD, id, 0, 0, 0, 1, true, false, true);
        r.submit(marklinBackdrop, TEX_BACKDROP, id, 0, 0, 0, 1, false, false, true);
        r.submit(marklinTransformers, TEX_WHITE, id, 0, 0, 0, 1, true, false, true);
        r.submit(marklinTransFaces, TEX_TRANSFORMER, id, 0, 0, 0, 1, false, false, true);
    } else {
        r.submit(floorBrio, TEX_PINE_FLOOR, id, 0, 0, 0, 1, false);
    }

    r.submit(walls, TEX_WALLPAPER_90S, id, 0, 0, 0, 1, false, false, true);
    r.submit(rug, TEX_TRASMATTA, isMarklin ? Mat4::translate({0, -0.45f, 0}) : id, 0, 0, 0, 1, false);
    r.submit(decorWhite, TEX_WHITE, id, 0, 0, 0, 1, true, false, true);
    r.submit(decorWood, TEX_BEECHWOOD, id, 0, 0, 0, 1, true, false, true);

    r.submit(posterVM94, TEX_POSTER_VM94, id, 0, 0, 0.06f, 1, false, false, true);
    r.submit(posterHockey, TEX_POSTER_HOCKEY, id, 0, 0, 0.06f, 1, false, false, true);
    r.submit(posterCar, TEX_POSTER_CAR, id, 0, 0, 0.06f, 1, false, false, true);
    r.submit(crtScreen, TEX_CRT_SCREEN, id, 0, 0, 0.65f, 1, false, false, true);
    r.submit(windowGlow, TEX_WHITE, id, 0, 0, 1.35f, 1, false);
    r.submit(ceilingLampBulb, TEX_WHITE, id, 0, 0, 1.25f, 1, false);

    // Gently circling model airplane suspended from the bedroom ceiling
    f32 ang = time * 0.28f;
    Mat4 planeM = Mat4::translate(m_cosf(ang) * 4.5f - 2.0f, 12.8f + m_sinf(time * 0.8f) * 0.15f, m_sinf(ang) * 3.8f)
                * Mat4::rotateY(-ang) * Mat4::rotateZ(0.22f);
    r.submit(hangingPlane, TEX_WHITE, planeM, 0, 0, 0, 1, true, false, true);

    // Bedroom ambient point lights: warm ceiling pendant + soft CRT blue glow
    r.addPointLight({0, 14.5f, 0}, {1.0f, 0.90f, 0.72f}, 26.0f);
    r.addPointLight({-13.2f, 5.8f, -10.5f}, {0.35f, 0.62f, 1.0f}, 9.5f);
}
