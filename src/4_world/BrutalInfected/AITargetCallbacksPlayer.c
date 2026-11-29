#ifdef SERVER

//! Scale how far infected can see the player. The engine queries GetMaxVisionRangeModifier per-player
//! when evaluating vision; multiplying it widens the effective detection range. Only infected applicants
//! are affected (animals keep vanilla vision). The multiplier is lifetime-scaled: vision_mult_at_spawn at
//! spawn, ramping to vision_mult_at_peak over the character's alive time.
modded class AITargetCallbacksPlayer
{
  override float GetMaxVisionRangeModifier(EntityAI pApplicant)
  {
    float baseMod = super.GetMaxVisionRangeModifier(pApplicant);

    BrutalInfected_DetectionRadiusConfig cfg = BrutalInfected_Config.Get().increase_detection_radius;
    if (!cfg || !cfg.enabled)
      return baseMod;

    if (!pApplicant || !pApplicant.IsInherited(DayZInfected) || !m_Player)
      return baseMod;

    float aliveSeconds = m_Player.StatGet(AnalyticsManagerServer.STAT_PLAYTIME);
    return baseMod * BrutalInfected_DetectionByLifetime.Coefficient(cfg, aliveSeconds);
  }
}

#endif
