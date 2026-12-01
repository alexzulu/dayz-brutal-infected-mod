#ifdef SERVER

//! One damageable target: an attachment (zone "") or a vehicle/attachment damage-zone. m_FloorFrac is the min
//! health fraction never crossed (0 == may ruin), keeping body zones repairable while attachments/glass can ruin.
class BrutalInfected_VehiclePartTarget
{
  EntityAI m_Entity;  //! attachment item, or the vehicle for a body/glass zone
  string m_Zone;      //! "" for a whole attachment, else the damage-zone name
  float m_FloorFrac;  //! min health fraction never damaged below (0 == may ruin)

  void BrutalInfected_VehiclePartTarget(EntityAI entity, string zone, float floorFrac)
  {
    m_Entity = entity;
    m_Zone = zone;
    m_FloorFrac = floorFrac;
  }

  //! Above its floor (can still take damage).
  bool IsDamageable()
  {
    float max = m_Entity.GetMaxHealth(m_Zone, "Health");
    if (max <= 0)
      return false;

    return m_Entity.GetHealth(m_Zone, "Health") > max * m_FloorFrac + 0.001;
  }

  //! Remove `percent` of max health, clamped at the floor. Non-positive percent is a no-op (never heals). Returns HP removed.
  float ApplyDamage(float percent)
  {
    if (percent <= 0)
      return 0;

    float max = m_Entity.GetMaxHealth(m_Zone, "Health");
    float cur = m_Entity.GetHealth(m_Zone, "Health");
    float floorHP = max * m_FloorFrac;
    float target = cur - max * percent / 100.0;
    if (target < floorHP)
      target = floorHP;

    float removed = cur - target;
    m_Entity.AddHealth(m_Zone, "Health", -removed);
    return removed;
  }
}

//! damage_vehicle_parts logic. Vanilla deals no melee damage to a vehicle (NONALIGNABLE target), so ZombieBase
//! drives this on the attack hit frame: one random part damaged per hit.
class BrutalInfected_VehicleParts
{
  //! One hit: damage a random target from the pool. Glass takes a boosted blow (x glass_damage_multiplier) when
  //! struck - not prioritised, just a heavier hit. Plays the vanilla hit sound when damage lands.
  static void ApplyInfectedHit(EntityAI vehicle, BrutalInfected_DamageVehiclePartsConfig cfg)
  {
    BrutalInfected_VehiclePartTarget t = PickDamageable(BuildPool(vehicle, cfg));
    if (!t)
      return;

    float percent = cfg.damage_percent;
    if (IsGlassZone(t.m_Zone))
      percent *= cfg.glass_damage_multiplier;

    if (t.ApplyDamage(percent) <= 0)
      return;

    PlayHitSound(vehicle);
  }

  //! Vanilla light-crash sound as hit feedback. Wrapper lives on CarScript/MotorbikeScript (Transport is an
  //! unmoddable engine class); boats use a different signal -> left silent.
  protected static void PlayHitSound(EntityAI vehicle)
  {
    CarScript car = CarScript.Cast(vehicle);
    if (car)
    {
      car.BrutalInfected_PlayHitSound();
      return;
    }

    MotorbikeScript bike = MotorbikeScript.Cast(vehicle);
    if (bike)
      bike.BrutalInfected_PlayHitSound();
  }

  //! The damage pool, all targets equal: each attachment (floor 0) except the radiator (its loss ruins the
  //! engine) + its glass zones (floor 0); each body zone - glass floor 0, else floored at builtin_floor_percent.
  protected static array<ref BrutalInfected_VehiclePartTarget> BuildPool(EntityAI vehicle, BrutalInfected_DamageVehiclePartsConfig cfg)
  {
    array<ref BrutalInfected_VehiclePartTarget> result = new array<ref BrutalInfected_VehiclePartTarget>();
    float builtinFloor = cfg.builtin_floor_percent / 100.0;

    int count = vehicle.GetInventory().AttachmentCount();
    for (int i = 0; i < count; i++)
    {
      EntityAI att = vehicle.GetInventory().GetAttachmentFromIndex(i);
      if (!att || att.IsInherited(CarRadiator))
        continue;

      result.Insert(new BrutalInfected_VehiclePartTarget(att, "", 0.0));
      InsertGlassZones(result, att);
    }

    TStringArray zones = new TStringArray();
    vehicle.GetDamageZones(zones);
    foreach (string z : zones)
    {
      if (z == "")
        continue;

      if (IsGlassZone(z))
        result.Insert(new BrutalInfected_VehiclePartTarget(vehicle, z, 0.0));
      else
        result.Insert(new BrutalInfected_VehiclePartTarget(vehicle, z, builtinFloor));
    }

    return result;
  }

  //! Add `entity`'s glass (Window*) zones as to-ruin targets (body + each door carry their own glass pool).
  protected static void InsertGlassZones(array<ref BrutalInfected_VehiclePartTarget> result, EntityAI entity)
  {
    TStringArray zones = new TStringArray();
    entity.GetDamageZones(zones);
    foreach (string z : zones)
    {
      if (IsGlassZone(z))
        result.Insert(new BrutalInfected_VehiclePartTarget(entity, z, 0.0));
    }
  }

  //! Zone name contains "window" (case-insensitive). ToLower() mutates in place + returns length, so copy first.
  protected static bool IsGlassZone(string zone)
  {
    string lower = zone;
    lower.ToLower();
    return lower.Contains("window");
  }

  //! Shuffle, return the first still-damageable target, or null.
  protected static BrutalInfected_VehiclePartTarget PickDamageable(array<ref BrutalInfected_VehiclePartTarget> list)
  {
    Shuffle(list);
    foreach (BrutalInfected_VehiclePartTarget t : list)
    {
      if (t.IsDamageable())
        return t;
    }

    return null;
  }

  //! Fisher-Yates in place.
  protected static void Shuffle(array<ref BrutalInfected_VehiclePartTarget> list)
  {
    for (int i = list.Count() - 1; i > 0; i--)
    {
      int j = Math.RandomInt(0, i + 1);
      BrutalInfected_VehiclePartTarget tmp = list[i];
      list[i] = list[j];
      list[j] = tmp;
    }
  }
}

#endif
