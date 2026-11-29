#ifdef SERVER

//! BrutalInfected damage hooks on the infected.
modded class ZombieBase
{
  //! can_open_doors: how far ahead (m) to look for a blocking door, and how often to check (s).
  protected const float BRUTALINFECTED_DOOR_REACH = 2.5;
  protected const float BRUTALINFECTED_DOOR_CHECK_PERIOD = 1.0;
  //! Accumulates frame time; the door check runs once per BRUTALINFECTED_DOOR_CHECK_PERIOD.
  protected float m_BrutalInfected_DoorCheckTimer;

  //! After-hit event - apply lifetime-scaled reduction of the damage the player dealt.
  override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
  {
    super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

    BrutalInfected_ApplyHardnessDealt(damageResult, source, dmgZone);
  }

  //! Per-frame mod seam (returns false so vanilla command handling proceeds). Drives the throttled
  //! door-opening check for can_open_doors.
  override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
  {
    bool ret = super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);

    m_BrutalInfected_DoorCheckTimer += pDt;
    if (m_BrutalInfected_DoorCheckTimer >= BRUTALINFECTED_DOOR_CHECK_PERIOD)
    {
      m_BrutalInfected_DoorCheckTimer = 0;
      BrutalInfected_TryOpenBlockingDoor();
    }

    return ret;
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
