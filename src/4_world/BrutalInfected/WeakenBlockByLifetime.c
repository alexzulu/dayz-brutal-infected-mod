#ifdef SERVER

//! Lifetime-scaled shock and health that get through a block for the weaken_block feature. Pure logic over
//! the feature's config data (the config stays a plain DTO).
class BrutalInfected_WeakenBlockByLifetime
{
  //! Ramp progress 0..1 for the given alive time (seconds).
  static float Progress(BrutalInfected_WeakenBlockConfig cfg, float aliveSeconds)
  {
    if (cfg.ramp_window_seconds <= 0)
      return 1.0;

    return Math.Clamp(aliveSeconds / cfg.ramp_window_seconds, 0.0, 1.0);
  }

  //! Shock through the block per blocked hit (shock_at_spawn at spawn, shock_at_peak at ramp end).
  static float Shock(BrutalInfected_WeakenBlockConfig cfg, float aliveSeconds)
  {
    return Math.Lerp(cfg.shock_at_spawn, cfg.shock_at_peak, Progress(cfg, aliveSeconds));
  }

  //! Health through the block per blocked hit (hp_at_spawn at spawn, hp_at_peak at ramp end).
  static float Hp(BrutalInfected_WeakenBlockConfig cfg, float aliveSeconds)
  {
    return Math.Lerp(cfg.hp_at_spawn, cfg.hp_at_peak, Progress(cfg, aliveSeconds));
  }
}

#endif
