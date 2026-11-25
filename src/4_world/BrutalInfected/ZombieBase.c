#ifdef SERVER

//! BrutalInfected damage hooks on the infected.
modded class ZombieBase
{
  //! After-hit event - apply lifetime-scaled reduction of the damage the player dealt.
  override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
  {
    super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

    BrutalInfected_ApplyHardnessDealt(damageResult, source, dmgZone);
  }

  //! Reduce damage the player deals to this infected the longer the attacking player has been alive,
  //! by healing back the reduced portion. Applies to all zones (incl. head). Skips non-player sources
  //! and fatal hits.
  protected void BrutalInfected_ApplyHardnessDealt(TotalDamageResult damageResult, EntityAI source, string dmgZone)
  {
    BrutalInfected_HardnessByLifetimeConfig cfg = BrutalInfected_Config.Get().features.zombie_hardness_by_lifetime;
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
