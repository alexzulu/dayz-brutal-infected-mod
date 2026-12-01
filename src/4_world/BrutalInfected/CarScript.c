#ifdef SERVER

//! damage_vehicle_parts hit feedback: expose the vanilla light-crash sound. SynchCrashLightSound (protected on
//! Transport) fires a bool-signal netsync -> unmodded client plays "offroad_hit_light_SoundSet". Transport is an
//! unmoddable engine class, so the wrapper lives here on the leaf script class.
modded class CarScript
{
  void BrutalInfected_PlayHitSound()
  {
    SynchCrashLightSound(true);
  }
}

#endif
