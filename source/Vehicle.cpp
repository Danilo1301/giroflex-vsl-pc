#include "pch.h"
#include "Vehicle.h"
#include "EditorState.h"
#include "Settings.h"
#include "Textures.h"

EditorState g_Editor;

static constexpr unsigned CORONA_ID_BASE = 0x5A000000u;
static constexpr int CORONA_IDS_PER_VEHICLE = 4096;
static constexpr int CORONA_KEEP_MS = 1500;

Vehicle::Vehicle(CVehicle* vehicle, int index) : veh(vehicle), poolIndex(index)
{
    model = veh->m_nModelIndex;
}


bool Vehicle::IsPlayerVehicle() const { return FindPlayerVehicle(0, false) == veh; }

void Vehicle::ResetModelCache()
{
    frames.clear();
    rotators.clear();
    states.clear();
    flashSaved.clear();
    flashTime = -1;
    atomicColors.clear();
    keepAlive.clear();
    followers.clear();
    dummySpaces.clear();
    clump = nullptr;
}

// ------------------------------------------------------------------ estado

void Vehicle::Forget(LightGroup* group)
{
    states.erase(group);
    flashSaved.erase(group);
}

void Vehicle::SyncStates(LightGroupList& groups)
{
    // remove estados de grupos excluidos
    for (auto it = states.begin(); it != states.end();)
    {
        bool found = false;
        for (auto& g : groups)
            if (g.get() == it->first) { found = true; break; }
        if (found) ++it;
        else it = states.erase(it);
    }
    for (auto& g : groups)
    {
        GroupState& s = states[g.get()];
        if (!s.initialized)
        {
            s.initialized = true;
            s.lightsOn = lightsRequested && g->enableWithLights;
            const int count = (int)g->patternCycleSteps.size();
            if (count > 0) s.patternLoop.index = Clamp(g->patternOffset, 0, 1000) % count;
        }
    }
}

GroupState* Vehicle::State(LightGroup* group)
{
    auto it = states.find(group);
    return it == states.end() ? nullptr : &it->second;
}

void Vehicle::SetLights(bool on, bool force)
{
    lightsRequested = on;
    flashTime = -1;
    if (!HasLights()) return;
    auto& groups = LightGroups::Get(model);
    SyncStates(groups);
    for (auto& g : groups)
        if (force || g->enableWithLights) states[g.get()].lightsOn = on;
}

bool Vehicle::SlotExists(int slot) { return LightGroups::SlotCount(model, slot) > 0; }

bool Vehicle::SlotOn(int slot)
{
    for (auto& pair : states)
        if (pair.first->lightSlot == slot && pair.second.lightsOn) return true;
    return false;
}

void Vehicle::ToggleSlot(int slot)
{
    if (!HasLights()) return;
    auto& groups = LightGroups::Get(model);
    SyncStates(groups);
    const bool on = !SlotOn(slot);
    for (auto& g : groups)
        if (g->lightSlot == slot) states[g.get()].lightsOn = on;
}

bool Vehicle::AnyLightsOn()
{
    for (auto& pair : states)
        if (pair.second.lightsOn) return true;
    return false;
}

void Vehicle::NextPattern(LightGroup* group)
{
    GroupState* s = State(group);
    const int count = (int)group->patternCycleSteps.size();
    if (!s || count == 0) return;
    s->patternLoop.index = (s->patternLoop.index + 1) % count;
    s->patternLoop.time = 0;
    s->stepLoop.Reset();
}

void Vehicle::NextPattern(int switchId)
{
    for (auto& pair : states)
        if (switchId == 0 || pair.first->patternSwitchId == switchId) NextPattern(pair.first);
}

// avanca (+1) ou volta (-1) o pattern de todos os grupos ao mesmo tempo
void Vehicle::StepPatterns(int direction)
{
    for (auto& pair : states)
    {
        LightGroup* group = pair.first;
        GroupState& s = pair.second;
        const int count = (int)group->patternCycleSteps.size();
        for (int k = 1; k <= count; k++)
        {
            const int index = ((s.patternLoop.index + direction * k) % count + count) % count;
            const Pattern* p = Patterns::Find(group->patternCycleSteps[index].pattern);
            if (!p || p->Size() != group->PatternSize()) continue;
            s.patternLoop.index = index;
            break;
        }
        s.patternLoop.time = 0;
        s.stepLoop.Reset();
    }
}

void Vehicle::SyncPatterns()
{
    for (auto& pair : states)
    {
        const int count = (int)pair.first->patternCycleSteps.size();
        pair.second.patternLoop.Reset();
        if (count > 0) pair.second.patternLoop.index = pair.first->patternOffset % count;
        pair.second.stepLoop.Reset();
        pair.second.rotateAngle = 0;
        pair.second.fadeA = 1.0f;
        pair.second.fadeB = 0.0f;
        pair.second.fadeDirection = false;
    }
    SetLights(true);
}

// ------------------------------------------------------------------ sirene

bool Vehicle::SirenActive() const
{
    return audio.sirenOn || veh->bSirenOrAlarm;
}

void Vehicle::SetSiren(bool on)
{
    const bool replace = audio.Available() && Bass::Ready() && g_Settings.audioEnabled && g_Settings.replaceGameSiren
        && IsPlayerVehicle();
    if (audio.Available() && g_Settings.audioEnabled) audio.SetSiren(on);
    veh->bSirenOrAlarm = on && !replace;
    lastGameSiren = veh->bSirenOrAlarm;
}

void Vehicle::Emergency(bool on)
{
    SetLights(on);
    SetSiren(on);
    prevSiren = on;
}

void Vehicle::AllOff()
{
    SetSiren(false);
    audio.StopAll();
    prevSiren = false;
    SetLights(false, g_Settings.offTurnsOffAll);
}

bool Vehicle::ReplacesHorn() const
{
    return g_Settings.replaceGameHorn && g_Settings.audioEnabled && Bass::Ready() && audio.HasHorn()
        && IsPlayerVehicle() && audio.sirenOn;
}

// Cala a buzina original: o audio do jogo so toca a buzina enquanto o contador dela nao e zero.
// Nao mexer nos volumes de m_vehicleAudio: eles afetam o som do motor.
void Vehicle::SyncGameHorn()
{
    if (ReplacesHorn()) veh->m_nHornCounter = 0;
}

void Vehicle::UpdateSirenState(int dt)
{
    // atalho com a tecla da buzina (Ctrl + H): o jogo nao pode buzinar nem ligar/desligar a sirene
    if (ignoreHornTime > 0)
    {
        ignoreHornTime -= dt;
        veh->bSirenOrAlarm = lastGameSiren;
        veh->m_nHornCounter = 0;
    }
    SyncGameHorn();

    const bool player = IsPlayerVehicle();

    // audio proprio substitui a sirene original: o comando do jogo vira "liga/desliga"
    if (player && audio.Available() && Bass::Ready() && g_Settings.audioEnabled && g_Settings.replaceGameSiren
        && veh->bSirenOrAlarm)
    {
        veh->bSirenOrAlarm = false;
        audio.SetSiren(!audio.sirenOn);
    }

    const bool now = SirenActive();
    const bool driver = veh->m_pDriver != nullptr;

    if (now != prevSiren)
    {
        prevSiren = now;
        if (driver)
        {
            if (player)
            {
                if (g_Settings.lightsWithSiren)
                {
                    SetLights(now);
                    AudioLibrary::PlayToggleSound(g_Settings.volumeSirens);
                }
            }
            else
            {
                SetLights(now);
                if (audio.Available() && g_Settings.audioEnabled) audio.SetSiren(now);
            }
        }
    }

    // sem motorista: viatura de NPC sempre desliga o audio; a do jogador conforme a opcao
    if (!driver && hadDriver && (audio.sirenOn || audio.hornOn || audio.horn2On))
    {
        const bool wasPlayers = veh == FindPlayerVehicle(0, true);
        if (!wasPlayers || g_Settings.turnOffSirenOnExit)
        {
            audio.StopAll();
            prevSiren = veh->bSirenOrAlarm;
        }
    }
    hadDriver = driver;
    lastGameSiren = veh->bSirenOrAlarm;
}

