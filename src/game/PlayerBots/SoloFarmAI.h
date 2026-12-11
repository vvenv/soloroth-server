#ifndef MANGOS_SOLOFARMAI_H
#define MANGOS_SOLOFARMAI_H

#include "PartyBotAI.h"

#include <memory>

// Soloroth: the player's own character. Grind, gather and the combined mode
// take a fight or a node within the yards given, and when that ground is
// empty they run on to the next camp. Fish stays on the water where it
// started. Fight mode never picks a destination: the player walks, and a
// spline is only the chase. The server drives the body with splines, as it
// does for Charge or fear; the class rotations are the party bots'.

enum SoloFarmMode : uint8
{
    SOLO_FARM_GRIND,
    SOLO_FARM_FISH,
    SOLO_FARM_GATHER,
    SOLO_FARM_ALL,
    SOLO_FARM_FIGHT,
};

enum SoloFarmStop : uint8
{
    SOLO_STOP_COMMAND,
    SOLO_STOP_MOVED,
    SOLO_STOP_DIED,
    SOLO_STOP_BAGS_FULL,
    SOLO_STOP_LEFT_AREA,
    SOLO_STOP_NO_SKILL,
    SOLO_STOP_NO_POLE,
    SOLO_STOP_NO_WATER,
    SOLO_STOP_SILENT,
};

class SoloFarmAI final : public PartyBotAI
{
public:
    SoloFarmAI(Player* pPlayer, SoloFarmMode mode, float radius);
    ~SoloFarmAI() override;

    static SoloFarmAI* Of(Player* pPlayer);
    // False, with the reason sent to the player, when it cannot start.
    static bool Start(Player* pPlayer, SoloFarmMode mode, float radius);
    static void StopFor(Player* pPlayer, SoloFarmStop reason);
    // A movement key the player pressed while the body was theirs.
    static void OnManualMove(Player* pPlayer);
    // Right-drag / Q-E turn: pause AI facing broadcasts so mouse look wins briefly.
    static void OnPlayerFacing(Player* pPlayer);
    // Assist only: clear a leftover server spline so WASD is accepted again.
    static void YieldMotion(Player* pPlayer);
    // Server MovePoint / chase / plant / .go settle: ignore trailing client START_* for a beat.
    void NoteServerMotion();

    void UpdateAI(uint32 const diff) override;
    void Remove() override;
    // Face the pull once with a client-visible turn when combat engages.
    bool AttackStart(Unit* pVictim);

    SoloFarmMode GetMode() const { return m_mode; }
    float GetRadius() const { return m_radius; }
    char const* ModeWire() const;

private:
    void Stop(SoloFarmStop reason);
    void Say(char const* en, char const* zh) const;
    void AssignSoloRole();

    bool RunAwayFromTarget(Unit* pEnemy) override;
    // Alone, the mob turns to face us: circling for its back only drags us past its friends.
    bool ChaseFromBehind(Unit* /*pVictim*/) const override { return false; }
    bool CanOutpaceAttackers() const;
    std::vector<SpellEntry const*> RunnerStopSpells(Unit const* pVictim) const;
    bool StopRunner(Unit* pVictim);
    bool UpdateCombat();
    // Drop a roam / gather Point spline so combat chase is not stacked on top of it.
    // Player MoveChase does not StopMoving (creatures do), so the old leg keeps running.
    void HaltRoam();
    bool Rest();
    void BeginRest();
    void CancelRest();
    bool HealSelf();
    // Equipped wand plus Shoot (5019): OOM keeps shooting instead of running into melee.
    // Prefer PartyBotAI::EnsureWandReady before relying on this during a fight.
    bool HasUsableWand() const;
    // `combat`: an instant potion or stone. Food, drink and bandages are the out-of-combat call.
    bool UseConsumable(uint32 auraType, uint32 effect = 0, bool combat = false);
    bool Conjure();
    bool LootCorpses();
    uint32 FreeBagSlots() const;
    void Blacklist(ObjectGuid guid, uint32 ms);
    bool IsBlacklisted(ObjectGuid guid) const;

