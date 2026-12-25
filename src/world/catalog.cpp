#include "world/catalog.hpp"

static const char* CAT_LABELS[CAT_COUNT] = {
    "Spår",
    "Lok",
    "Vagnar",
    "Stationer & Kranar",
    "Tunnlar & Broar",
    "Skyltar & Ljus",
    "Omgivning"
};

const char* category_label(PartCategory cat) {
    if ((i32)cat < 0 || (i32)cat >= CAT_COUNT) return "Okänd";
    return CAT_LABELS[cat];
}

// Helper for concise PartDef entries
static const PartDef MARKLIN_PARTS[PART_COUNT] = {
    // Spår (16)
    {PART_STRAIGHT, CAT_TRACKS, KIND_TRACK, SW_NONE, "Rakspår", "Standard C-räls med grusballast", "rak räls spår marklin c-räls", "#6B7280", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STRAIGHT_SHORT, CAT_TRACKS, KIND_TRACK, SW_NONE, "Kort rakspår", "Halv längd för passning och växlar", "kort rak räls spår", "#64748B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STRAIGHT_LONG, CAT_TRACKS, KIND_TRACK, SW_NONE, "Långt rakspår", "Dubbel längd för snabba raksträckor", "långt rak räls spår dubbel", "#475569", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Kurva 45°", "Stålräls i 45 graders radie", "kurva sväng böj 45 räls", "#475569", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_22, CAT_TRACKS, KIND_TRACK, SW_NONE, "Kort kurva 22,5°", "Mjuk halvkurva för snygga S-böjar", "kort kurva 22 sväng böj mjuk räls spår", "#64748B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_90, CAT_TRACKS, KIND_TRACK, SW_NONE, "Skarp kurva 90°", "Hel kvartsvarvskurva i ett stycke", "kurva 90 skarp sväng böj räls spår", "#334155", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_OUTER_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Ytterkurva 45°", "Bred kurva för parallella dubbelspår", "ytterkurva dubbelspår stor sväng", "#334155", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RAMP_PIER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Backe med fot", "Lutande ramp med stabil pelarfot i höga änden", "backe ramp lutning kulle fot pelare stöd höjd spår", "#0D9488", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RAMP_NO_PIER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Backe utan fot", "Lutande ramp utan fot för brofäste eller viadukt", "backe ramp lutning kulle utan fot bro höjd spår", "#14B8A6", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ELEVATED_CURVE_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Högkurva 45°", "Upphöjd 45°-kurva med stödpelare", "högkurva upphöjd kurva 45 pelare fot bro spår", "#0F766E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_LEFT, CAT_TRACKS, KIND_TRACK, SW_LEFT, "Växel vänster", "Delar spåret rakt fram eller vänster", "växel vänster korsning spår", "#0EA5E9", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_RIGHT, CAT_TRACKS, KIND_TRACK, SW_RIGHT, "Växel höger", "Delar spåret rakt fram eller höger", "växel höger korsning spår", "#0284C7", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_Y, CAT_TRACKS, KIND_TRACK, SW_Y, "Y-växel", "Symmetrisk delning vänster/höger", "y-växel korsning gren spår", "#2563EB", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_3WAY, CAT_TRACKS, KIND_TRACK, SW_THREE_WAY, "Trevägsväxel", "Tre riktningar: vänster, rakt, höger", "trevägsväxel 3 korsning spår", "#7C3AED", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CROSSING_90, CAT_TRACKS, KIND_TRACK, SW_NONE, "Korsning 90°", "Två spår korsar varandra i rät vinkel", "korsning kryss 90 spår", "#4F46E5", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BUMPER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Stoppbock", "Metallstopp för ändspår", "stoppbock slut stopp räls", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Lok (3rd-person chase camera strax bakom och ovan loket)
    {PART_LOCO_1, CAT_LOCOS, KIND_LOCO, SW_NONE, "Ånglok BR 89", "Klassiskt svart Märklin-ånglok med rök", "ånglok br89 svart ånga rök lok", "#1F2937", true, true, {1.0f, 0.90f, 0.65f}, 3.2f, {0, 0.42f * PART_SCALE, 0.85f * PART_SCALE}, 0.68f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.42f * PART_SCALE, 0.72f * PART_SCALE}},
    {PART_LOCO_2, CAT_LOCOS, KIND_LOCO, SW_NONE, "SJ Rc4 Ellok", "Ikoniskt svenskt orange ellok", "sj rc4 ellok orange sverige lok", "#EA580C", false, true, {1.0f, 0.94f, 0.75f}, 3.4f, {0, 0.44f * PART_SCALE, 0.85f * PART_SCALE}, 0.70f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.44f * PART_SCALE, 0.76f * PART_SCALE}},
    {PART_LOCO_3, CAT_LOCOS, KIND_LOCO, SW_NONE, "Diesellok T44", "Blå-orange svenskt växellok", "t44 diesellok blå orange lok", "#1D4ED8", false, true, {1.0f, 0.92f, 0.72f}, 3.3f, {0, 0.42f * PART_SCALE, 0.82f * PART_SCALE}, 0.68f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.42f * PART_SCALE, 0.74f * PART_SCALE}},
    {PART_LOCO_4, CAT_LOCOS, KIND_LOCO, SW_NONE, "Snabbtåg X2000", "Svenskt 90-talssnabbtåg i silver och blått", "x2000 snabbtåg sj silver tåg lok", "#94A3B8", false, true, {0.95f, 0.97f, 1.0f}, 3.6f, {0, 0.42f * PART_SCALE, 0.89f * PART_SCALE}, 0.74f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.40f * PART_SCALE, 0.80f * PART_SCALE}},

    // Vagnar
    {PART_WAGON_PASSENGER, CAT_WAGONS, KIND_WAGON, SW_NONE, "Passagerarvagn", "Klassisk blå/grön SJ personvagn", "passagerarvagn personvagn vagn sj", "#0F766E", false, false, {0,0,0}, 0, {0,0,0}, 0.62f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_CARGO, CAT_WAGONS, KIND_WAGON, SW_NONE, "Godsvagn", "Täckt rödbrun fraktvagn", "godsvagn frakt lådvagn vagn", "#9A3412", false, false, {0,0,0}, 0, {0,0,0}, 0.58f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_TIMBER, CAT_WAGONS, KIND_WAGON, SW_NONE, "Timmervagn", "Lastad med svenska tallstockar", "timmervagn trä stockar vagn", "#92400E", false, false, {0,0,0}, 0, {0,0,0}, 0.58f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_TANK, CAT_WAGONS, KIND_WAGON, SW_NONE, "Tankvagn", "Blank metalltank för bränsle", "tankvagn olja bensin metall vagn", "#64748B", false, false, {0,0,0}, 0, {0,0,0}, 0.58f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_MAIL, CAT_WAGONS, KIND_WAGON, SW_NONE, "Postvagn", "Gul 90-talspostvagn med blå rand", "postvagn gul post vagn", "#EAB308", false, false, {0,0,0}, 0, {0,0,0}, 0.58f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},

    // Stationer & Kranar (PART_STATION är integrerad med 2 rakspår!)
    {PART_STATION, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Tågstation", "Teglad station fäst på två rakspår med bred perrong", "station tågstation perrong byggnad hus spår räls", "#B91C1C", false, true, {1.0f, 0.85f, 0.55f}, 2.6f, {-0.72f * PART_SCALE, 0.88f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_DEPOT, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Lokstall", "Stort rött tegelstall över två rakspår med automatiska portar på båda sidor", "lokstall godsstation depot byggnad hus spår räls portar", "#991B1B", false, true, {1.0f, 0.88f, 0.60f}, 2.2f, {0, 1.35f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CRANE, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Hamnkran", "Stor gul lyftkran med vridarm", "kran lyftkran hamnkran byggnad", "#F59E0B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STUGA, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Röd stuga", "Faluröd svensk stuga med vita knutar och tegeltak", "stuga hus faluröd byggnad sverige", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGNAL_BOX, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Ställverkstorn", "Högt bangårdstorn med panoramafönster och trappa", "ställverk ställverkstorn torn bangård byggnad hus", "#64748B", false, true, {1.0f, 0.90f, 0.62f}, 2.2f, {0, 1.55f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CHURCH, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Svensk kyrka", "Vitputsad landsortskyrka med torn och tegeltak", "kyrka torn vit byggnad hus sverige", "#E2E8F0", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_VILLA, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Svensk villa", "Putsad 70-talsvilla med tegeltak och takkupa", "villa hus bostad byggnad sverige", "#EAB308", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Tunnlar & Broar
    {PART_TUNNEL, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Bergstunnel", "Grå klipptunnel med stenportal", "tunnel bergstunnel berg spår", "#57534E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BRIDGE, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Järnvägsbro", "Klassisk stålbro med fackverk", "bro järnvägsbro stål spår", "#4B5563", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_HIGH_BRIDGE, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Viadukt med pelare", "Upphöjd järnvägsbro som tåg kan köra under", "viadukt högbro bro pelare fot upphöjd spår", "#64748B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_LEVEL_CROSSING, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Plankorsning", "Vägkorsning med rödvita bommar och ljus", "plankorsning bommar korsning ljus väg", "#EF4444", false, true, {1.0f, 0.2f, 0.15f}, 1.8f, {0.65f * PART_SCALE, 0.89f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Skyltar & Ljus
    {PART_SIGNAL, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Huvudsignal", "Ljussignal med lysande grönt/rött sken", "signal huvudsignal ljus skylt grön röd", "#10B981", false, true, {0.15f, 1.0f, 0.35f}, 2.2f, {0, 1.51f * PART_SCALE, 0.16f * PART_SCALE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_LAMP, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Gatlykta", "Varm perronglampa för kvällskörning", "lampa gatlykta ljus belysning lykta", "#FCD34D", false, true, {1.0f, 0.86f, 0.55f}, 2.8f, {0, 1.76f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGN_CROSS, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Kryssmärke", "Rödgul svensk varningsskylt för tåg", "skylt kryssmärke varning korsning", "#FBBF24", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGN_SPEED, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Hastighetsskylt", "Svensk blå/vit järnvägsskylt", "skylt hastighet stopp tavla", "#3B82F6", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CATENARY, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Kontaktledning", "Märklin elstolpe med arm och luftledning", "kontaktledning elstolpe mast tråd ellok", "#475569", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Omgivning
    {PART_TREE_PINE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Gran", "Tätt nordiskt barrträd till skogsdungen", "gran träd skog omgivning natur", "#15803D", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TREE_OAK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Lövträd", "Lummigt träd med naturliga höst-/sommartoner", "lövträd träd björk ek natur omgivning", "#65A30D", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROCK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Klippa", "Granitstenblock från svenska skogen", "klippa sten berg natur omgivning", "#78716C", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CAR, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Volvo 740", "Klassisk kantig 90-talskombi", "bil volvo 740 240 kombi fordon omgivning", "#2563EB", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROAD_STRAIGHT, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Asfaltsväg rak", "Grå asfaltsgata med kantlinjer för bil och buss", "asfaltsväg väg gata asfalt omgivning", "#4B5563", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROAD_CURVE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Asfaltsväg torg", "Bred asfaltsplan för korsningar och stationsplan", "asfaltsväg torg plan korsning asfalt omgivning", "#374151", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_HEDGE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Trädgårdshäck", "Tät grön häck för villatomter och parker", "häck trädgårdshäck buske omgivning", "#3F6212", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_FENCE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Trästaket", "Lantligt svenskt trästaket längs spår och tomt", "staket trästaket gärdsgård omgivning", "#92400E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BUS, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Stadsbuss", "Klassisk vitgrön svensk linjebuss", "buss stadsbuss fordon omgivning", "#16A34A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TRUCK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Lastbil", "Röd skåplastbil för godstransporter", "lastbil gods fordon omgivning", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_KIOSK, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Tidningskiosk", "Liten svensk stationkiosk med randig markis", "kiosk tidningskiosk markis byggnad hus", "#DC2626", false, true, {1.0f, 0.90f, 0.62f}, 1.9f, {0, 0.72f * PART_SCALE, 0.45f * PART_SCALE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BARN, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Faluröd lada", "Bred svensk lada med vita dörrar och vedtrave", "lada bondgård faluröd ved byggnad hus", "#991B1B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROWHOUSE, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Svenskt radhus", "Pastellputsat dubbelhus med takkupor och skorstenar", "radhus hus bostad byggnad sverige", "#F59E0B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TREE_AUTUMN, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Höstträd", "Lövträd i varma gyllengula och kopparorange höstfärger", "höstträd träd höst löv natur omgivning", "#D97706", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_PEOPLE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Passagerargrupp", "Små målade miniatyrfigurer till perrong och torg", "passagerare figurer folk människor gubbar omgivning", "#2563EB", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RED_TUNNEL, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Tegelvalvstunnel", "Klassisk röd tegeltunnel med stenkrön", "rörtunnel tegelvalv tunnel tegel spår", "#991B1B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_METRO_STATION, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Banhall med glastak", "Välvd europeisk järnvägshall över två rakspår", "tunnelbana banhall glastak station spår", "#475569", false, true, {1.0f, 0.90f, 0.65f}, 2.8f, {0, 1.35f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CARGO_SHIP, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Pråm / Lastbåt", "Industriell kanalpråm med timmerlast och styrhytt", "lastbåt pråm båt skepp fartyg hamn omgivning", "#334155", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WOOD_ANIMALS, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Betande kor", "Tre små svenska H0-kor till beteshagen", "trädjur kor djur bondgård hage omgivning", "#78350F", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_FLEX, CAT_TRACKS, KIND_TRACK, SW_NONE, "Flexräls (Koppla ihop)", "Böjbar skarv- och broräls som alltid kopplar ihop två öppna ändar", "flex flexräls koppla ihop skarv spår räls bro backe", "#10B981", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
};

static const PartDef BRIO_PARTS[PART_COUNT] = {
    // Spår (16)
    {PART_STRAIGHT, CAT_TRACKS, KIND_TRACK, SW_NONE, "Rak träbit", "Klassiskt ljust bokträspår med hjulskåror och pusselknopp", "rak trä räls spår brio", "#C2955A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STRAIGHT_SHORT, CAT_TRACKS, KIND_TRACK, SW_NONE, "Kort rakbit", "Liten pusselbit i ljust bokträ", "kort rak trä spår brio", "#B6874E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STRAIGHT_LONG, CAT_TRACKS, KIND_TRACK, SW_NONE, "Lång rak träbit", "Dubbel längd för långa träspår", "långt rak trä räls spår brio dubbel", "#A87942", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Sväng 45°", "Mjukt rundad träkurva i bokträ", "kurva sväng böj 45 trä brio", "#A87942", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_22, CAT_TRACKS, KIND_TRACK, SW_NONE, "Kort sväng 22,5°", "Mjuk liten kurvbit i bokträ", "kort kurva 22 sväng böj trä spår brio", "#B6874E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_90, CAT_TRACKS, KIND_TRACK, SW_NONE, "Hel sväng 90°", "Skarp kvartsvarvskurva i bokträ", "kurva 90 skarp sväng böj trä spår brio", "#9A6D39", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CURVE_OUTER_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Stor sväng 45°", "Ytterkurva för dubbla träspår", "ytterkurva stor sväng trä brio", "#9A6D39", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RAMP_PIER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Träbacke med klippfot", "Uppförsbacke i trä med grå gjuten klippfot", "backe ramp lutning kulle fot pelare stöd höjd trä spår brio", "#0D9488", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RAMP_NO_PIER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Träbacke utan fot", "Uppförsbacke utan fot för brofäste", "backe ramp lutning kulle utan fot bro höjd trä spår brio", "#14B8A6", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ELEVATED_CURVE_45, CAT_TRACKS, KIND_TRACK, SW_NONE, "Upphöjd sväng 45°", "Träkurva på gjutna klippstöd", "högkurva upphöjd kurva 45 pelare fot bro trä spår brio", "#0F766E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_LEFT, CAT_TRACKS, KIND_TRACK, SW_LEFT, "Träväxel vänster", "Välj rakt fram eller vänster spår", "växel vänster trä korsning brio", "#0EA5E9", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_RIGHT, CAT_TRACKS, KIND_TRACK, SW_RIGHT, "Träväxel höger", "Välj rakt fram eller höger spår", "växel höger trä korsning brio", "#0284C7", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_Y, CAT_TRACKS, KIND_TRACK, SW_Y, "Y-växel i trä", "Delar sig lika åt vänster och höger", "y-växel trä korsning gren brio", "#2563EB", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SWITCH_3WAY, CAT_TRACKS, KIND_TRACK, SW_THREE_WAY, "Trevägsväxel", "Tre vägar att välja mellan", "trevägsväxel 3 trä korsning brio", "#7C3AED", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CROSSING_90, CAT_TRACKS, KIND_TRACK, SW_NONE, "Träkorsning 90°", "Fyrvägskorsning i bokträ", "korsning kryss 90 trä brio", "#4F46E5", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BUMPER, CAT_TRACKS, KIND_TRACK, SW_NONE, "Stoppkloss", "Röd trästopp för slutet av banan", "stoppbock stoppkloss slut trä brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Lok (3rd-person chase camera strax bakom och ovan loket)
    {PART_LOCO_1, CAT_LOCOS, KIND_LOCO, SW_NONE, "Rött trälok", "Klassiskt Brio-lok med silvermagneter och röda hjul", "rött lok trälok klassiskt ånga brio", "#DC2626", true, true, {1.0f, 0.90f, 0.65f}, 3.1f, {0, 0.44f * PART_SCALE, 0.78f * PART_SCALE}, 0.64f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.44f * PART_SCALE, 0.69f * PART_SCALE}},
    {PART_LOCO_2, CAT_LOCOS, KIND_LOCO, SW_NONE, "Grönt ånglok", "Klassiskt grönt trälok med lokförare och röda hjul", "grönt lok ånglok rök trä brio", "#16A34A", true, true, {1.0f, 0.94f, 0.72f}, 3.1f, {0, 0.44f * PART_SCALE, 0.78f * PART_SCALE}, 0.64f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.44f * PART_SCALE, 0.69f * PART_SCALE}},
    {PART_LOCO_3, CAT_LOCOS, KIND_LOCO, SW_NONE, "Gult tunnelbanetåg", "Modern gul BRIO World-vagn med stora fönster", "gult lok tunnelbanetåg metro ellok trä brio", "#EAB308", false, true, {1.0f, 0.95f, 0.75f}, 3.2f, {0, 0.42f * PART_SCALE, 0.80f * PART_SCALE}, 0.66f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.42f * PART_SCALE, 0.71f * PART_SCALE}},
    {PART_LOCO_4, CAT_LOCOS, KIND_LOCO, SW_NONE, "Blått godslok", "Stark blå BRIO-dragare med silvermagneter", "blått lok diesellok trä brio", "#2563EB", false, true, {0.95f, 0.95f, 1.0f}, 3.2f, {0, 0.42f * PART_SCALE, 0.80f * PART_SCALE}, 0.66f * PART_SCALE, {0, 2.45f * PART_SCALE, -3.45f * PART_SCALE}, {0, 0.55f * PART_SCALE, 4.6f * PART_SCALE}, {0, 0.42f * PART_SCALE, 0.71f * PART_SCALE}},

    // Vagnar
    {PART_WAGON_PASSENGER, CAT_WAGONS, KIND_WAGON, SW_NONE, "Passagerarvagn", "Silverröd BRIO-vagn med stora sidofönster", "passagerarvagn personvagn vagn brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0.58f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_CARGO, CAT_WAGONS, KIND_WAGON, SW_NONE, "Godsvagn", "Gul öppen BRIO-vagn med målad lastlåda", "godsvagn last klossar vagn brio", "#EAB308", false, false, {0,0,0}, 0, {0,0,0}, 0.56f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_TIMBER, CAT_WAGONS, KIND_WAGON, SW_NONE, "Timmervagn", "Lastad med runda magnetstockar", "timmervagn stockar trä vagn brio", "#B45309", false, false, {0,0,0}, 0, {0,0,0}, 0.56f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_TANK, CAT_WAGONS, KIND_WAGON, SW_NONE, "Kolvagn", "Röd vagn fylld med kol och magnetknapp", "kolvagn tankvagn kol vagn brio", "#B91C1C", false, false, {0,0,0}, 0, {0,0,0}, 0.56f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WAGON_MAIL, CAT_WAGONS, KIND_WAGON, SW_NONE, "Djurvagn", "Grön öppen spjälvagn för bondgårdens djur", "djurvagn postvagn grön vagn brio", "#16A34A", false, false, {0,0,0}, 0, {0,0,0}, 0.56f * PART_SCALE, {0,0,0}, {0,0,0}, {0,0,0}},

    // Stationer & Kranar (PART_STATION är integrerad med 2 rakspår!)
    {PART_STATION, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Trästation", "Öppen Brio-station i bokträ med välvt grönt plasttak", "station tågstation perrong hus trä spår räls brio", "#16A34A", false, true, {1.0f, 0.88f, 0.58f}, 2.5f, {-0.72f * PART_SCALE, 0.88f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_DEPOT, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Lokstall i trä", "Bokträstall över två rakspår med välvt rött plasttak och automatiska portar", "lokstall garage hus trä spår räls portar brio", "#DC2626", false, true, {1.0f, 0.88f, 0.60f}, 2.2f, {0, 1.35f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CRANE, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Magnetkran", "Klassisk röd BRIO-kran med bokträfot och magnetkrok", "kran lyftkran magnetkran brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_STUGA, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Svensk stuga", "Litet falurött trähus", "stuga hus röd brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGNAL_BOX, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Kontrolltorn", "Trätorn vid bangården för tågklareraren", "ställverk ställverkstorn torn kontrolltorn byggnad hus brio", "#64748B", false, true, {1.0f, 0.90f, 0.62f}, 2.2f, {0, 1.55f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CHURCH, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Träkyrka", "Vit liten kyrka med rött tak och torn", "kyrka torn vit byggnad hus brio", "#E2E8F0", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_VILLA, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Trävilla", "Mysigt litet bostadshus i trä", "villa hus bostad byggnad brio", "#EAB308", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Tunnlar & Broar
    {PART_TUNNEL, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Grönt leksaksberg", "Blankt tvåtonat grönt plastberg med rundad tunnel", "tunnel trätunnel berg spår brio", "#16A34A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BRIDGE, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Röd bågbro", "Klassisk Brio-bro med välvda röda plastbågar", "bro bågbro träbro röd spår brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_HIGH_BRIDGE, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Högbro med klippstöd", "Röd välvd högbro på gjutna mörkgrå klippfötter", "viadukt högbro bro pelare fot upphöjd trä spår brio", "#B91C1C", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_LEVEL_CROSSING, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Bomkorsning", "Grå plastkorsning med fällbara gula bommar", "plankorsning bommar korsning ljus brio", "#EAB308", false, true, {1.0f, 0.25f, 0.15f}, 1.8f, {0.65f * PART_SCALE, 0.89f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Skyltar & Ljus
    {PART_SIGNAL, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Leksakssignal", "Grå Brio-signal med röd stopparm", "signal ljus skylt grön röd brio", "#10B981", false, true, {0.15f, 1.0f, 0.35f}, 2.2f, {0, 1.51f * PART_SCALE, 0.16f * PART_SCALE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_LAMP, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Perronglampa", "Mysig gul lyktstolpe", "lampa gatlykta ljus lykta brio", "#FCD34D", false, true, {1.0f, 0.86f, 0.55f}, 2.7f, {0, 1.76f * PART_SCALE, 0.0f}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGN_CROSS, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Varningsskylt", "Gult och rött kryssmärke i trä", "skylt kryssmärke varning brio", "#FBBF24", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_SIGN_SPEED, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Stoppskylt", "Tydlig blå/vit järnvägsskylt", "skylt stopp hastighet tavla brio", "#3B82F6", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CATENARY, CAT_SIGNS, KIND_SCENERY, SW_NONE, "Elstolpe", "Stolpe med arm längs tågspåret", "kontaktledning elstolpe mast tråd ellok brio", "#475569", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},

    // Omgivning
    {PART_TREE_PINE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Trägran", "Utskuren bokträgran med målad grön framsida", "gran träd skog omgivning brio", "#15803D", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TREE_OAK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Träbuske / träd", "Utskuret lövträd i bokträ med grön målning", "lövträd träd buske omgivning brio", "#16A34A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROCK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Stenblock", "Trästen till banans landskap", "klippa sten berg omgivning brio", "#78716C", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CAR, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Träbil", "Röd/blå klassisk leksaksbil", "bil träbil fordon omgivning brio", "#EF4444", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROAD_STRAIGHT, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Träväg rak", "Rak bilväg i ljust bokträ med vita linjer", "asfaltsväg väg gata träväg bokträ omgivning brio", "#C2955A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROAD_CURVE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Vägkorsning", "Bred vägplan i bokträ för korsningar", "asfaltsväg torg plan korsning träväg omgivning brio", "#B6874E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_HEDGE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Buskhäck", "Grön leksakshäck till trädgården", "häck trädgårdshäck buske omgivning brio", "#3F6212", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_FENCE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Staket", "Litet trästaket runt gården", "staket trästaket gärdsgård omgivning brio", "#92400E", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BUS, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Träbuss", "Grön och bokträfärgad BRIO-buss", "buss stadsbuss fordon omgivning brio", "#16A34A", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TRUCK, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Trälastbil", "Röd BRIO-lastbil med grått flak", "lastbil gods fordon omgivning brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_KIOSK, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Träkiosk", "Liten leksakskiosk vid tågstationen", "kiosk tidningskiosk markis byggnad hus brio", "#DC2626", false, true, {1.0f, 0.90f, 0.62f}, 1.9f, {0, 0.72f * PART_SCALE, 0.45f * PART_SCALE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_BARN, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Trälada", "Röd bondgårdslada i trä med vedtrave", "lada bondgård faluröd ved byggnad hus brio", "#991B1B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_ROWHOUSE, CAT_BUILDINGS, KIND_SCENERY, SW_NONE, "Trälänga", "Litet radhus i varma pastellfärger", "radhus hus bostad byggnad brio", "#F59E0B", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_TREE_AUTUMN, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Höstträd i trä", "Utskuret lövträd i bokträ med höstfärger", "höstträd träd höst löv natur omgivning brio", "#D97706", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_PEOPLE, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Träfigurer", "Färgglada små passagerare i trä", "passagerare figurer folk människor gubbar omgivning brio", "#2563EB", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_RED_TUNNEL, CAT_TUNNELS, KIND_TRACK, SW_NONE, "Röd rörtunnel", "Blank röd BRIO-rörtunnel med grå ändringar och titthål", "rörtunnel tunnel röd rör plast spår brio", "#DC2626", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_METRO_STATION, CAT_BUILDINGS, KIND_TRACK, SW_NONE, "Tunnelbanestation", "Rundad grå BRIO-tunnelbanestation med röda dörrar", "tunnelbana metro banhall station spår brio", "#64748B", false, true, {1.0f, 0.90f, 0.65f}, 2.6f, {0, 1.35f * PART_SCALE, L_BASE}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_CARGO_SHIP, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Lastbåt", "Marinblå BRIO-lastbåt med röda magnetcontainrar", "lastbåt båt fartyg skepp hamn omgivning brio", "#1E3A5F", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_WOOD_ANIMALS, CAT_SCENERY, KIND_SCENERY, SW_NONE, "Trädjur & savannträd", "Utskuren elefant, zebra och akacieträd i bokträ", "trädjur savann elefant zebra djur omgivning brio", "#CA8A04", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
    {PART_FLEX, CAT_TRACKS, KIND_TRACK, SW_NONE, "Flexspår (Koppla ihop)", "Böjbart träspår som alltid kopplar ihop två öppna ändar i valfri höjd", "flex flexspår koppla ihop skarv trä spår räls bro backe brio", "#10B981", false, false, {0,0,0}, 0, {0,0,0}, 0, {0,0,0}, {0,0,0}, {0,0,0}},
};

const PartDef* get_part_def(TrainSystem sys, i32 partId) {
    if (partId < 0 || partId >= PART_COUNT) return nullptr;
    return (sys == SYSTEM_MARKLIN) ? &MARKLIN_PARTS[partId] : &BRIO_PARTS[partId];
}

void build_catalog_json(TrainSystem sys, StrBuf& out) {
    out.clear();
    out.append("{\"system\":");
    out.appendInt((i32)sys);
    out.append(",\"categories\":[");
    for (i32 c = 0; c < CAT_COUNT; ++c) {
        if (c > 0) out.appendChar(',');
        out.append("{\"id\":");
        out.appendInt(c);
        out.append(",\"label\":");
        out.appendJsonStr(CAT_LABELS[c]);
        out.appendChar('}');
    }
    out.append("],\"parts\":[");
    for (i32 i = 0; i < PART_COUNT; ++i) {
        if (i > 0) out.appendChar(',');
        const PartDef* p = get_part_def(sys, i);
        out.append("{\"id\":");
        out.appendInt((i32)p->id);
        out.append(",\"cat\":");
        out.appendInt((i32)p->category);
        out.append(",\"catLabel\":");
        out.appendJsonStr(category_label(p->category));
        out.append(",\"kind\":");
        out.appendInt((i32)p->kind);
        out.append(",\"name\":");
        out.appendJsonStr(p->name);
        out.append(",\"desc\":");
        out.appendJsonStr(p->desc);
        out.append(",\"tags\":");
        out.appendJsonStr(p->tags);
        out.append(",\"accent\":");
        out.appendJsonStr(p->accentHex);
        out.appendChar('}');
    }
    out.append("]}");
}