void Vehicle::StartPullFlash()
{
    if (flashTime >= 0 || !HasLights()) return;
    flashSaved.clear();
    for (auto& pair : states) flashSaved[pair.first] = pair.second.lightsOn;
    flashTime = 0;
}

void Vehicle::UpdatePullFlash(int dt)
{
    if (flashTime < 0) return;
    flashTime += dt;
    const int cycle = g_Settings.pullOnMs + g_Settings.pullOffMs;
    const bool done = flashTime >= cycle * g_Settings.pullTimes;
    const bool on = !done && (flashTime % cycle) < g_Settings.pullOnMs;

    for (auto& pair : states)
    {
        if (done)
        {
            auto it = flashSaved.find(pair.first);
            if (it != flashSaved.end()) pair.second.lightsOn = it->second;
        }
        else if (pair.first->enableWithLights) pair.second.lightsOn = on;
    }
    if (done) flashTime = -1;
}

// ------------------------------------------------------------------ grupo

void Vehicle::UpdateGroup(LightGroup& g, GroupState& s, int dt)
{
    const bool freeze = g_Editor.freeze;   // continua com o menu fechado, ate desmarcar
    const int count = (int)g.patternCycleSteps.size();
    const Pattern* pattern = nullptr;
    const PatternStep* step = nullptr;

    if (count > 0)
    {
        // um so interruptor para todos os grupos e veiculos
        const bool hold = freeze || s.paused || !g_Settings.patternAutoSwitch;
        if (hold) s.patternLoop.time = 0;
        s.patternLoop.Update(dt, count, [&](int i) {
            const int d = g.patternCycleSteps[i].duration;
            return d > 0 ? d : g_Settings.timeBetweenPatterns;
        }, hold);   // hold: nao troca nem com passo mais curto que o quadro

        // primeiro pattern valido a partir do indice atual
        for (int tries = 0; tries < count; tries++)
        {
            const int index = (s.patternLoop.index + tries) % count;
            const Pattern* p = Patterns::Find(g.patternCycleSteps[index].pattern);
            if (p && p->Size() == g.PatternSize())
            {
                pattern = p;
                s.patternLoop.index = index;
                break;
            }
        }
    }

    if (pattern)
    {
        if (s.pattern != pattern->name)
        {
            s.pattern = pattern->name;
            s.stepLoop.Reset();
        }
        s.stepLoop.Update(dt, (int)pattern->steps.size(), [&](int i) { return pattern->steps[i].duration; }, freeze || s.paused);
        if (s.stepLoop.index >= (int)pattern->steps.size()) s.stepLoop.index = 0;
        s.stepNumber = s.stepLoop.index;
        step = &pattern->steps[s.stepLoop.index];
    }
    else s.pattern.clear();

    // fade: as duas metades alternam
    if (s.lightsOn && g.fade)
    {
        const float delta = (float)dt / (float)g.fadeSpeed;
        s.fadeA += s.fadeDirection ? delta : -delta;
        if (s.fadeA <= 0.0f) { s.fadeA = 0.0f; s.fadeDirection = true; }
        if (s.fadeA >= 1.0f) { s.fadeA = 1.0f; s.fadeDirection = false; }
        s.fadeB = 1.0f - s.fadeA;
    }
    else
    {
        s.fadeA = 1.0f;
        s.fadeB = 1.0f;
    }

    if (g.rotate && !freeze)
    {
        s.rotateAngle += 0.001f * dt * g.rotateSpeed;
        s.rotateAngle = std::fmod(s.rotateAngle, 2.0f * PI_F);
    }

    const int n = (int)g.points.size();
    s.leds.assign(n, LedFrame());
    s.smooth.resize(n, 0.0f);

    const bool editing = g_Editor.menuOpen && g_Editor.editing;
    const bool preview = editing && g_Editor.preview && IsPlayerVehicle();

    for (int i = 0; i < n; i++)
    {
        const Point& point = *g.points[i];
        LedFrame& f = s.leds[i];

        f.local = g.PointOffset(i);
        if (g.rotate)
        {
            const float dir = g.rotateInverse ? -1.0f : 1.0f;
            f.local.x += std::sin(s.rotateAngle) * g.rotateDistance * dir;
            f.local.y += std::cos(s.rotateAngle) * g.rotateDistance;
        }
        f.base = f.local;
        f.local = FollowDummy(g, i, f.local);

        const bool left = i < n / 2.0f;
        const bool middle = (n % 2 == 1) && n > 2 && i == n / 2;
        f.corona = middle ? g.color3 : (left ? g.color1 : g.color2);
        f.led = middle ? g.leds.color3 : (left ? g.leds.color1 : g.leds.color2);
        f.ledOff = g.leds.colorOff;
        f.white = g.smallWhiteCoronaColor;
        CRGBA patternWhite(0, 0, 0, 0);

        if (step)
        {
            const bool perLed = i < (int)step->ledColors.size();
            if (step->useCustomLedColor && perLed)
            {
                f.corona = step->ledColors[i].corona;
                f.led = step->ledColors[i].led;
            }
            else
            {
                // cor unica por passo: so troca o que o pattern realmente definiu
                if (step->useCustomColor) f.corona = f.led = step->customColor;
                if (step->useCustomLedColor) f.led = step->customLedColor;
            }
            if (perLed && step->useCustomLedColor && step->ledColors[i].white.a != 0)
                patternWhite = step->ledColors[i].white;
            else if (step->useCustomWhiteColor && step->customWhiteColor.a != 0)
                patternWhite = step->customWhiteColor;
        }

        if (point.useCustomColor) f.corona = point.customColor;
        if (point.useCustomLedColor)
        {
            f.led = point.ledColorOn;
            f.ledOff = point.ledColorOff;
        }
        if (point.useCustomWhiteColor) f.white = point.customWhiteColor;
        if (patternWhite.a != 0) f.white = patternWhite;   // como no mobile: o pattern vence

        const int dataIndex = g.isPositionLightGroup ? (int)point.sirenPosition : i;
        f.on = step && step->IsOn(dataIndex);
        if (g.freezeLights) f.on = true;
        if (!s.lightsOn && !g.alwaysEnabled && !preview) f.on = false;
        if (freeze && (g_Editor.menuOpen || s.lightsOn || g.alwaysEnabled)) f.on = true;
        if (g_Editor.menuOpen && g_Editor.onlyCurrent && g_Editor.group != &g) f.on = false;

        if (editing && g_Editor.editColors && g_Editor.group == &g)
        {
            f.corona = g_Settings.editCorona;
            f.led = g_Settings.editLed;
            f.white = g_Settings.editWhite;
        }
        if (f.corona.a == 0) f.on = false;

        // fade suave por LED
        const float speed = (float)dt / (float)g.smoothLedFadeSpeed;
        s.smooth[i] = Clamp(s.smooth[i] + (f.on ? speed : -speed), 0.0f, 1.0f);

        const float side = i < n / 2 ? s.fadeA : s.fadeB;
        f.intensity = f.on ? (g.fade ? side : 1.0f) : 0.0f;
        if (g.smoothLedFade) f.intensity = f.on ? f.intensity * s.smooth[i] : s.smooth[i];

        if (f.intensity > 0.0f)
        {
            const eSirenDirection dir = point.direction != eSirenDirection::BOTH ? point.direction : g.direction;
            f.viewMult = ViewMultiplier(dir, f.local);
            if (point.rotateObject.Active()) f.viewMult *= RotatorMultiplier(point, f.local);
        }
    }
}

