#ifdef SERVER

//! Lifetime-scaled vision-range multiplier for the increase_detection_radius feature. Pure logic over the
//! feature's config data (the config stays a plain DTO).
class BrutalInfected_DetectionByLifetime
{
  //! Ramp progress 0..1 for the given alive time (seconds).
  static float Progress(BrutalInfected_DetectionRadiusConfig cfg, float aliveSeconds)
  {
    if (cfg.ramp_window_seconds <= 0)
      return 1.0;

    return Math.Clamp(aliveSeconds / cfg.ramp_window_seconds, 0.0, 1.0);
  }

  //! Vision-range multiplier for the given alive time (vision_mult_at_spawn at spawn, vision_mult_at_peak at ramp end).
  static float Coefficient(BrutalInfected_DetectionRadiusConfig cfg, float aliveSeconds)
  {
    return Math.Lerp(cfg.vision_mult_at_spawn, cfg.vision_mult_at_peak, Progress(cfg, aliveSeconds));
  }
}

#endif
