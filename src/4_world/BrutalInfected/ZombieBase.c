#ifdef SERVER

//! BrutalInfected damage hooks on the infected.
modded class ZombieBase
{
  //! can_open_doors: how far ahead (m) to look for a blocking door, and how often to check (s).
  protected const float BRUTALINFECTED_DOOR_REACH = 2.5;
  protected const float BRUTALINFECTED_DOOR_CHECK_PERIOD = 1.0;
  //! high_attack: distance fed to the vanilla attack picker, kept just under the up-attack range (1.7m) so
  //! an attack is always chosen regardless of the real (larger) gap to a player in the middle of a roof.
  protected const float BRUTALINFECTED_HIGH_ATTACK_DIST = 1.6;
  //! Accumulates frame time; the door check runs once per BRUTALINFECTED_DOOR_CHECK_PERIOD.
  protected float m_BrutalInfected_DoorCheckTimer;
  //! high_attack: a forced attack is in flight; its hit frame still owes damage to the elevated target.
  protected bool m_BrutalInfected_HighAttackPending;
  protected PlayerBase m_BrutalInfected_HighAttackTarget;
  protected string m_BrutalInfected_HighAttackAmmo;
  //! damage_vehicle_parts: part damage already paid out for the current attack swing (one per swing).
  protected bool m_BrutalInfected_VehicleHitApplied;

  //! After-hit event - apply lifetime-scaled reduction of the damage the player dealt.
  override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
  {
    super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

    BrutalInfected_ApplyHardnessDealt(damageResult, source, dmgZone);
  }

  //! Per-frame mod seam (returns false so vanilla command handling proceeds). Drives the throttled
  //! can_open_doors and high_attack checks.
  override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
  {
    bool ret = super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);

    m_BrutalInfected_DoorCheckTimer += pDt;
    if (m_BrutalInfected_DoorCheckTimer >= BRUTALINFECTED_DOOR_CHECK_PERIOD)
    {
      m_BrutalInfected_DoorCheckTimer = 0;
      BrutalInfected_TryOpenBlockingDoor();
    }

    BrutalInfected_HandleHighAttack(pCurrentCommandID);
    BrutalInfected_HandleVehicleAttack(pCurrentCommandID);

    return ret;
  }

  //! damage_vehicle_parts: vanilla deals no melee damage to a vehicle (NONALIGNABLE target), so apply part damage
  //! on the attack hit frame when the target is a Transport. AI untouched - we only read its command/target.
  protected void BrutalInfected_HandleVehicleAttack(int pCurrentCommandID)
  {
    BrutalInfected_DamageVehiclePartsConfig cfg = BrutalInfected_Config.Get().damage_vehicle_parts;
    if (!cfg || !cfg.enabled)
      return;

    // One hit per swing; reset when not mid-attack.
    if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_ATTACK)
    {
      m_BrutalInfected_VehicleHitApplied = false;
      return;
    }

    if (m_BrutalInfected_VehicleHitApplied)
      return;

    // Resolve + type-check the target BEFORE reading WasHit(): it is one-shot (cleared on read); reading it on a
    // player attack would steal the hit from vanilla's CommandHandler and suppress the infected's damage to the player.
    DayZInfectedInputController ic = GetInputController();
    if (!ic)
      return;

    EntityAI vehicle = EntityAI.Cast(ic.GetTargetEntity());
    if (!vehicle || !vehicle.IsInherited(Transport))
      return;

    DayZInfectedCommandAttack attackCommand = GetCommand_Attack();
    if (!attackCommand || !attackCommand.WasHit())
      return;

    m_BrutalInfected_VehicleHitApplied = true;

    BrutalInfected_VehicleParts.ApplyInfectedHit(vehicle, cfg);
  }

  //! high_attack: a player perched on a low obstacle (car/container/ledge) just out of melee reach is no longer
  //! safe. When this chasing infected is right below a visible, elevated player, force its STANDARD vanilla
  //! attack toward the player (ignoring the height) so the normal attack animation plays; the attack's hit
  //! frame (WasHit) then lands vanilla melee damage - the engine's own damage is distance-gated and misses an
  //! elevated target, so we apply it ourselves. No climbing physics / custom command (server-only safe).
  //! Crawlers and line-of-sight are gated per the PvZmoD anti-cheese; only targets old enough are reached.
  protected void BrutalInfected_HandleHighAttack(int pCurrentCommandID)
  {
    BrutalInfected_HighAttackConfig cfg = BrutalInfected_Config.Get().high_attack;
    if (!cfg || !cfg.enabled)
      return;

    // A forced attack is running: pay out its hit, or drop it if the attack ended/was interrupted.
    if (m_BrutalInfected_HighAttackPending)
    {
      if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_ATTACK)
      {
        m_BrutalInfected_HighAttackPending = false;
      }
      else
      {
        DayZInfectedCommandAttack attackCommand = GetCommand_Attack();
        if (attackCommand && attackCommand.WasHit())
        {
          if (m_BrutalInfected_HighAttackTarget && m_BrutalInfected_HighAttackTarget.IsAlive())
          {
            DamageSystem.CloseCombatDamageName(this, m_BrutalInfected_HighAttackTarget, m_BrutalInfected_HighAttackTarget.GetHitComponentForAI(), m_BrutalInfected_HighAttackAmmo, m_BrutalInfected_HighAttackTarget.GetPosition());
          }
          m_BrutalInfected_HighAttackPending = false;
        }
      }

      return;
    }

    // Only start a new forced attack from the move state, so the attack animation paces the cadence.
    if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_MOVE)
      return;

    if (IsCrawling())
      return;

    DayZInfectedInputController ic = GetInputController();
    if (!ic)
      return;

    int mindState = ic.GetMindState();
    if (mindState != DayZInfectedConstants.MINDSTATE_CHASE && mindState != DayZInfectedConstants.MINDSTATE_FIGHT)
      return;

    PlayerBase target = PlayerBase.Cast(ic.GetTargetEntity());
    if (!target || !target.IsAlive() || target.IsInVehicle())
      return;

    // Fresh spawns can still escape onto a low obstacle; only players alive long enough are reached.
    if (target.StatGet(AnalyticsManagerServer.STAT_PLAYTIME) < cfg.min_lifetime_seconds)
      return;

    vector zpos = GetPosition();
    vector ppos = target.GetPosition();
    float dy = ppos[1] - zpos[1];
    if (dy < cfg.min_height || dy > cfg.max_height)
      return;

    float horizDist = vector.Distance(Vector(zpos[0], 0, zpos[2]), Vector(ppos[0], 0, ppos[2]));
    if (horizDist > cfg.reach)
      return;

    if (!BrutalInfected_CanSeeElevatedPlayer(zpos, ppos, target))
      return;

    DayZInfectedType infectedType = GetDayZInfectedType();
    if (!infectedType)
      return;

    // Pick the standard attack as if the player were at the up-attack range (height and the real, possibly
    // larger, horizontal gap both ignored). GetAttackPitch reports "up" for an elevated target, selecting the
    // vanilla reach-up swing.
    DayZInfectedAttackType attackType = infectedType.ChooseAttack(DayZInfectedAttackGroupType.FIGHT, BRUTALINFECTED_HIGH_ATTACK_DIST, GetAttackPitch(target));
    if (!attackType)
      return;

    StartCommand_Attack(target, attackType.m_Type, attackType.m_Subtype);
    m_BrutalInfected_HighAttackTarget = target;
    m_BrutalInfected_HighAttackAmmo = attackType.m_AmmoType;
    m_BrutalInfected_HighAttackPending = true;
  }

  //! Line-of-sight for high_attack: the hit is only allowed if the ray from the infected's chest to the
  //! player's chest hits the PLAYER first (not a wall/floor/door) - the PvZmoD "hit only if you can see them"
  //! lesson. For a low obstacle (car/container) the ray clears the obstacle and still reaches the player; a
  //! wall or ceiling between (e.g. a player up the stairs behind a shut door) blocks it, so no through-wall hit.
  protected bool BrutalInfected_CanSeeElevatedPlayer(vector zpos, vector ppos, PlayerBase target)
  {
    vector from = zpos + Vector(0, 1.2, 0);
    vector to = ppos + Vector(0, 1.0, 0);

    set<Object> hitObjects = new set<Object>();
    vector contactPos, contactDir;
    int contactComponent;
    if (!DayZPhysics.RaycastRV(from, to, contactPos, contactDir, contactComponent, hitObjects, null, this, false, false, ObjIntersectFire) || hitObjects.Count() == 0)
      return false;

    return hitObjects[0] == target;
  }

  //! Open a closed, unlocked door of the building in front of this non-calm infected, so a player can't hide
  //! behind a shut door. A short raycast (toward the player target, else along facing) finds the building on
  //! the infected's path; the door is the nearest openable one on that building within reach (robust for
  //! multi-door buildings where the ray clips a wall, not the door leaf). Locked doors fail CanDoorBeOpened;
  //! player-built gates are not Building so the raycast never yields them.
  protected void BrutalInfected_TryOpenBlockingDoor()
  {
    BrutalInfected_CanOpenDoorsConfig cfg = BrutalInfected_Config.Get().can_open_doors;
    if (!cfg || !cfg.enabled)
      return;

    DayZInfectedInputController ic = GetInputController();
    if (!ic)
      return;

    // Open blocking doors in any non-calm state. Aim at the player target when there is one, otherwise
    // along the infected's facing so a door on its path still gets opened.
    int mindState = ic.GetMindState();
    if (mindState == DayZInfectedConstants.MINDSTATE_CALM)
      return;

    vector from = GetPosition() + Vector(0, 1.2, 0);
    vector dir;
    PlayerBase target = PlayerBase.Cast(ic.GetTargetEntity());
    if (target && target.IsAlive())
      dir = vector.Direction(from, target.GetPosition() + Vector(0, 1.2, 0));
    else
      dir = GetDirection();
    dir[1] = 0;
    dir = dir.Normalized();
    vector to = from + dir * BRUTALINFECTED_DOOR_REACH;

    set<Object> hitObjects = new set<Object>();
    vector contactPos, contactDir;
    int contactComponent;
    if (!DayZPhysics.RaycastRV(from, to, contactPos, contactDir, contactComponent, hitObjects, null, this, false, false, ObjIntersectView) || hitObjects.Count() == 0)
      return;

    Building building = Building.Cast(hitObjects[0]);
    if (!building)
      return;

    // Skip vehicle/other wrecks: they are Building statics whose "doors" (e.g. a car hood) are not a hiding
    // spot and look wrong being opened.
    string buildingType = building.GetType();
    buildingType.ToLower();
    if (buildingType.Contains("wreck"))
      return;

    int doorIndex = BrutalInfected_FindOpenableDoor(building);
    if (doorIndex == -1)
      return;

    if (Math.RandomFloat(0, 100) >= cfg.chance)
      return;

    building.OpenDoor(doorIndex);
  }

  //! Nearest closed, unlocked door of the building within reach of this infected, or -1. Uses the door sound
  //! position as the door's world position (close enough for a proximity test). CanDoorBeOpened(i, true)
  //! rejects already-open and locked (engine lock or attached code/combination lock) doors.
  protected int BrutalInfected_FindOpenableDoor(Building building)
  {
    int best = -1;
    float bestDistSq = BRUTALINFECTED_DOOR_REACH * BRUTALINFECTED_DOOR_REACH;
    vector pos = GetPosition();
    int count = building.GetDoorCount();
    for (int i = 0; i < count; i++)
    {
      float distSq = vector.DistanceSq(pos, building.GetDoorSoundPos(i));
      if (distSq < bestDistSq && building.CanDoorBeOpened(i, true))
      {
        bestDistSq = distSq;
        best = i;
      }
    }

    return best;
  }

  //! Reduce damage the player deals to this infected the longer the attacking player has been alive,
  //! by healing back the reduced portion. Applies to all zones (incl. head). Skips non-player sources.
  //! EEHitBy runs AFTER the engine applied the hit, so a blow that already killed the infected reports
  //! IsAlive()==false here and is left lethal BY DESIGN: critical/one-shot hits (e.g. headshots) stay
  //! lethal; the ramp only extends survival against non-lethal hits.
  protected void BrutalInfected_ApplyHardnessDealt(TotalDamageResult damageResult, EntityAI source, string dmgZone)
  {
    BrutalInfected_HardnessByLifetimeConfig cfg = BrutalInfected_Config.Get().zombie_hardness_by_lifetime;
    if (!cfg || !cfg.enabled)
      return;

    if (!IsAlive())
      return;

    PlayerBase attacker = BrutalInfected_ResolvePlayer(source);
    if (!attacker)
      return;

    float healthDmg = damageResult.GetDamage(dmgZone, "Health");
    if (healthDmg <= 0)
      return;

    float aliveSeconds = attacker.StatGet(AnalyticsManagerServer.STAT_PLAYTIME);
    float mult = BrutalInfected_HardnessByLifetime.DealtMult(cfg, aliveSeconds);
    float healBack = healthDmg * (1.0 - mult);
    if (healBack <= 0)
      return;

    AddHealth("", "Health", healBack);
  }

  //! Resolve the player behind a damage source (direct melee = the player, ranged = the weapon's owner).
  protected PlayerBase BrutalInfected_ResolvePlayer(EntityAI source)
  {
    if (!source)
      return null;

    PlayerBase p = PlayerBase.Cast(source.GetHierarchyRootPlayer());
    if (!p)
      p = PlayerBase.Cast(source);

    return p;
  }
}

#endif