// Quanto a luz aparece conforme o angulo da camera (FRENTE / TRAS / LADOS)
float Vehicle::ViewMultiplier(eSirenDirection direction, const CVector& local) const
{
    if (direction == eSirenDirection::BOTH || !veh->m_matrix) return 1.0f;

    const CVector camera = TheCamera.GetPosition();
    const CMatrix* m = VehicleMatrix(veh);
    const CVector rel = camera - m->pos;
    const CVector& right = m->right;
    const CVector& forward = m->up;
    const float x = rel.x * right.x + rel.y * right.y;
    const float y = rel.x * forward.x + rel.y * forward.y;

    // 0 = lado do proprio LED, +90 = frente, -90 = tras
    const float angle = std::atan2(y, local.x < 0 ? -x : x) * 180.0f / PI_F;

    if (direction == eSirenDirection::SIDES)
    {
        const float range = g_Settings.sideRange, fade = 10.0f;
        return Clamp((range + fade - std::fabs(angle)) / fade, 0.0f, 1.0f);
    }

    const float a = direction == eSirenDirection::FRONT ? angle : -angle;
    if (a <= 0.0f) return 0.0f;
    if (a < 20.0f) return a / 20.0f;
    if (a <= 160.0f) return 1.0f;
    return Clamp((180.0f - a) / 20.0f, 0.0f, 1.0f);
}

// Direcao em que a lampada do rotator "olha". Mesma conta do mobile, para o "directionFix"
// salvo no JSON valer igual: angulo tirado da matriz LOCAL do objeto, somado ao fix e
// aplicado sobre a frente do veiculo.
bool Vehicle::RotatorDirection(const Point& point, float& dx, float& dy)
{
    RwFrame* frame = FindFrame(point.rotateObject.object);
    if (!frame || !veh->m_matrix) return false;

    const RwMatrix& m = frame->modelling;
    const float roll = std::fabs(m.at.y) > 0.998f ? 0.0f : std::atan2(-m.up.y, m.right.y);
    const float a = roll + point.rotateObject.directionFix;
    const CVector& forward = veh->m_matrix->up;
    dx = forward.x * std::cos(a) - forward.y * std::sin(a);
    dy = forward.x * std::sin(a) + forward.y * std::cos(a);
    return true;
}

// Ponto ligado a um rotator: so aparece quando a lampada esta virada para a camera
float Vehicle::RotatorMultiplier(const Point& point, const CVector& local)
{
    float dx, dy;
    if (!RotatorDirection(point, dx, dy)) return 1.0f;

    // angulo medido na ponta do vetor de direcao (como no mobile): 180 graus = de frente
    const CVector world = ToWorld(veh, local);
    const CVector camera = TheCamera.GetPosition();
    const float bx = camera.x - (world.x + dx), by = camera.y - (world.y + dy);

    const float len = std::sqrt((dx * dx + dy * dy) * (bx * bx + by * by));
    if (len < 0.0001f) return 1.0f;
    const float angle = std::acos(Clamp((-dx * bx - dy * by) / len, -1.0f, 1.0f));
    return angle > PI_F / 2 ? Clamp((angle - PI_F / 2) / (PI_F / 2), 0.0f, 1.0f) : 0.0f;
}

// ------------------------------------------------------------------ rotators

RwFrame* Vehicle::FindFrame(const std::string& name)
{
    if (name.empty()) return nullptr;
    auto it = frames.find(Lower(name));
    return it == frames.end() ? nullptr : it->second;
}

// Com dummy escolhido, a posicao passa a ser relativa a ele: gira e anda junto.
// Sobe pelas matrizes locais ate a raiz do modelo, ficando no espaco do veiculo.
RwFrame* Vehicle::DummyOf(const LightGroup& g, int i)
{
    if (i < 0 || i >= (int)g.points.size()) return nullptr;
    const std::string& own = g.points[i]->followDummy;
    return FindFrame(own.empty() ? g.followDummy : own);
}

CVector Vehicle::FollowDummy(const LightGroup& g, int i, CVector local)
{
    return FromFrame(DummyOf(g, i), local);
}

CVector Vehicle::FromFrame(RwFrame* frame, CVector local) const
{
    if (!frame || !veh->m_pRwClump) return local;

    const auto measured = dummySpaces.find(frame);
    if (measured != dummySpaces.end())
    {
        const DummySpace& d = measured->second;
        return CVector(
            d.right.x * local.x + d.up.x * local.y + d.at.x * local.z + d.pos.x,
            d.right.y * local.x + d.up.y * local.y + d.at.y * local.z + d.pos.y,
            d.right.z * local.x + d.up.z * local.y + d.at.z * local.z + d.pos.z);
    }
    // ainda nao desenhado: soma as matrizes locais
    const RwFrame* root = (RwFrame*)veh->m_pRwClump->object.parent;
    for (; frame && frame != root; frame = RwFrameGetParent(frame))
    {
        const RwMatrix& m = frame->modelling;
        local = CVector(
            m.right.x * local.x + m.up.x * local.y + m.at.x * local.z + m.pos.x,
            m.right.y * local.x + m.up.y * local.y + m.at.y * local.z + m.pos.y,
            m.right.z * local.x + m.up.z * local.y + m.at.z * local.z + m.pos.z);
    }
    return local;
}

CVector Vehicle::PointLocal(const LightGroup& g, int i)
{
    return FollowDummy(g, i, g.PointOffset(i));
}

std::vector<std::string> Vehicle::FrameNames()
{
    std::vector<std::string> out;
    for (const auto& pair : frames) out.push_back(pair.first);
    return out;
}

