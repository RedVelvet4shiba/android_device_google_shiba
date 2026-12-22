package android.hardware.radio.voice;

@Backing(type="int") enum EmergencyServiceCategory {
  UNSPECIFIED = 0,
  POLICE = 1,
  AMBULANCE = 2,
  FIRE_BRIGADE = 4,
  MARINE_GUARD = 8,
  MOUNTAIN_RESCUE = 16,
  MIEC = 32,
  AIEC = 64,
}
