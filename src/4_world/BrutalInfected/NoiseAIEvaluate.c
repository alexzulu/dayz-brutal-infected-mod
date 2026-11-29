#ifdef SERVER

//! BrutalInfected: amplify the player-movement noise fed to infected AI. GetNoiseMultiplier is the single
//! gameplay lever for footstep-noise strength (server-side emission in DayZPlayerImplement); scaling its
//! result makes run/walk audible from farther. Voice/landing/shots use other paths and stay vanilla.
modded class NoiseAIEvaluate
{
  override static float GetNoiseMultiplier(DayZPlayerImplement playerImplement)
  {
    float result = super.GetNoiseMultiplier(playerImplement);

    BrutalInfected_MovementReactionConfig cfg = BrutalInfected_Config.Get().increase_reaction_to_movement;
    if (!cfg || !cfg.enabled || cfg.coefficient <= 1.0)
      return result;

    return result * cfg.coefficient;
  }
}

#endif