    bool DoesGrind() const { return m_mode == SOLO_FARM_GRIND || m_mode == SOLO_FARM_ALL; }
    bool DoesFish() const { return m_mode == SOLO_FARM_FISH || m_mode == SOLO_FARM_ALL; }
    bool DoesGather() const { return m_mode == SOLO_FARM_GATHER || m_mode == SOLO_FARM_ALL; }
    // The player keeps the body between pulls. A movement key must not end the mode.
    bool PlayerSteers() const { return m_mode == SOLO_FARM_FIGHT; }
    // Ground objects that exist for a quest. Off for a character with no quest log.
    bool DoesQuestObjects() const
    {
        return (m_mode == SOLO_FARM_GRIND || m_mode == SOLO_FARM_GATHER || m_mode == SOLO_FARM_ALL) &&
            !me->IsNoQuest();
    }
    bool CanTryToCastSpell(Unit const* pTarget, SpellEntry const* pSpellEntry) const override;
    // Multi-pull, or a 1v1 window to kite / bandage / potion / self-heal.
    bool CanUseCrowdControl(SpellEntry const* pSpellEntry, Unit* pTarget) const override;
    bool NeedsCrowdControlWindow() const;
    // Polymorph, hibernate, shackle, banish, blind, scare beast, fear: breaks when hit.
    bool IsBreakableControl(Unit const* pTarget) const;
    bool HasOurDamageOverTime(Unit const* pTarget) const;
    // A caster or hunter. A bear, cat or melee spec stays in.
    bool WantsDistance() const;
    // The pet (and our swings) on a sheep break it. Keep them on the kill target.
    void HoldPetOffControlled();
    std::vector<SpellEntry const*> LongControlSpells() const;
    // Mage sheep only hits a non-victim add; in 1v1 emergencies CC the kill target instead.
    bool TryEmergencyCrowdControl(Unit* pVictim);
    // One add, not the kill target. Stationary CC first; a fear only if it will not run into more mobs.
    bool TryControlExtra(Unit* pVictim);
    // After a root (Frost Nova, Entangling Roots): blink or disengage, otherwise walk out.
    bool TryEscapeMelee(Unit* pVictim);
    bool TryBlinkAway(Unit* pEnemy);
    // A held chase stops on the near side of a wall, then every cast fails the LOS check.
    bool TryStepForSight(Unit* pVictim);

    // An idle mob that attacks on sight, and how close we may pass the middle of its roam.
    struct Threat
    {
        Creature* pCreature;
        float x, y, z;
        float reach;
    };
    std::vector<Threat> FindThreats() const;
    // Mobs a walk to (x, y, z) wakes: threats along the path, stopping `stopShort` from the end,
    // plus those that assist pTarget once it is hit. NO_PATH when unreachable or too long.
    // `maxLength` 0 uses three times the farm yards. A roam leg passes its own budget.
    uint32 CountAdds(std::vector<Threat> const& threats, float x, float y, float z,
        Creature* pTarget = nullptr, float stopShort = 0.0f, float maxLength = 0.0f) const;
    static uint32 const NO_PATH = 0xFFFFFFFF;
    uint32 AllowedAdds() const;
    // Nearest first, the fewest adds within `allowed`; `fight` counts the target's assisters.
    WorldObject* PickApproach(std::vector<std::pair<float, WorldObject*>>& picks, uint32 allowed,
        float stopShort, bool fight, float maxLength = 0.0f);

