#ifdef SERVER

//! BrutalInfected damage hooks on the player.
modded class PlayerBase
{
  //! After-hit event - scale up damage taken from infected the longer this character has been alive.
  override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
  {
    super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

    BrutalInfected_ApplyHardnessTaken(damageResult, source, dmgZone);
  }

  //! Apply the extra (above-vanilla) share of an infected hit's Health and Shock damage, per the
  //! lifetime ramp. Only infected sources are scaled.
  protected void BrutalInfected_ApplyHardnessTaken(TotalDamageResult damageResult, EntityAI source, string dmgZone)
  {
    BrutalInfected_HardnessByLifetimeConfig cfg = BrutalInfected_Config.Get().features.zombie_hardness_by_lifetime;
    if (!cfg || !cfg.enabled)
      return;

    if (!IsAlive())
      return;

    if (!source || !source.IsInherited(DayZInfected))
      return;

    float aliveSeconds = StatGet(AnalyticsManagerServer.STAT_PLAYTIME);
    float mult = BrutalInfected_HardnessByLifetime.TakenMult(cfg, aliveSeconds);
    if (mult <= 1.0)
      return;

    float rawHealth = damageResult.GetDamage(dmgZone, "Health");
    float rawShock  = damageResult.GetDamage(dmgZone, "Shock");
    float extraHealth = rawHealth * (mult - 1.0);
    float extraShock  = rawShock  * (mult - 1.0);

    if (extraHealth > 0)
      DecreaseHealth("", "Health", extraHealth);
    if (extraShock > 0)
      DecreaseHealth("", "Shock", extraShock);
  }
}

#endif
