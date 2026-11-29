#ifdef SERVER

//! Lifetime-scaled damage math for the zombie_hardness_by_lifetime feature. Pure logic over the
//! feature's config data (the config stays a plain DTO).
class BrutalInfected_HardnessByLifetime
{
  //! Ramp progress 0..1 for the given alive time (seconds).
  static float Progress(BrutalInfected_HardnessByLifetimeConfig cfg, float aliveSeconds)
  {
    if (cfg.ramp_window_seconds <= 0)
      return 1.0;

    return Math.Clamp(aliveSeconds / cfg.ramp_window_seconds, 0.0, 1.0);
  }

  //! Player->infected damage multiplier for the given alive time.
  static float DealtMult(BrutalInfected_HardnessByLifetimeConfig cfg, float aliveSeconds)
  {
    return Math.Lerp(cfg.damage_dealt_at_spawn, cfg.damage_dealt_at_peak, Progress(cfg, aliveSeconds));
  }

  //! Infected->player damage multiplier for the given alive time.
  static float TakenMult(BrutalInfected_HardnessByLifetimeConfig cfg, float aliveSeconds)
  {
    return Math.Lerp(cfg.damage_taken_at_spawn, cfg.damage_taken_at_peak, Progress(cfg, aliveSeconds));
  }
}

#endif