void Vehicle::UpdateRotators(LightGroupList& groups, int dt)
{
    struct Wanted { const LightGroupRotateObject* config; float speed; bool run; };
    std::map<RwFrame*, Wanted> wanted;
    std::set<RwFrame*> used;

    auto restore = [](RwFrame* frame, const Rotator& r) {
        frame->modelling = r.original;
        RwMatrixUpdate(&frame->modelling);
        RwFrameUpdateObjects(frame);
    };

    // com o menu Rotators aberto e "acender enquanto edita", gira mesmo desligado
    const bool preview = g_Editor.menuOpen && g_Editor.editing && g_Editor.preview && IsPlayerVehicle();

    for (auto& g : groups)
    {
        const GroupState& s = states[g.get()];
        for (auto& p : g->points)
        {
            const LightGroupRotateObject& o = p->rotateObject;
            if (!o.Active()) continue;
            RwFrame* frame = FindFrame(o.object);
            if (!frame) continue;

            const bool run = o.rotateAlways || s.lightsOn || preview;
            auto it = wanted.find(frame);
            if (it == wanted.end()) wanted[frame] = { &o, run ? o.speed : 0.0f, run };
            else if (run && !it->second.run) it->second = { &o, o.speed, true };
            // como no mobile: cada ponto ligado ao mesmo objeto soma a sua velocidade
            else if (run && o.mode == eRotateMode::CONTINUOUS && it->second.config->mode == o.mode
                     && it->second.config->axis == o.axis)
                it->second.speed += o.speed;
        }
    }

    for (auto& entry : wanted)
    {
        RwFrame* frame = entry.first;
        const LightGroupRotateObject& o = *entry.second.config;
        used.insert(frame);

        auto it = rotators.find(frame);
        if (it != rotators.end() && (it->second.axis != (int)o.axis || it->second.mode != (int)o.mode))
        {
            restore(frame, it->second);
            rotators.erase(it);
            it = rotators.end();
        }
        if (it == rotators.end())
        {
            Rotator r;
            r.original = frame->modelling;
            r.axis = (int)o.axis;
            r.mode = (int)o.mode;
            it = rotators.emplace(frame, r).first;
        }

        if (!entry.second.run) continue;
        if (g_Editor.freeze) continue;

        Rotator& r = it->second;
        const RwV3d axis = { o.axis == eRotateObjectAxis::X ? 1.0f : 0.0f,
                             o.axis == eRotateObjectAxis::Y ? 1.0f : 0.0f,
                             o.axis == eRotateObjectAxis::Z ? 1.0f : 0.0f };
        const RwV3d position = frame->modelling.pos;
        const float step = entry.second.speed * dt / 30.0f;

        if (o.mode == eRotateMode::CONTINUOUS)
        {
            RwMatrixRotate(&frame->modelling, &axis, step, rwCOMBINEPRECONCAT);
        }
        else
        {
            const float limit = std::fabs(o.oscillationAngle);
            r.angle += std::fabs(step) * r.direction;
            if (r.angle >= limit) { r.angle = limit; r.direction = -1; }
            if (r.angle <= -limit) { r.angle = -limit; r.direction = 1; }
            frame->modelling = r.original;
            RwMatrixRotate(&frame->modelling, &axis, o.speed < 0 ? -r.angle : r.angle, rwCOMBINEPRECONCAT);
        }
        frame->modelling.pos = position;
        RwMatrixUpdate(&frame->modelling);
        RwFrameUpdateObjects(frame);
    }

    // objeto removido ou trocado no editor: volta ao original
    for (auto it = rotators.begin(); it != rotators.end();)
    {
        if (used.count(it->first)) { ++it; continue; }
        restore(it->first, it->second);
        it = rotators.erase(it);
    }
}

// ------------------------------------------------------------------ LEDs 3D

void Vehicle::UpdateAtomicColors(LightGroupList& groups)
{
    atomicColors.clear();

    auto put = [this](const std::string& name, const CRGBA& color, bool lit) {
        auto it = atomicColors.find(name);
        if (it == atomicColors.end()) atomicColors[name] = { color, lit };
        else if (lit || !it->second.lit) it->second = { color, lit };   // aceso tem prioridade
    };

    for (auto& g : groups)
    {
        const GroupState& s = states[g.get()];
        const LightbarSettings& leds = g->leds;

        for (int i = 0; i < (int)s.leds.size(); i++)
        {
            const LedFrame& f = s.leds[i];
            const Point& point = *g->points[i];
            const bool lit = f.intensity > 0.0f;

            if (leds.Any())
            {
                CRGBA color = lit ? ScaleColor(f.led, f.intensity) : f.ledOff;
                if (leds.useLightbarLeds)
                    put(Lower(leds.objectPrefix) + std::to_string(i + leds.lightbarStartIndex), color, lit);
                if (leds.useNormalLeds)
                    put("led-" + std::to_string(i + leds.normalStartIndex), color, lit);
            }

            if (!point.object.empty() && point.object != "[none]")
            {
                const CRGBA on = point.useCustomLedColor ? f.led : f.corona;
                put(Lower(point.object), lit ? ScaleColor(on, f.intensity) : f.ledOff, lit);
            }
        }
    }
}

namespace {
    // direct = desenha a peca na hora, sem passar pelo desenho original (helicoptero)
    struct LedDraw { RpAtomicCallBackRender original; CRGBA color; bool lit; bool direct; };
    std::map<RpAtomic*, LedDraw> ledDraws;   // so tem conteudo enquanto a viatura esta sendo desenhada

    RpLight* CollectAmbient(RpLight* light, void* data)
    {
        if (light->object.object.subType == rpLIGHTAMBIENT)
            static_cast<std::vector<std::pair<RpLight*, RwRGBAReal>>*>(data)->push_back({ light, light->color });
        return light;
    }

    // O pipeline de veiculos do GTA SA (PC) pinta de PRETO qualquer material com uma destas cores exatas,
    // usadas como marcador de pintura do carro e de farois/lanternas. Ex.: ciano puro (0,255,255).
    // Muda um canal em 1/255: a cor continua igual na tela e a peca acende.
    CRGBA AvoidGameMarkerColor(CRGBA c)
    {
        static const unsigned char markers[8][3] = {
            { 255, 0, 175 }, { 185, 255, 0 }, { 60, 255, 0 }, { 255, 60, 0 },
            { 255, 175, 0 }, { 0, 255, 200 }, { 255, 0, 255 }, { 0, 255, 255 }
        };
        for (const auto& m : markers)
        {
            if (c.r != m[0] || c.g != m[1] || c.b != m[2]) continue;
            if (c.g == 255) c.g = 254;
            else c.r = 254;
            break;
        }
        return c;
    }

    RpAtomic* RenderLed(RpAtomic* atomic)
    {
        const auto found = ledDraws.find(atomic);
        if (found == ledDraws.end() || !atomic->geometry) return AtomicDefaultRenderCallBack(atomic);
        const LedDraw draw = found->second;
        if (draw.direct)
        {
            static bool logged = false;
            if (!logged) { logged = true; LOG("LED 3D de helicoptero desenhado"); }
        }

        RpGeometry* geometry = atomic->geometry;
        const RwUInt32 flags = geometry->flags;
        // LIGHT: peca exportada sem iluminacao e sem o prelit sairia preta
        geometry->flags = (flags | rpGEOMETRYMODULATEMATERIALCOLOR | rpGEOMETRYLIGHT) & ~rpGEOMETRYPRELIT;

        struct Saved { RpMaterial* material; RwRGBA color; RwSurfaceProperties surface; RwTexture* texture; };
        std::vector<Saved> saved;
        bool transparent = false;
        const CRGBA c = AvoidGameMarkerColor(draw.color);
        for (RpMaterial* material : VehicleDummy::GetMaterials(geometry))
        {
            saved.push_back({ material, material->color, material->surfaceProps, material->texture });
            // peca translucida no modelo: o jogo adiaria o desenho e a cor se perderia
            if (material->color.alpha < 255) transparent = true;
            // aceso usa o alpha da cor (como no mobile): LED invisivel no modelo aparece ao acender
            material->color = { c.r, c.g, c.b,
                draw.lit ? c.a : std::min(material->color.alpha, c.a) };
            // so luz ambiente: "specular" no PC guarda flags de reflexo do material, nao mexer
            material->surfaceProps.ambient = draw.lit ? g_Settings.ledBrightness : 1.0f;
            material->surfaceProps.diffuse = 0.0f;
            // textura vermelha/ambar apagaria azul e ciano
            if (draw.lit && g_Settings.ledPure) material->texture = nullptr;
            if (material->color.alpha < 255) transparent = true;
        }

        // ambiente branco so durante esta peca: aparece a cor escolhida, a qualquer hora do jogo
        std::vector<std::pair<RpLight*, RwRGBAReal>> lights;
        if (Scene.m_pWorld) RpWorldForAllLights(Scene.m_pWorld, CollectAmbient, &lights);
        for (size_t i = 0; i < lights.size(); i++)
        {
            const float v = i == 0 ? 1.0f : 0.0f;
            const RwRGBAReal color = { v, v, v, 1.0f };
            RpLightSetColor(lights[i].first, &color);
        }

        // peca transparente iria para a fila de transparentes e perderia a cor: desenha ja
        RpAtomic* result = transparent || draw.direct ? AtomicDefaultRenderCallBack(atomic) : draw.original(atomic);

        for (auto& l : lights) RpLightSetColor(l.first, &l.second);
        for (auto it = saved.rbegin(); it != saved.rend(); ++it)
        {
            it->material->color = it->color;
            it->material->surfaceProps = it->surface;
            it->material->texture = it->texture;
        }
        geometry->flags = flags;
        return result;
    }
}

