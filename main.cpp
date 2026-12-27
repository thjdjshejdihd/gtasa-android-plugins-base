// Mixed Goods Delivery - rebuilt from the original CLEO script by cheeseburger
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/game_sa/base/Timer.h>
#include <plugin-sdk/game_sa/engine/Markers.h>
#include <plugin-sdk/game_sa/engine/Messages.h>
#include <plugin-sdk/game_sa/engine/MobileMenu.h>
#include <plugin-sdk/game_sa/utils/OpcodeCaller.h>
#include <cstdio>
#include <cstring>

MYMOD(cheeseburger.mixedgoods, MixedGoodsDelivery, 1.0, cheeseburger)

namespace {
constexpr int PAY = 3000;
constexpr unsigned TIME_LIMIT = 360000, RETURN_LIMIT = 30000;
constexpr int TRUCK = 478, BOX = 1299;

struct Spot { float x, y, z, heading; };
const Spot PICKUP = {330.823f, -43.626f, 1.494f, 0.0f};
const Spot DROPS[8] = {
    {2556.623f, -2407.042f, 13.634f, 130.0f}, {2813.920f, -1182.890f, 25.266f, 90.0f},
    {2002.821f, -2091.557f, 13.547f, 0.0f},   {2075.521f, -1571.001f, 13.411f, 90.0f},
    {2592.254f, -948.433f, 81.388f, 13.0f},   {2158.564f, -1800.782f, 13.372f, 90.0f},
    {1038.997f, -640.379f, 120.117f, 190.0f}, {930.993f, -854.306f, 93.492f, 196.0f}};

enum State { IDLE, FADE_OUT, DRIVING, ARRIVED, COOLDOWN };
State state = IDLE;
int ped, truck, box, blip, pickupBlip, drop;
unsigned stateStart, deadline, leftAt;
bool away;
char hud[160];

unsigned Now() { return CTimer::GetTimeInMS(); }
void Go(State s) { state = s; stateStart = Now(); }
void Fade(int dir) { Command<0x016A>(1000, dir); }  // 0 = out, 1 = in
void Control(bool on) { Command<0x01B4>(0, on ? 1 : 0); }

// Which spot should have the short red cylinder. Drawn by DrawMarker().
const Spot *shown;
float shownSize;
void ShowCheckpoint(const Spot *s, float size = 0.0f) {
    shown = s;
    shownSize = size;
}

// The marker must be placed every frame, while the game runs its scripts
void DrawMarker() {
    if (!shown) return;
    CVector pos(shown->x, shown->y, shown->z - 1.0f);
    C3dMarkers::PlaceMarkerSet(shown == &PICKUP ? 0x4D470001 : 0x4D470002, MARKER3D_CYLINDER, pos, shownSize,
                               255, 0, 0, 100, 2048, 0.1f, 0);
}

void RemoveBlip() {
    if (blip) Command<0x0164>(blip);
    blip = 0;
}
void DestinationBlip() {
    RemoveBlip();
    Command<0x018A>(DROPS[drop].x, DROPS[drop].y, DROPS[drop].z, &blip);
}

void Start() {
    if (pickupBlip) Command<0x0164>(pickupBlip);
    pickupBlip = 0;
    Command<0x0247>(TRUCK);
    Command<0x0247>(BOX);
    Command<0x038B>();
    Command<0x0506>(TRUCK, 4, 1);
    Command<0x00A5>(TRUCK, 317.207f, -52.958f, 1.278f, &truck);
    Command<0x0175>(truck, 180.0f);
    Command<0x072A>(ped, truck);
    Command<0x0107>(BOX, 0.0f, 0.0f, 0.0f, &box);
    Command<0x08D2>(box, 0.95f);
    Command<0x0681>(box, truck, -0.5f, -2.0f, 0.3f, 0.0f, 0.0f, 0.0f);
    Command<0x0382>(box, 0);
    Command<0x0249>(TRUCK);
    Command<0x0249>(BOX);

    int r = 0;
    Command<0x0209>(0, 8, &r);  // max is excluded, so this gives all 8 drops
    drop = r;
    DestinationBlip();
    deadline = Now() + TIME_LIMIT;
    away = false;
    Command<0x02EB>();
}

void Cleanup(bool deleteTruck) {
    ShowCheckpoint(nullptr);
    RemoveBlip();
    if (Command<0x03CA>(box)) {
        if (deleteTruck) Command<0x0108>(box);
        else Command<0x01C4>(box);
    }
    if (Command<0x056E>(truck)) {
        if (deleteTruck) Command<0x00A6>(truck);
        else Command<0x01C3>(truck);
    }
}

void Fail() {
    Command<0x00BA>("M_FAIL", 3000, 1);
    // Keep the truck if the player is sitting in it, so they aren't dropped
    Cleanup(!(Command<0x056E>(truck) && Command<0x00DB>(ped, truck)));
    Go(COOLDOWN);
}

void Tick() {
    hud[0] = 0;
    if (!Command<0x0256>(0)) {  // dead or busted
        if (state == DRIVING || state == ARRIVED) {
            Cleanup(true);
            Go(COOLDOWN);
        }
        return;
    }
    Command<0x01F5>(0, &ped);
    const unsigned now = Now();

    switch (state) {
    case IDLE:
        if (!pickupBlip) Command<0x02A8>(PICKUP.x, PICKUP.y, PICKUP.z, 51, &pickupBlip);  // truck icon
        ShowCheckpoint(&PICKUP, 2.0f);
        if (Command<0x0102>(ped, PICKUP.x, PICKUP.y, PICKUP.z, 2.0f, 2.0f, 2.0f, 0)) {
            ShowCheckpoint(nullptr);
            Control(false);
            Fade(0);
            Go(FADE_OUT);
        }
        break;

    case FADE_OUT:
        if (now - stateStart < 1100) break;
        Start();
        Fade(1);
        Control(true);
        Go(DRIVING);
        break;

    case DRIVING: {
        if (!Command<0x056E>(truck) || Command<0x0119>(truck) || Command<0x02BF>(truck) || now >= deadline) {
            Fail();
            break;
        }
        const unsigned left = (deadline - now) / 1000;
        if (!Command<0x00DB>(ped, truck)) {
            ShowCheckpoint(nullptr);
            if (!away) {
                away = true;
                leftAt = now;
                RemoveBlip();
                Command<0x0186>(truck, &blip);
                Command<0x07E0>(blip, 1);
            }
            if (now - leftAt >= RETURN_LIMIT) {
                Fail();
                break;
            }
            snprintf(hud, sizeof(hud), "You have %u seconds to return to your vehicle.\nTime Remaining: %u:%02u",
                     (RETURN_LIMIT - (now - leftAt)) / 1000, left / 60, left % 60);
            break;
        }
        if (away) {
            away = false;
            DestinationBlip();
        }
        snprintf(hud, sizeof(hud), "Deliver these mixed goods quickly and safely to the destination.\nTime Remaining: %u:%02u",
                 left / 60, left % 60);
        const Spot &d = DROPS[drop];
        ShowCheckpoint(&d, 4.0f);
        if (Command<0x0103>(ped, d.x, d.y, d.z, 4.0f, 4.0f, 4.0f, 0)) {
            Control(false);
            Command<0x0A30>(truck);
            Command<0x0519>(truck, 1);
            Command<0x00AB>(truck, d.x, d.y, d.z - 0.3f);
            Command<0x0175>(truck, d.heading);
            Command<0x05CD>(ped, truck);
            Fade(0);
            Go(ARRIVED);
        }
        break;
    }

    case ARRIVED:
        if (now - stateStart < 2500) break;
        Cleanup(true);
        Fade(1);
        Control(true);
        Command<0x0109>(0, PAY);
        Command<0x01E3>("M_PASS", PAY, 5000, 1);
        Command<0x0394>(1);
        Go(COOLDOWN);
        break;

    case COOLDOWN:
        if (now - stateStart >= 5000) Go(IDLE);
        break;
    }
}

void Reset() {  // new game or loaded save: old handles are no longer valid
    state = IDLE;
    truck = box = blip = pickupBlip = 0;
    shown = nullptr;
    hud[0] = 0;
}

// Shows hud[] as a game subtitle, in the game's own font
void ShowText() {
    static char last[sizeof(hud)];
    static GxtChar text[200];  // the game keeps a pointer to this
    static unsigned sentAt;
    if (!hud[0]) {
        if (last[0]) CMessages::ClearThisPrint(text);
        last[0] = 0;
        return;
    }
    if (!strcmp(last, hud) && Now() - sentAt < 1000) return;
    if (last[0]) CMessages::ClearThisPrint(text);
    strcpy(last, hud);
    sentAt = Now();

    char ascii[200];
    size_t n = 0;
    for (const char *c = hud; *c && n + 4 < sizeof(ascii); ++c) {  // the game uses ~n~ for new lines
        if (*c == '\n') { memcpy(ascii + n, "~n~", 3); n += 3; }
        else ascii[n++] = *c;
    }
    ascii[n] = 0;
    AsciiToGxtChar(ascii, text);
    CMessages::AddMessageJumpQ("MGOODS", text, 1500, 0, false);
}

void Update() {
    Tick();
    ShowText();
}
}  // namespace

ON_MOD_LOAD() {
    logger->SetTag("MixedGoods");
    Events::gameProcessEvent += Update;
    Events::processScriptsEvent += DrawMarker;
    Events::reInitGameEvent += Reset;
    Events::initGameEvent += Reset;
    logger->Info("Mixed Goods Delivery loaded");
}
