#ifdef SERVER

//! damage_vehicle_parts hit feedback for motorbikes - see CarScript. SynchCrashLightSound fires the bool-signal
//! netsync -> client plays the bike's own "Motorbike_0X_hit_character_SoundSet".
modded class MotorbikeScript
{
  void BrutalInfected_PlayHitSound()
  {
    SynchCrashLightSound(true);
  }
}

#endif