Vehicle::~Vehicle()
{
    // so tira da lista: aqui as pecas podem nem existir mais (nao mexer nelas)
    for (RpAtomic* atomic : ledAtomics) ledDraws.erase(atomic);
}

bool Vehicle::PersistentLeds() const
{
    return veh->m_nVehicleSubClass == VEHICLE_HELI || veh->m_nVehicleSubClass == VEHICLE_FHELI;
}

// TEMPORARIO: compara onde o dummy esta na logica, antes e depois de o jogo desenhar o veiculo
void Vehicle::LogDummy(const char* stage)
{
    if (CTimer::m_FrameCounter % 30 != 0 || !IsPlayerVehicle()) return;
    for (auto& g : LightGroups::Get(model))
    {
        if (g->points.empty()) continue;
        const std::string name = g->points[0]->followDummy.empty() ? g->followDummy : g->points[0]->followDummy;
        if (name.empty()) continue;
        // ponto de teste 30 cm a frente do dummy, para a rotacao aparecer
        const CVector p = FollowDummy(*g, 0, CVector(0.0f, 0.3f, 0.0f));
        LOG("[Dummy] " << stage << " quadro " << CTimer::m_FrameCounter << " " << name << " = "
            << p.x << " " << p.y << " " << p.z << " volante " << veh->m_fSteerAngle);
        break;
    }
}

// O jogo soma "matriz do veiculo (inclinada, na moto) x posicao". As matrizes locais da moto ja podem
// trazer a inclinacao, entao a posicao e tirada da matriz final (LTM) do dummy, sem contar duas vezes.
void Vehicle::MeasureDummy(RwFrame* frame)
{
    const CMatrix* m = VehicleMatrix(veh);
    if (!m) return;
    const RwMatrix& ltm = *RwFrameGetLTM(frame);

    auto toVehicle = [m](float x, float y, float z) {
        return CVector(x * m->right.x + y * m->right.y + z * m->right.z,
                       x * m->up.x + y * m->up.y + z * m->up.z,
                       x * m->at.x + y * m->at.y + z * m->at.z);
    };
    DummySpace& d = dummySpaces[frame];
    d.right = toVehicle(ltm.right.x, ltm.right.y, ltm.right.z);
    d.up = toVehicle(ltm.up.x, ltm.up.y, ltm.up.z);
    d.at = toVehicle(ltm.at.x, ltm.at.y, ltm.at.z);
    d.pos = toVehicle(ltm.pos.x - m->pos.x, ltm.pos.y - m->pos.y, ltm.pos.z - m->pos.z);
}

// o jogo vira o guidao/garfo no PreRender, depois da logica do mod
void Vehicle::UpdateFollowers()
{
    if (clump != veh->m_pRwClump) return;
    for (const Follower& f : followers)
    {
        MeasureDummy(f.frame);
        for (unsigned i = 0; i < MAX_CORONAS; i++)
        {
            CRegisteredCorona& slot = CCoronas::aCoronas[i];
            if (slot.m_dwId != f.id) continue;
            slot.m_vPosn = FromFrame(f.frame, f.base);
            break;
        }
    }
}

void Vehicle::RenderBefore()
{
    UpdateFollowers();
    //LogDummy("antes");
    if (PersistentLeds() || atomicColors.empty()) return;
    RestoreLeds();

    for (RpAtomic* atomic : VehicleDummy::GetAtomics(veh))
    {
        if (!atomic->geometry || !atomic->renderCallBack) continue;
        const auto it = atomicColors.find(VehicleDummy::AtomicName(atomic));
        if (it == atomicColors.end()) continue;

        ledDraws[atomic] = { atomic->renderCallBack, it->second.color, it->second.lit, false };
        atomic->renderCallBack = RenderLed;
        ledAtomics.push_back(atomic);
    }
}

void Vehicle::RenderAfter()
{
    //LogDummy("depois");
    if (!PersistentLeds()) RestoreLeds();
}

void Vehicle::RestoreLeds()
{
    for (RpAtomic* atomic : ledAtomics)
    {
        const auto it = ledDraws.find(atomic);
        if (it == ledDraws.end()) continue;
        atomic->renderCallBack = it->second.original;
        ledDraws.erase(it);
    }
    ledAtomics.clear();
}

void Vehicle::SyncPersistentLeds()
{
    std::vector<RpAtomic*> kept;
    const std::vector<RpAtomic*> atomics = VehicleDummy::GetAtomics(veh);
    for (RpAtomic* atomic : atomics)
    {
        if (!atomic->geometry || !atomic->renderCallBack) continue;
        const bool ours = atomic->renderCallBack == RenderLed;
        const auto found = ledDraws.find(atomic);
        const auto it = atomicColors.find(VehicleDummy::AtomicName(atomic));
        const RpAtomicCallBackRender original = !ours ? atomic->renderCallBack
            : found != ledDraws.end() ? found->second.original : AtomicDefaultRenderCallBack;
        if (it != atomicColors.end())
        {
            ledDraws[atomic] = { original, it->second.color, it->second.lit, true };
            atomic->renderCallBack = RenderLed;
            kept.push_back(atomic);
        }
        else if (ours)
        {
            atomic->renderCallBack = original;
            ledDraws.erase(atomic);
        }
    }
    // pecas que sairam do modelo
    for (RpAtomic* atomic : ledAtomics)
        if (std::find(kept.begin(), kept.end(), atomic) == kept.end()) ledDraws.erase(atomic);
    ledAtomics = kept;

    // uma vez por modelo, no log: ajuda a descobrir por que um LED nao acende
    static std::set<int> logged;
    if (!atomicColors.empty() && logged.insert(model).second)
    {
        LOG("Helicoptero " << model << ": " << (int)kept.size() << " pecas de LED encontradas no modelo");
        if (kept.empty())
            for (RpAtomic* atomic : atomics) LOG("  peca do modelo: " << VehicleDummy::AtomicName(atomic));
    }
}

// ------------------------------------------------------------------ coronas

static void DrawCorona(unsigned id, CVehicle* veh, const CRGBA& c, const CVector& local, float radius,
                       int textureId, const std::string& extra, int flare, float nearClip, float fadeSpeed = 10000.0f)
{
    textureId = Clamp(textureId, 0, 9);
    // o jogo testa a profundidade: sem puxar para a camera a lataria corta a corona ao meio.
    // Valores negativos (padrao do mobile) empurrariam para dentro do carro.
    const float pull = std::max(nearClip, g_Settings.coronaPull);
    RwTexture* texture = extra.empty() ? nullptr : Textures::Extra(extra);
    // com alpha 0 o jogo remove a corona; apagada ela precisa continuar registrada (raio 0)
    const unsigned char alpha = radius > 0.0f ? c.a : std::max<unsigned char>(c.a, 1);
    if (texture)
    {
        CCoronas::RegisterCorona(id, veh, c.r, c.g, c.b, alpha, local, radius, 1000.0f, texture,
            (eCoronaFlareType)flare, true, false, 0, 0.0f, false, pull, 255, fadeSpeed, false, false);
    }
    else
    {
        CCoronas::RegisterCorona(id, veh, c.r, c.g, c.b, alpha, local, radius, 1000.0f, (eCoronaType)textureId,
            (eCoronaFlareType)flare, true, false, 0, 0.0f, false, pull, 255, fadeSpeed, false, false);
    }

    // o jogo so atualiza o brilho da corona no proximo CCoronas::Update (e cria a nova como
    // "fora da tela"); aplica agora para mudar no mesmo quadro que o LED
    for (unsigned i = 0; i < MAX_CORONAS; i++)
    {
        CRegisteredCorona& slot = CCoronas::aCoronas[i];
        if (slot.m_dwId != id) continue;
        slot.m_bOffScreen = false;
        slot.m_nFadeState = alpha;
        break;
    }
}