    void UpdateFight();
    // Hand the body back once nothing is being fought, so client movement applies again.
    // `force` clears a chase even when a victim is still set (the player just died).
    void ReleaseBody(bool force = false);
    // The mob the player has targeted, when they are standing still within pull range.
    bool TryAssistPull();
    void UpdateGrind();
    // Us, our pet, or a party member and their pet. A mob's victim is one of these when the pull is ours.
    bool IsAlly(Unit const* pUnit) const;
    bool FightingAlly(Creature const* pCreature) const;
    // Nearest hostile already hitting a party member or their pet, inside the camp.
    Unit* SelectAllyAttacker() const;
    Creature* FindTarget();
    // One run toward the next camp, or a long random leg when the ground ahead is empty.
    void Wander();
    // A 5-man. Raid trash stays out: those packs are not a solo farm.
    bool InPartyDungeon() const;
    // Outdoors, one extra mob and only when rested. A dungeon pack is the tunnel.
    uint32 PackLimit() const;
    // The leash is this far from where the leg started. A chase that exceeds it still stops.
    float RoamLeg() const;
    void NoteCamp();
    // Capitals, a city of the other faction, and instance / battleground entrance volumes.
    bool PlaceOk(float x, float y, float z) const;
    // Outdoor areatrigger_teleport / BG queue portals that leave this map for an instance.
    bool NearInstanceEntrance(float x, float y, float z) const;
    WorldObject* FindRoamGoal();
    bool RandomRoamPoint(float& x, float& y, float& z) const;

    void UpdateFishing();
    bool EnsurePole();
    void RestoreWeapons();
    bool FindFishingSpot();
    // Schools / floating debris / wreckage only. Open water is FindFishingSpot's fallback.
    bool FindFishingHoleSpot();
    bool IsFishable(float px, float py, float pz, float fx, float fy) const;
    uint32 ScoreCast(float px, float py, float pz, float o) const;
    void Reel(GameObject* pBobber);

    bool UpdateGather();
    bool UpdateQuestObjects();
    bool TakeOpenLoot();
    Creature* FindSkinnable();
    GameObject* FindGatherNode();
    GameObject* FindQuestObject();
    bool IsQuestInteractGo(GameObject const* pGo) const;
    bool CanOpenQuestChest(GameObject const* pGo) const;
    uint32 GatherLockType(GameObject const* pGo) const;
    bool HasTool(uint32 itemId) const;

    SoloFarmMode m_mode;
    float m_radius;
    uint32 m_now = 0;
    uint32 m_nextTick = 0;
    uint32 m_level = 0;
    bool m_stopped = false;
    bool m_resting = false;
    // Heap-allocated liveness flag. Stop()/Remove() delete this object, so a caller
    // that may have triggered a self-delete checks a *copy* of this shared_ptr, which
    // survives the delete, instead of touching any member of the freed object.
    std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);
    // WorldTimer ms: client START_* after a finished server leg must not end the farm.
    uint32 m_ignoreManualUntil = 0;
    std::map<ObjectGuid, uint32> m_blacklist;

    // Grinding.
    ObjectGuid m_pullGuid;
    uint32 m_pullStart = 0;
    uint32 m_nextSearch = 0;
    uint32 m_idleUntil = 0;
    bool m_wandering = false;
    bool m_seekingSight = false;
    // Forward legs left before the next one picks a fully random direction.
    uint32 m_wanderSteps = 0;

    // Fishing.
    uint32 m_fishingSpell = 0;
    float m_castMin = 0.0f;
    float m_castMax = 0.0f;
    ObjectGuid m_mainHand;
    ObjectGuid m_offHand;
    bool m_poleSwapped = false;
    bool m_hasSpot = false;
    float m_spotX = 0.0f;
    float m_spotY = 0.0f;
    float m_spotZ = 0.0f;
    float m_spotO = 0.0f;
    ObjectGuid m_spotHole;
    uint32 m_moveTries = 0;
    uint32 m_castFails = 0;
    uint32 m_casts = 0;
    uint32 m_reelAt = 0;
    bool m_castPending = false;
    std::vector<std::pair<float, float>> m_badSpots;

    // Gathering (herb / mine / skin).
    uint32 m_herbSpell = 0;
    uint32 m_mineSpell = 0;
    uint32 m_skinSpell = 0;
    ObjectGuid m_gatherGuid;
    uint32 m_gatherSpell = 0;
    uint32 m_gatherFails = 0;

    // Quest goobers / chests (walk up and Use / SoloLootGameObject).
    ObjectGuid m_questGuid;
    uint32 m_questFails = 0;
};

#endif
