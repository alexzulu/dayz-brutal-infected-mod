#ifdef SERVER

//! BrutalInfected damage hooks on the player.
modded class PlayerBase
{
  //! After-hit event - apply lifetime-scaled on-hit effects for infected hits.
  override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
  {
    super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

    BrutalInfected_ApplyWeakenBlock(source);
    BrutalInfected_ApplyHardnessTaken(damageResult, source, dmgZone);
    BrutalInfected_ApplyStaminaDrainOnHit(source);
  }

  //! weaken_block: a facing block fully protects in vanilla; let SHOCK (mainly) and a little HEALTH through per
  //! blocked hit, so the block is no longer absolute - a cornered blocking player passes out (shock) a bit
  //! before they would die (hp). Applied directly (DecreaseHealth) and leaves the rest of the blocked hit
  //! vanilla (equipment wear / no cut). The in-block + facing test is exactly vanilla's "block nullifies"
  //! condition (ZombieBase), so a non-facing hit (already full damage) is left alone.
  protected void BrutalInfected_ApplyWeakenBlock(EntityAI source)
  {
    BrutalInfected_WeakenBlockConfig cfg = BrutalInfected_Config.Get().weaken_block;
    if (!cfg || !cfg.enabled)
      return;

    if (!IsAlive())
      return;

    if (!source || !source.IsInherited(DayZInfected))
      return;

    if (!GetMeleeFightLogic() || !GetMeleeFightLogic().IsInBlock())
      return;

    float angle = Math.RAD2DEG * Math.AbsFloat(Math3D.AngleFromPosition(GetPosition(), MiscGameplayFunctions.GetHeadingVector(this), source.GetPosition()));
    if (angle > GameConstants.AI_MAX_BLOCKABLE_ANGLE)
      return;

    float aliveSeconds = StatGet(AnalyticsManagerServer.STAT_PLAYTIME);
    float shock = BrutalInfected_WeakenBlockByLifetime.Shock(cfg, aliveSeconds);
    float hp    = BrutalInfected_WeakenBlockByLifetime.Hp(cfg, aliveSeconds);

    if (shock > 0)
      DecreaseHealth("", "Shock", shock);
    if (hp > 0)
      DecreaseHealth("", "Health", hp);
  }

  //! Drain a flat % of max stamina on each infected hit. Skipped while epinephrine (adrenaline) is active
  //! so its stamina boost isn't broken. SetStamina clamps to [0,max] and syncs to the client.
  protected void BrutalInfected_ApplyStaminaDrainOnHit(EntityAI source)
  {
    BrutalInfected_StaminaDrainOnHitConfig cfg = BrutalInfected_Config.Get().stamina_drain_on_hit;
    if (!cfg || !cfg.enabled || cfg.drain_percent <= 0)
      return;

    if (!IsAlive())
      return;

    if (!source || !source.IsInherited(DayZInfected))
      return;

    if (GetModifiersManager() && GetModifiersManager().IsModifierActive(eModifiers.MDF_EPINEPHRINE))
      return;

    StaminaHandler sh = GetStaminaHandler();
    if (!sh)
      return;

    float amount = sh.GetStaminaMax() * (cfg.drain_percent / 100.0);
    sh.SetStamina(sh.GetStamina() - amount);
  }

  //! Apply the extra (above-vanilla) share of an infected hit's Health and Shock damage, per the
  //! lifetime ramp. Only infected sources are scaled.
  protected void BrutalInfected_ApplyHardnessTaken(TotalDamageResult damageResult, EntityAI source, string dmgZone)
  {
    BrutalInfected_HardnessByLifetimeConfig cfg = BrutalInfected_Config.Get().zombie_hardness_by_lifetime;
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