void Vehicle::RenderCoronas(LightGroupList& groups, int dt)
{
    const unsigned base = CORONA_ID_BASE + (unsigned)poolIndex * CORONA_IDS_PER_VEHICLE;
    int counter = 0;
    const bool editing = g_Editor.menuOpen && g_Editor.editing && g_Editor.editColors;

    // cada corona reserva sempre o mesmo id, acesa ou nao. Uma corona recem-criada so aparece um
    // quadro depois do LED, entao com o giroflex ligado ela fica registrada (raio 0) o tempo todo;
    // desligado, ainda dura CORONA_KEEP_MS e some
    auto next = [&](bool visible, bool hold) -> int {
        if (counter >= CORONA_IDS_PER_VEHICLE) return -1;
        const int k = counter++;
        if ((int)keepAlive.size() <= k) keepAlive.resize(k + 1, 0);
        if (visible || hold) keepAlive[k] = CORONA_KEEP_MS;
        else if (keepAlive[k] > 0) keepAlive[k] -= dt;
        return keepAlive[k] > 0 ? k : -1;
    };

    CPed* player = FindPlayerPed(0);

    for (auto& g : groups)
    {
        const GroupState& s = states[g.get()];
        for (int i = 0; i < (int)s.leds.size(); i++)
        {
            const LedFrame& f = s.leds[i];
            const Point& point = *g->points[i];

            // no fade muda so o brilho (igual ao LED); encolher junto fazia a corona parecer atrasada
            float radius = f.intensity > 0.0f ? g->radius * f.viewMult : 0.0f;
            if (editing && g_Editor.group == g.get()) radius *= g_Settings.editCoronaSize / 100.0f;
            if (point.hideCorona) radius = 0.0f;
            const bool visible = radius > 0.001f;
            const bool armed = (s.lightsOn || g->alwaysEnabled) && !point.hideCorona && g->radius > 0.001f;

            CRGBA color = ScaleColor(f.corona, f.intensity);

            RwFrame* dummy = DummyOf(*g, i);
            const int main = next(visible, armed);
            if (main >= 0 && dummy) followers.push_back({ base + main, dummy, f.base });
            if (main >= 0)
                DrawCorona(base + main, veh, color, f.local, visible ? radius : 0.0f, g->coronaTexture, g->coronaTextureName, 0, g->nearClip);

            if (g->useFlare && player)
            {
                const CVector world = ToWorld(veh, f.local);
                const CVector d = player->GetPosition() - world;
                const float distance = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
                const float scale = (1.0f - distance / std::max(g->flareDistance, 1.0f)) * g->flareIntensity;
                CRGBA flare = color;
                flare.a = (unsigned char)(color.a * Clamp(scale, 0.0f, 1.0f));
                const bool show = visible && flare.a > 0;
                const int k = next(show, armed);
                if (k >= 0 && dummy) followers.push_back({ base + k, dummy, f.base });
                if (k >= 0)
                    DrawCorona(base + k, veh, flare, f.local, 0.0f, g->coronaTexture, g->coronaTextureName,
                        show ? Clamp(g->flareTexture, 1, 2) : 0, g->nearClip);
            }

            if (!g->useSmallWhiteCorona) continue;

            float whiteRadius = radius * g->smallWhiteCoronaScale * point.whiteScale;
            if (editing && g_Editor.group == g.get()) whiteRadius *= g_Settings.editWhiteSize / 100.0f;
            const CRGBA white = ScaleColor(f.white, f.intensity);

            for (const CVector& offset : point.whiteOffsets)
            {
                const bool show = whiteRadius > 0.001f;
                const int k = next(show, armed && g->smallWhiteCoronaScale > 0.0f && point.whiteScale > 0.0f);
                if (k < 0) continue;
                // os pontos brancos giram junto com o dummy
                const CVector local(f.base.x + offset.x, f.base.y + offset.y, f.base.z + offset.z);
                const CVector pos = FromFrame(dummy, local);
                if (dummy) followers.push_back({ base + k, dummy, local });
                DrawCorona(base + k, veh, white, pos, show ? whiteRadius : 0.0f, g->smallWhiteCoronaTexture, g->smallWhiteCoronaTextureName, 0, g->nearClip);
            }
        }
    }

    // direcao do rotator
    if (g_Editor.menuOpen && g_Editor.showDirection && g_Editor.group)
    {
        for (auto& g : groups)
        {
            if (g.get() != g_Editor.group || g_Editor.point < 0 || g_Editor.point >= (int)g->points.size()) continue;
            const Point& p = *g->points[g_Editor.point];
            float dx, dy;
            if (!RotatorDirection(p, dx, dy)) continue;
            const CVector origin = ToWorld(veh, PointLocal(*g, g_Editor.point));
            for (int k = 1; k <= 4; k++)
            {
                const CVector pos(origin.x + dx * 0.25f * k, origin.y + dy * 0.25f * k, origin.z);
                CCoronas::RegisterCorona(base + CORONA_IDS_PER_VEHICLE - k, nullptr, 0, 255, 0, 255, pos, 0.12f, 300.0f,
                    CORONATYPE_SHINYSTAR, FLARETYPE_NONE, false, false, 0, 0.0f, false, 0.3f, 0, 10000.0f, false, false);
            }
        }
    }
}

// ------------------------------------------------------------------ sombras

static void CustomShadow(RwTexture* texture, const CVector& pos, float rotation, float size,
                         unsigned char r, unsigned char g, unsigned char b)
{
    const float s = std::sin(rotation) * size, c = std::cos(rotation) * size;
    CVector p = pos;
    CShadows::StoreShadowToBeRendered(2 /*aditiva*/, texture, &p, -s, c, c, s, 255, r, g, b, 15.0f, false, 1.0f, nullptr, false);
}

void Vehicle::RenderShadows(LightGroupList& groups, int dt, FrameBudget& budget)
{
    if (!veh->m_matrix) return;

    const CVector camera = TheCamera.GetPosition();
    const CVector toVehicle = veh->m_matrix->pos - camera;
    const float distance = std::sqrt(toVehicle.x * toVehicle.x + toVehicle.y * toVehicle.y + toVehicle.z * toVehicle.z);
    const float maxDistance = (float)g_Settings.shadowMaxDistance;
    if (distance > maxDistance) return;
    const float distanceFade = distance > maxDistance * 0.7f ? (maxDistance - distance) / (maxDistance * 0.3f) : 1.0f;

    const float heading = std::atan2(-veh->m_matrix->up.x, veh->m_matrix->up.y);
    // compensa o atraso de um quadro (como no script mobile)
    const CVector velocity = veh->m_vecMoveSpeed * (CTimer::ms_fTimeStep);
    int perVehicle = 0;
    int staticId = 0;

    auto allowed = [&]() {
        if (g_Settings.shadowMaxPerVehicle > 0 && perVehicle >= g_Settings.shadowMaxPerVehicle) return false;
        if (g_Settings.shadowMaxTotal > 0 && budget.shadows >= g_Settings.shadowMaxTotal) return false;
        perVehicle++;
        budget.shadows++;
        return true;
    };

    for (auto& g : groups)
    {
        const GroupState& s = states[g.get()];
        const int n = (int)s.leds.size();
        const GlobalOptim& global = g_Settings.globalShadow;

        // modo automatico global: LEDs "das pontas" acesos de cada lado
        std::vector<bool> globalPick(n, false);
        if (global.enabled && global.mode == 0 && n > 0)
        {
            const int half = n / 2;
            const int k = Clamp(half, 1, 3);
            bool any = false;
            for (int side = 0; side < 2 && half > 0; side++)
            {
                auto lit = [&](int order) { return s.leds[side == 0 ? order : n - 1 - order].intensity > 0.0f; };
                int pick = -1;
                for (int order = k - 1; order < half && pick < 0; order++) if (lit(order)) pick = order;
                for (int order = k - 2; order >= 0 && pick < 0; order--) if (lit(order)) pick = order;
                if (pick >= 0) { globalPick[side == 0 ? pick : n - 1 - pick] = true; any = true; }
            }
            if (!any && (n % 2 == 1) && s.leds[half].intensity > 0.0f) globalPick[half] = true;
        }

        for (int i = 0; i < n; i++)
        {
            const LedFrame& f = s.leds[i];
            if (f.intensity <= 0.0f) continue;
            const Point& point = *g->points[i];

            // ---- sombra por ponto (extraShadows) ----
            if (point.shadow.enabled)
            {
                const LightGroupShadow& sh = point.shadow;
                RwTexture* texture = Textures::Shadow(sh.textureIndex);
                if (texture && allowed())
                {
                    CVector2D forward(veh->m_matrix->up.x, veh->m_matrix->up.y);
                    CVector2D right(veh->m_matrix->right.x, veh->m_matrix->right.y);
                    auto normalize = [](CVector2D& v) {
                        const float len = std::sqrt(v.x * v.x + v.y * v.y);
                        if (len > 0.0001f) { v.x /= len; v.y /= len; }
                    };
                    auto rotate = [](CVector2D& v, float degrees) {
                        const float a = -degrees * PI_F / 180.0f;
                        const float x = v.x * std::cos(a) - v.y * std::sin(a);
                        const float y = v.x * std::sin(a) + v.y * std::cos(a);
                        v.x = x; v.y = y;
                    };
                    normalize(forward);
                    normalize(right);

                    CVector pos = veh->GetPosition();
                    const float ox = f.local.x + sh.position.x, oy = f.local.y + sh.position.y;
                    pos.x += forward.x * oy + right.x * ox;
                    pos.y += forward.y * oy + right.y * ox;

                    if (sh.rotate)
                    {
                        rotate(forward, std::fmod(shadowAngle + sh.rotateOffsetAngle, 360.0f));
                        pos.x += forward.x * sh.rotateOffsetPos;
                        pos.y += forward.y * sh.rotateOffsetPos;
                    }
                    else rotate(forward, sh.angle);

                    const float k = sh.intensity * f.intensity * distanceFade;
                    CShadows::StoreCarLightShadow(veh, (int)(reinterpret_cast<uintptr_t>(veh) + 100 + staticId++),
                        texture, &pos, sh.height * forward.x, sh.height * forward.y,
                        sh.width * forward.y, -sh.width * forward.x,
                        ByteOf(f.corona.r, k), ByteOf(f.corona.g, k), ByteOf(f.corona.b, k), 800.0f);
                }
            }

            // ---- sombra no chao (versao mobile) ----
            const bool custom = point.useCustomShadow;
            GroundShadow ground = custom ? point.ground : g->ground;

            bool draw = ground.render;
            if (global.enabled)
            {
                if (global.mode == 0) draw = globalPick[i];
                else
                {
                    const int k = global.edgePair;
                    draw = k <= 0 || i == k - 1 || i == n - k;
                }
                ground.intensity *= global.intensity;
            }
            else if (!custom && g->shadowEdgePair > 0)
            {
                const int k = g->shadowEdgePair;
                draw = draw && (i == k - 1 || i == n - k);
            }
            if (!draw || ground.size <= 0.0f) continue;

            const float sign = f.local.x > 0 ? 1.0f : -1.0f;
            float ox = g->rotate ? ground.positionX : f.local.x + sign * ground.positionX;
            float rotation = ground.rotation;
            if (g->rotate) rotation = -s.rotateAngle * (g->rotateInverse ? -1.0f : 1.0f);
            if (ground.flip && std::fabs(f.local.x) > 0.15f) rotation += rotation + (f.local.x > 0 ? PI_F : 0.0f);
            rotation += heading;

            CVector pos = ToWorld(veh, CVector(f.local.x + ox, f.local.y + ground.positionY, f.local.z));
            pos.x += velocity.x;
            pos.y += velocity.y;
            pos.z += velocity.z;

            const float k = ground.intensity * f.intensity * distanceFade;
            const unsigned char r = ByteOf(f.corona.r, k), gg = ByteOf(f.corona.g, k), b = ByteOf(f.corona.b, k);
            if (std::max({ r, gg, b }) <= 2 || !allowed()) continue;

            if (RwTexture* texture = Textures::Shadow(ground.texture))
                CustomShadow(texture, pos, rotation, ground.size, r, gg, b);
            else
                plugin::Command<0x016F>(Clamp(ground.texture, 1, 5), pos.x, pos.y, pos.z, rotation, ground.size,
                    255, (int)r, (int)gg, (int)b);
        }
    }
}

// ------------------------------------------------------------------ reflexo / luz dinamica

static void Light(int type, const CVector& pos, const CVector& dir, float radius, float r, float g, float b, CEntity* entity)
{
    CPointLights::AddLight((unsigned char)type, pos, dir, radius, r, g, b, 0, false, entity);
}

void Vehicle::RenderLights(LightGroupList& groups)
{
    if (!veh->m_matrix) return;

    const CVector toVehicle = veh->m_matrix->pos - TheCamera.GetPosition();
    if (std::sqrt(toVehicle.x * toVehicle.x + toVehicle.y * toVehicle.y + toVehicle.z * toVehicle.z)
        > (float)g_Settings.pointLightMaxDistance) return;

    const GlobalOptim& global = g_Settings.globalReflection;
    const float globalMult = global.enabled ? global.intensity : 1.0f;

    auto pickedByGlobal = [&](int i, int n) {
        if (!global.enabled) return true;
        const int k = global.mode == 0 ? Clamp(n / 2, 1, 3) : global.edgePair;
        return k <= 0 || i == k - 1 || i == n - k;
    };

    const CVector forward(veh->m_matrix->up.x, veh->m_matrix->up.y, 0.0f);
    const CVector right(forward.y, -forward.x, 0.0f);

    // otimizacao: por veiculo e por direcao, so os grupos com mais LEDs emitem reflexo
    std::map<int, std::vector<LightGroup*>> lanes;
    std::set<std::pair<LightGroup*, int>> allowed;
    auto laneOf = [](int code, float x) {
        if (code == 0) return 0;               // frente
        if (code == 2) return 1;               // tras
        if (code == 3) return x < 0 ? 2 : 3;   // lados
        return 4;                              // omni
    };
    auto codesOf = [&](const LightGroup& g, const Point& p) {
        const eSirenDirection dir = p.direction != eSirenDirection::BOTH ? p.direction : g.direction;
        const int base = dir == eSirenDirection::FRONT ? 0 : dir == eSirenDirection::BACK ? 2
            : dir == eSirenDirection::SIDES ? 3 : -1;
        auto resolve = [base](int d) {   // 1=frente 2=tras 3=lados 4=F+L 5=T+L
            switch (d) { case 1: return 0; case 2: return 2; case 3: return 3; case 4: return 10; case 5: return 11; }
            return base;
        };
        std::vector<int> codes;
        auto add = [&](int code) {
            if (code == 10) { codes.push_back(0); codes.push_back(3); }
            else if (code == 11) { codes.push_back(2); codes.push_back(3); }
            else codes.push_back(code);
        };
        add(resolve(g.reflDir1));
        if (g.reflDir2 > 0) add(g.reflDir2 == 1 ? base : resolve(g.reflDir2 - 1));
        return codes;
    };

    if (g_Settings.optimizeReflection)
    {
        for (auto& g : groups)
        {
            if (!g->realisticReflection || g->points.empty()) continue;
            const GroupState& s = states[g.get()];
            bool lit = false;
            for (const auto& f : s.leds) lit = lit || f.intensity > 0.0f;
            const bool candidate = g_Settings.optimizeReflectionHeavy ? (s.lightsOn || g->alwaysEnabled) : lit;
            if (!candidate) continue;
            for (int code : codesOf(*g, *g->points[0]))
                lanes[laneOf(code, PointLocal(*g, 0).x)].push_back(g.get());
        }
        for (auto& pair : lanes)
        {
            auto& list = pair.second;
            // mais LEDs primeiro; no empate, o grupo mais novo
            std::reverse(list.begin(), list.end());
            std::stable_sort(list.begin(), list.end(),
                [](LightGroup* a, LightGroup* b) { return a->points.size() > b->points.size(); });
            const int top = Clamp(g_Settings.optimizeReflectionMax, 1, 4);
            for (int i = 0; i < (int)list.size() && i < top; i++) allowed.insert({ list[i], pair.first });
        }
    }

    for (auto& g : groups)
    {
        const GroupState& s = states[g.get()];
        const int n = (int)s.leds.size();

        for (int i = 0; i < n; i++)
        {
            const LedFrame& f = s.leds[i];
            if (f.intensity <= 0.0f) continue;
            const Point& point = *g->points[i];
            const CVector world = ToWorld(veh, f.local);
            const float r = f.corona.r / 255.0f, gg = f.corona.g / 255.0f, b = f.corona.b / 255.0f;

            if (g->renderPointLight && !g->realisticReflection)
            {
                const float k = g->pointLightIntensity * f.intensity * globalMult;
                if (k > 0.0f && pickedByGlobal(i, n))
                    Light(0, world, CVector(0, 0, 0), g->pointLightDistance, r * k, gg * k, b * k, nullptr);
            }

            if (g->illuminateOwn)
            {
                float t = g->illuminateOwnIntensity;
                if (t > 1.0f) t /= 100.0f;
                t = Clamp(t, 0.0f, 1.0f) * globalMult * f.intensity;
                if (t > 0.0f) Light(0, world, CVector(0, 0, 0), 8.0f, r * t, gg * t, b * t, veh);
            }

            if (!g->realisticReflection || !pickedByGlobal(i, n)) continue;

            const float intensity = Clamp(g->reflIntensity, 0.0f, 5.0f) * globalMult * f.intensity;
            if (intensity <= 0.0f) continue;
            const float distance = Clamp(g->reflDistance, 1.0f, 200.0f);
            const float minDistance = Clamp(g->reflMinDistance * 0.01f, 0.1f, 6.0f);
            const float sx = Clamp(g->reflScaleX, 0.1f, 5.0f), sy = Clamp(g->reflScaleY, 0.1f, 5.0f);
            const float sideSign = f.local.x < 0 ? -1.0f : 1.0f;

            const CVector origin = ToWorld(veh, CVector(f.local.x + g->reflOffset.x,
                f.local.y + g->reflOffset.y, f.local.z + g->reflOffset.z));

            for (int code : codesOf(*g, point))
            {
                if (g_Settings.optimizeReflection && !allowed.count({ g.get(), laneOf(code, f.local.x) })) continue;

                if (code < 0)   // todas as direcoes
                {
                    CVector pos = origin;
                    pos.z += minDistance;
                    Light(0, pos, CVector(0, 0, 0), distance * (sx + sy) / 2.0f,
                        r * intensity, gg * intensity, b * intensity, nullptr);
                    continue;
                }

                CVector dir = code == 0 ? forward : code == 2 ? forward * -1.0f : right * sideSign;
                const int m = sx > 1.01f ? std::min(2, (int)std::ceil((sx - 1.0f) * 0.5f)) : 0;
                const int count = 2 * m + 1;
                const float halfAngle = std::min(60.0f, (sx - 1.0f) * 10.0f) * PI_F / 180.0f;
                const float k = intensity / std::sqrt((float)count);

                for (int ray = -m; ray <= m; ray++)
                {
                    const float a = m ? halfAngle * ray / m : 0.0f;
                    const CVector d(dir.x * std::cos(a) - dir.y * std::sin(a),
                                    dir.x * std::sin(a) + dir.y * std::cos(a), 0.0f);
                    const CVector pos(origin.x + d.x * minDistance, origin.y + d.y * minDistance, origin.z);
                    Light(1, pos, d, distance * sy, r * k, gg * k, b * k, nullptr);
                }
            }
        }
    }
}

// ------------------------------------------------------------------ atualizacao

void Vehicle::Update(int dt, FrameBudget& budget)
{
    followers.clear();
    if (model != veh->m_nModelIndex || clump != veh->m_pRwClump)
    {
        const bool lights = lightsRequested;
        ResetModelCache();
        for (RpAtomic* atomic : ledAtomics) ledDraws.erase(atomic);
        ledAtomics.clear();
        model = veh->m_nModelIndex;
        clump = veh->m_pRwClump;
        lightsRequested = lights;
        VehicleDummy::GetFrames(veh, frames);
    }
    if (!veh->m_pRwClump) return;

    const bool hasLights = HasLights();

    const SirenGroup* sirenGroup = AudioLibrary::ForModel(model, hasLights);
    audio.Setup(sirenGroup);

    // NPC nasce com o giroflex ligado, conforme a chance escolhida
    if (!npcRolled)
    {
        npcRolled = true;
        if (hasLights && !IsPlayerVehicle() && veh->m_pDriver && g_Settings.npcAutoChance > 0
            && std::rand() % 100 < g_Settings.npcAutoChance)
            SetLights(true);
    }

    if (!hasLights)
    {
        if (!states.empty()) states.clear();
        atomicColors.clear();
        if (PersistentLeds()) SyncPersistentLeds();
        if (audio.Available()) UpdateSirenState(dt);
        return;
    }

    auto& groups = LightGroups::Get(model);
    SyncStates(groups);
    UpdateSirenState(dt);
    UpdatePullFlash(dt);

    shadowAngle = std::fmod(shadowAngle + dt * 0.5f, 360.0f);
    UpdateRotators(groups, dt);

    // veiculos muito distantes: nao ha o que desenhar
    const CVector d = veh->GetPosition() - TheCamera.GetPosition();
    if (d.x * d.x + d.y * d.y + d.z * d.z > 300.0f * 300.0f)
    {
        atomicColors.clear();
        if (PersistentLeds()) SyncPersistentLeds();
        return;
    }

    for (auto& g : groups) UpdateGroup(*g, states[g.get()], dt);

    UpdateAtomicColors(groups);
    if (PersistentLeds()) SyncPersistentLeds();
    //LogDummy("logica");
    RenderCoronas(groups, dt);
    RenderShadows(groups, dt, budget);
    RenderLights(groups);
}
