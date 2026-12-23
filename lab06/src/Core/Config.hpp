#pragma once
#include <SFML/Graphics.hpp>

namespace Config
{
    inline constexpr int TEXTURE_TILE_SIZE = 32;
    inline constexpr int WORLD_TILE_SIZE = 64;

    enum class EntityState
    {
        None,
        Idle,
        Walk,
        Jump,
        Fall,
        Dash,
        Dead,
        Alert,
        Attack,
        Reload,
        Report
    };

    enum class GameState
    {
        MainMenu,
        Tutorial,
        Playing,
        Paused,
        GameOver,
        Victory
    };

    enum class EntityType
    {
        Parasite,
        Human,
        Military,
        Bullet
    };

    enum class BlockNames
    {
        Empty,
        Wall,
        Floor,
        BlackWall,
        Elevator,
        Ventilation,
        Glass,
        Door
    };

    enum class CollisionType
    {
        Empty,
        Solid,
        Ventilation,
        Breakable,
        Door
    };

    struct TileData
    {
        CollisionType collision;
        sf::IntRect textureRect;
    };

    inline constexpr float WINDOW_WIDTH = 1080.f;
    inline constexpr float WINDOW_HEIGHT = 720.f;
    inline constexpr float FLOOR_Y = 600.f;
    inline const sf::Color BG_COLOR = sf::Color(40, 40, 40);

    inline constexpr float ENEMY_INITIAL_X = 400.f;
    inline constexpr float ENEMY_INITIAL_Y = 400.f;
    inline constexpr float ENEMY_SIZE = 40.f;
    inline constexpr float ENEMY_START_VELOCITY_X = 200.f;
    inline constexpr float ENEMY_START_VELOCITY_Y = 150.f;
    inline constexpr float ENEMY_FLASH_TIME = 0.5f;
    inline const sf::Color ENEMY_COLOR = sf::Color::Green;
    inline const sf::Color ENEMY_FLASH_COLOR = sf::Color::Red;

    inline constexpr float PARASITE_SCALE = 2.0f;
    inline constexpr float PARASITE_INITIAL_X = 200.f;
    inline constexpr float PARASITE_INITIAL_Y = 200.f;
    inline constexpr float PARASITE_HITBOX_WIDTH = 32.f;
    inline constexpr float PARASITE_HITBOX_HEIGHT = 32.f;
    inline constexpr float PARASITE_MAX_SPEED = 300.f;
    inline constexpr float PARASITE_ACCEL = 2000.f;
    inline constexpr float PARASITE_FRICTION = 2000.f;
    inline constexpr float PARASITE_GRAVITY = 2500.f;
    inline constexpr float PARASITE_JUMP_FORCE = 1000.f;
    inline constexpr float PARASITE_MAX_HEALTH = 2000.f;
    inline constexpr float PARASITE_DANGER_HEALTH = 2.f;
    inline constexpr float MAX_FALL_SPEED = 1000.f;
    inline constexpr int PARASITE_FRAME_W = 16;
    inline constexpr int PARASITE_FRAME_H = 16;

    inline constexpr float PARASITE_IDLE_FRAME_TIME = 0.25f;

    inline constexpr float PARASITE_DASH_FORCE = 1500.f;
    inline constexpr float SCIENTIST_SCALE = 2.0f;
    inline constexpr float SCIENTIST_INITIAL_X = 400.f;
    inline constexpr float SCIENTIST_INITIAL_Y = 400.f;
    inline constexpr float SCIENTIST_HITBOX_LEFT = 11.f;
    inline constexpr float SCIENTIST_HITBOX_RIGHT = 8.f;
    inline constexpr float SCIENTIST_HITBOX_TOP = 26.f;
    inline constexpr float SCIENTIST_HITBOX_BOTTOM = 32.f;

    inline constexpr float SCIENTIST_MAX_SPEED = 300.f;
    inline constexpr float SCIENTIST_ACCEL = 1500.f;
    inline constexpr float SCIENTIST_FRICTION = 2000.f;
    inline constexpr float SCIENTIST_GRAVITY = 3500.f;
    inline constexpr float SCIENTIST_JUMP_FORCE = 1000.f;
    inline constexpr float SCIENTIST_MAX_HEALTH = 5.f;

    inline constexpr int SCIENTIST_FRAME_W = 16;
    inline constexpr int SCIENTIST_FRAME_H = 32;

    inline constexpr float SCIENTIST_IDLE_FRAME_TIME = 0.40f;
    inline constexpr float SCIENTIST_WALK_FRAME_TIME = 0.10f;
    inline constexpr float PARASITE_DASH_FRAME_TIME = 0.04f;
    inline constexpr float SCIENTIST_WALK_THRESHOLD = 15.f;

    inline constexpr float SCIENTIST_DECAY_TIME = 10.f;
    inline constexpr float SCIENTIST_PATROL_SPEED = 90.f;
    inline constexpr float SCIENTIST_WALK_TIME_MIN = 1.5f;
    inline constexpr float SCIENTIST_WALK_TIME_MAX = 3.5f;
    inline constexpr float SCIENTIST_IDLE_TIME_MIN = 1.0f;
    inline constexpr float SCIENTIST_IDLE_TIME_MAX = 3.0f;
    inline constexpr float SCIENTIST_THREAT_SIGHT_RANGE = 340.f;
    inline constexpr float SCIENTIST_THREAT_WITNESS_RADIUS = 340.f;
    inline constexpr float SCIENTIST_HEARING_RADIUS = 520.f;
    inline constexpr float SCIENTIST_FLEE_SPEED = 190.f;
    inline constexpr float SCIENTIST_FLEE_MAX_DISTANCE = 900.f;
    inline constexpr float SCIENTIST_HIDE_CALM_TIME = 6.f;
    inline constexpr float SCIENTIST_HIDE_RECHECK = 0.4f;
    inline constexpr float SCIENTIST_CORNERED_DISTANCE = 190.f;
    inline constexpr float SCIENTIST_REPATH_DISTANCE = 80.f;

    inline constexpr float DASH_COOLDOWN_TIME = 2.f;
    inline constexpr float DASH_DURATION = 0.15f;

    inline constexpr float SYRINGE_HITBOX_SIZE = 24.f;
    inline constexpr float SYRINGE_DECAY_RESTORE = 5.f;
    inline constexpr float SYRINGE_FLOAT_SPEED = 4.f;
    inline constexpr float SYRINGE_FLOAT_AMPLITUDE = 5.f;

    inline constexpr float ARMOR_PLATE_HITBOX_SIZE = 24.f;
    inline constexpr float ARMOR_PLATE_FLOAT_SPEED = 4.f;
    inline constexpr float ARMOR_PLATE_FLOAT_AMPLITUDE = 5.f;
    inline constexpr int   ARMOR_PLATE_MAX_CHARGES = 3;
    inline constexpr float ARMOR_HUD_SCALE = 0.5f;
    inline constexpr float ARMOR_HUD_SPACING = 14.f;
    inline constexpr float ARMOR_HUD_OFFSET_Y = 66.f;

    inline constexpr float CAMERA_LERP_FACTOR = 5.0f;
    inline constexpr float CAMERA_ZOOM = 1.5f;
    inline constexpr float CAMERA_LOOK_STRENGTH = 0.4f;
    inline constexpr float CAMERA_DEAD_ZONE_WIDTH = 80.f;
    inline constexpr float CAMERA_DEAD_ZONE_HEIGHT = 50.f;

    inline const sf::Color PARASITE_COLOR = sf::Color(200, 50, 100);
    inline constexpr float EYE_SIZE = 12.f;
    inline constexpr float PUPIL_SIZE = 6.f;
    inline constexpr float EYE_OFFSET = 10.f;
    inline constexpr float PUPIL_OFFSET = 3.f;

    inline constexpr float EPSILON = 0.1f;

    inline constexpr float PHYSICS_FPS = 60.f;

    inline constexpr float TIME_FOR_ONE_FRAME = 1.0f / PHYSICS_FPS;

    inline constexpr float MENU_BUTTON_TEXT_SIZE = 50.f;

    inline constexpr float PLAYER_HUD_WIDTH = 50.f;

    inline constexpr float AMMO_DOT_RADIUS = 3.5f;
    inline constexpr float AMMO_DOT_SPACING = 11.f;
    inline constexpr float AMMO_DOT_OFFSET_Y = 54.f;
    inline const sf::Color AMMO_DOT_FILL_COLOR = sf::Color(255, 220, 80);
    inline const sf::Color AMMO_DOT_EMPTY_COLOR = sf::Color(80, 80, 80, 200);
    inline const sf::Color AMMO_DOT_RELOAD_COLOR = sf::Color(255, 150, 60);
    inline constexpr float AMMO_DOT_RELOAD_PULSE_SPEED = 16.f;

    inline constexpr float COOLDOWN_IN_HOST = 1.f;

    inline constexpr const char *SOUND_ID_BREAK_GLASS = "break_glass";
    inline constexpr const char *SOUND_ID_BUTTON = "button";
    inline constexpr const char *SOUND_ID_COLLECT = "collect";
    inline constexpr const char *SOUND_ID_DEATH = "death";
    inline constexpr const char *SOUND_ID_HOST = "host";
    inline constexpr const char *SOUND_ID_JUMP = "jump";
    inline constexpr const char *SOUND_ID_LOSE = "lose";
    inline constexpr const char *SOUND_ID_DASH = "dash";
    inline constexpr const char *SOUND_ID_SMASH = "smash";
    inline constexpr const char *SOUND_ID_WALK = "walk";
    inline constexpr const char *SOUND_ID_WIN = "win";
    inline constexpr const char *MUSIC_ID_BGM = "bgm_level1";

    inline constexpr const char *SOUND_PATH_BREAK_GLASS = "../assets/sounds/break_glass.wav";
    inline constexpr const char *SOUND_PATH_BUTTON = "../assets/sounds/button_sound.wav";
    inline constexpr const char *SOUND_PATH_COLLECT = "../assets/sounds/collect_syringe.wav";
    inline constexpr const char *SOUND_PATH_DEATH = "../assets/sounds/death.wav";
    inline constexpr const char *SOUND_PATH_HOST = "../assets/sounds/host.wav";
    inline constexpr const char *SOUND_PATH_JUMP = "../assets/sounds/jump.wav";
    inline constexpr const char *SOUND_PATH_LOSE = "../assets/sounds/loose.wav";
    inline constexpr const char *SOUND_PATH_DASH = "../assets/sounds/dash.wav";
    inline constexpr const char *SOUND_PATH_SMASH = "../assets/sounds/smash_floor.wav";
    inline constexpr const char *SOUND_PATH_WALK = "../assets/sounds/walk.wav";
    inline constexpr const char *SOUND_PATH_WIN = "../assets/sounds/win.wav";
    inline constexpr const char *MUSIC_PATH_BGM = "../assets/sounds/music.ogg";

    inline constexpr float VOL_BREAK_GLASS = 70.f;
    inline constexpr float VOL_BUTTON = 70.f;
    inline constexpr float VOL_COLLECT = 90.f;
    inline constexpr float VOL_DEATH = 100.f;
    inline constexpr float VOL_HOST = 90.f;
    inline constexpr float VOL_JUMP = 40.f;
    inline constexpr float VOL_LOSE = 90.f;
    inline constexpr float VOL_DASH = 30.f;
    inline constexpr float VOL_SMASH = 10.f;
    inline constexpr float VOL_WALK = 40.f;
    inline constexpr float VOL_WIN = 90.f;
    inline constexpr float VOL_BGM = 1.f;

    inline constexpr float STEP_SOUND_INTERVAL = 0.35f;
    inline constexpr float WALK_SOUND_VELOCITY = 15.f;
    inline constexpr float SMASH_FALL_SPEED_RATIO = 0.6f;
    inline constexpr float EJECT_DAMAGE = 9999.f;

    inline constexpr float HOST_WALK_THRESHOLD = 15.f;
    inline constexpr float CORPSE_LINGER_TIME  = 8.f;

    inline constexpr float MILITARY_SCALE            = 2.0f;
    inline constexpr int   MILITARY_FRAME_W          = 16;
    inline constexpr int   MILITARY_FRAME_H          = 32;
    inline constexpr float MILITARY_HITBOX_LEFT      = 11.f;
    inline constexpr float MILITARY_HITBOX_RIGHT     = 8.f;
    inline constexpr float MILITARY_HITBOX_TOP       = 26.f;
    inline constexpr float MILITARY_HITBOX_BOTTOM    = 32.f;

    inline constexpr float MILITARY_PATROL_SPEED     = 110.f;
    inline constexpr float MILITARY_RUN_SPEED        = 190.f;
    inline constexpr float MILITARY_ACCEL            = 1500.f;
    inline constexpr float MILITARY_FRICTION         = 2000.f;
    inline constexpr float MILITARY_GRAVITY          = 3500.f;
    inline constexpr float MILITARY_JUMP_FORCE       = 1000.f;
    inline constexpr float MILITARY_MAX_HEALTH       = 3.f;
    inline constexpr float MILITARY_DECAY_TIME       = 12.f;

    inline constexpr float MILITARY_VIEW_RANGE       = 420.f;
    inline constexpr float MILITARY_FOV_COSINE       = 0.15f;
    inline constexpr float MILITARY_REACTION_TIME    = 0.35f;
    inline constexpr float MILITARY_FIRE_INTERVAL    = 0.1f;
    inline constexpr int   MILITARY_AMMO             = 6;
    inline constexpr float MILITARY_RELOAD_TIME      = 2.0f;
    inline constexpr float MILITARY_SHOT_DAMAGE      = 1.f;
    inline constexpr float MILITARY_ATTACK_STATE_TIME = 0.18f;
    inline constexpr float MILITARY_ALERT_STATE_TIME  = 0.45f;
    inline constexpr float MILITARY_SEARCH_STOP_DISTANCE = 24.f;
    inline constexpr float MILITARY_SEARCH_TIME = 6.f;
    inline constexpr float MILITARY_SCAN_SEGMENT_TIME = 0.8f;
    inline constexpr float MILITARY_SCAN_HORIZONTAL = 180.f;
    inline constexpr float MILITARY_SCAN_VERTICAL = 130.f;

    inline constexpr float ALERT_MARK_WIDTH = 5.f;
    inline constexpr float ALERT_MARK_HEIGHT = 16.f;
    inline constexpr float ALERT_MARK_DOT_RADIUS = 3.5f;
    inline constexpr float ALERT_MARK_BOTTOM_OFFSET = 10.f;
    inline constexpr float ALERT_MARK_DOT_OFFSET = 5.f;
    inline const sf::Color ALERT_MARK_COLOR = sf::Color(255, 210, 0);

    inline constexpr float MILITARY_WEAPON_SHOULDER_X = 7.f;
    inline constexpr float MILITARY_WEAPON_SHOULDER_Y = -8.f;
    inline constexpr float MILITARY_WEAPON_SCALE      = 2.f;
    inline constexpr int   MILITARY_WEAPON_FRAME_W    = 18;
    inline constexpr int   MILITARY_WEAPON_FRAME_H    = 5;
    inline constexpr float MILITARY_WEAPON_GRIP_X     = 2.f;
    inline constexpr float MILITARY_WEAPON_SHOOT_FRAME_TIME = 0.06f;

    inline constexpr float DOOR_OPEN_FRAME_TIME  = 0.06f;
    inline constexpr int   DOOR_OPEN_FRAME_COUNT = 10;

    inline constexpr float MILITARY_REPORT_RADIUS    = 600.f;
    inline constexpr float MILITARY_REPORT_INTERVAL  = 2.f;
    inline constexpr float MILITARY_GUNSHOT_HEARING_RADIUS = 700.f;
    inline constexpr float MILITARY_GLASS_HEARING_RADIUS = 400.f;

    inline constexpr float MILITARY_IDLE_FRAME_TIME  = 0.40f;
    inline constexpr float MILITARY_WALK_FRAME_TIME  = 0.12f;
    inline constexpr float MILITARY_SHOOT_FRAME_TIME = 0.06f;
    inline constexpr float MILITARY_DEATH_FRAME_TIME = 0.3f;
    inline constexpr float MILITARY_WALK_THRESHOLD   = 15.f;

    inline constexpr float SECURITY_SCALE            = 2.0f;
    inline constexpr int   SECURITY_FRAME_W          = 16;
    inline constexpr int   SECURITY_FRAME_H          = 32;
    inline constexpr float SECURITY_HITBOX_LEFT      = 11.f;
    inline constexpr float SECURITY_HITBOX_RIGHT     = 8.f;
    inline constexpr float SECURITY_HITBOX_TOP       = 26.f;
    inline constexpr float SECURITY_HITBOX_BOTTOM    = 32.f;

    inline constexpr float SECURITY_RUN_SPEED        = 165.f;
    inline constexpr float SECURITY_ACCEL            = 1500.f;
    inline constexpr float SECURITY_FRICTION         = 2000.f;
    inline constexpr float SECURITY_GRAVITY          = 3500.f;
    inline constexpr float SECURITY_JUMP_FORCE       = 1000.f;
    inline constexpr float SECURITY_MAX_HEALTH       = 4.f;
    inline constexpr float SECURITY_DECAY_TIME       = 12.f;

    inline constexpr float SECURITY_VIEW_RANGE       = 360.f;
    inline constexpr float SECURITY_FOV_COSINE       = 0.2f;
    inline constexpr float SECURITY_REACTION_TIME    = 0.45f;
    inline constexpr float SECURITY_SEARCH_SPEED     = 100.f;
    inline constexpr float SECURITY_ATTACK_STATE_TIME = 0.35f;
    inline constexpr float SECURITY_ALERT_STATE_TIME  = 0.6f;
    inline constexpr float SECURITY_REPORT_INTERVAL   = 2.5f;
    inline constexpr float SECURITY_REPORT_RADIUS     = 250.f;

    inline constexpr int   SECURITY_AMMO              = 5;
    inline constexpr int   SECURITY_PELLETS           = 6;
    inline constexpr float SECURITY_SHOT_DAMAGE       = 0.5f;
    inline constexpr float SECURITY_SPREAD_ANGLE_DEG  = 18.f;
    inline constexpr float SECURITY_FIRE_INTERVAL     = 0.6f;
    inline constexpr float SECURITY_SHELL_RELOAD_TIME = 0.8f;
    inline constexpr float SECURITY_GUNSHOT_HEARING_RADIUS = 800.f;

    inline constexpr float SECURITY_WEAPON_SHOULDER_X = -4.f;
    inline constexpr float SECURITY_WEAPON_SHOULDER_Y = -7.f;
    inline constexpr float SECURITY_WEAPON_SCALE      = 2.f;
    inline constexpr int   SECURITY_WEAPON_FRAME_W    = 20;
    inline constexpr int   SECURITY_WEAPON_FRAME_H    = 5;
    inline constexpr float SECURITY_WEAPON_GRIP_X     = 5.f;
    inline constexpr float SECURITY_WEAPON_SHOOT_FRAME_TIME = 0.08f;

    inline constexpr float SECURITY_IDLE_FRAME_TIME  = 0.40f;
    inline constexpr float SECURITY_IDLE_SCAN_INTERVAL = 4.0f;
    inline constexpr float SECURITY_POST_RETURN_SPEED = 90.f;
    inline constexpr float SECURITY_POST_STOP_DISTANCE = 8.f;
    inline constexpr float SECURITY_WALK_FRAME_TIME  = 0.12f;
    inline constexpr float SECURITY_SHOOT_FRAME_TIME = 0.08f;
    inline constexpr float SECURITY_DEATH_FRAME_TIME = 0.3f;

    inline constexpr float AI_HIDE_SAMPLE_STEP = 16.f;
    inline constexpr float AI_HIDE_COVER_BONUS = 10000.f;
    inline constexpr float AI_HIDE_TRAVEL_WEIGHT = 0.45f;
    inline constexpr float SECURITY_PREFERRED_COMBAT_RANGE = 100.f;
    inline constexpr float MILITARY_PREFERRED_COMBAT_RANGE = 280.f;
    inline constexpr float MILITARY_BACKOFF_RANGE = 140.f;
    inline constexpr float GUARD_COVER_MAX_DISTANCE = 340.f;
    inline constexpr float GUARD_COVER_RECHECK_TIME = 0.4f;
    inline constexpr float GUARD_COVER_REPATH_DISTANCE = 90.f;
    inline constexpr float GUARD_LOW_HEALTH_THRESHOLD = 1.f;
    inline constexpr float GUARD_LOW_HEALTH_COVER_TIME = 3.f;
    inline constexpr float GUARD_LOW_HEALTH_COOLDOWN = 6.f;
    inline constexpr float GUARD_UNSEEN_HIT_COVER_TIME = 2.f;
    inline constexpr float GUARD_UNSEEN_HIT_COOLDOWN = 5.f;
    inline constexpr float GUARD_DAMAGE_MEMORY_TIME = 1.5f;
    inline constexpr float GUARD_COVER_ARRIVAL_DISTANCE = 8.f;
    inline constexpr float GUARD_CORNERED_DISTANCE = 130.f;

    inline constexpr float HOST_STEP_SOUND_INTERVAL = 1.45f;

    inline constexpr float HOST_DANGER_THRESHOLD   = 3.f;
    inline constexpr float HOST_DANGER_PULSE_SPEED = 6.f;

    inline constexpr float VIGNETTE_BASE_ALPHA  = 55.f;
    inline constexpr float VIGNETTE_PULSE_ALPHA = 55.f;
    inline const sf::Color VIGNETTE_COLOR = sf::Color(140, 0, 0);

    inline constexpr const char* SOUND_ID_BULLETS_DROP  = "bullets_drop";
    inline constexpr const char* SOUND_ID_RELOAD        = "reload";
    inline constexpr const char* SOUND_ID_ALERT         = "alert";
    inline constexpr const char* SOUND_ID_REPORT        = "report";
    inline constexpr const char* SOUND_ID_MILITARY_DEATH = "military_death";
    inline constexpr const char* SOUND_ID_HOST_WALK      = "host_walk";
    inline constexpr const char* SOUND_ID_DOOR_OPEN     = "door_open";

    inline constexpr const char* SOUND_ID_SHOT_1        = "shot_1";
    inline constexpr const char* SOUND_ID_SHOT_2        = "shot_2";
    inline constexpr const char* SOUND_ID_SHOT_3        = "shot_3";
    inline constexpr int         SOUND_SHOT_VARIANTS    = 3;
    inline constexpr const char* SOUND_ID_MILITARY_DAMAGE  = "military_damage";
    inline constexpr const char* SOUND_ID_SCIENTIST_DAMAGE = "scientist_damage";
    inline constexpr const char* SOUND_ID_HEARTBEAT        = "heartbeat";

    inline constexpr const char* SOUND_PATH_BULLETS_DROP  = "../assets/sounds/bullets_drop.wav";
    inline constexpr const char* SOUND_PATH_RELOAD        = "../assets/sounds/reload.wav";
    inline constexpr const char* SOUND_PATH_ALERT         = "../assets/sounds/alert.wav";
    inline constexpr const char* SOUND_PATH_REPORT        = "../assets/sounds/report.wav";
    inline constexpr const char* SOUND_PATH_MILITARY_DEATH = "../assets/sounds/military_death.wav";
    inline constexpr const char* SOUND_PATH_HOST_WALK     = "../assets/sounds/host_walk.wav";
    inline constexpr const char* SOUND_PATH_DOOR_OPEN     = "../assets/sounds/open_door.wav";

    inline constexpr const char* SOUND_PATH_SHOT_1        = "../assets/sounds/shot_1.wav";
    inline constexpr const char* SOUND_PATH_SHOT_2        = "../assets/sounds/shot_2.wav";
    inline constexpr const char* SOUND_PATH_SHOT_3        = "../assets/sounds/shot_3.wav";
    inline constexpr const char* SOUND_PATH_MILITARY_DAMAGE  = "../assets/sounds/military_damage.wav";
    inline constexpr const char* SOUND_PATH_SCIENTIST_DAMAGE = "../assets/sounds/scientist_damage.wav";
    inline constexpr const char* SOUND_PATH_HEARTBEAT        = "../assets/sounds/heartbeat.wav";

    inline constexpr float VOL_BULLETS_DROP   = 45.f;
    inline constexpr float VOL_RELOAD         = 70.f;
    inline constexpr float VOL_ALERT          = 70.f;
    inline constexpr float VOL_REPORT         = 60.f;
    inline constexpr float VOL_MILITARY_DEATH = 80.f;
    inline constexpr float VOL_HOST_WALK      = 20.f;
    inline constexpr float VOL_DOOR_OPEN      = 100.f;

    inline constexpr float VOL_SHOT              = 60.f;
    inline constexpr float VOL_MILITARY_DAMAGE   = 80.f;
    inline constexpr float VOL_SCIENTIST_DAMAGE  = 80.f;
    inline constexpr float VOL_HEARTBEAT         = 100.f;

    inline constexpr float RAD_TO_DEG = 57.2957795f;

    inline constexpr int   BULLET_POOL_SIZE    = 64;
    inline constexpr float BULLET_SPEED        = 800.f;
    inline constexpr float BULLET_LENGTH       = 14.f;
    inline constexpr float BULLET_THICKNESS    = 4.f;
    inline constexpr float BULLET_HITBOX_SIZE  = 6.f;
    inline constexpr float BULLET_MAX_LIFETIME = 2.0f;

    inline const sf::Color BULLET_PLAYER_COLOR = sf::Color(255, 240, 120);
    inline const sf::Color BULLET_ENEMY_COLOR  = sf::Color(255, 110, 60);
    inline const sf::Color BULLET_DEBUG_COLOR  = sf::Color::Yellow;

    inline constexpr float TURRET_HITBOX_SIZE          = 32.f;
    inline constexpr float TURRET_MAX_HEALTH           = 6.f;
    inline constexpr float TURRET_DASH_DAMAGE          = 2.f;
    inline constexpr float TURRET_VIEW_RANGE           = 560.f;
    inline constexpr float TURRET_REACTION_TIME        = 0.45f;
    inline constexpr float TURRET_FIRE_INTERVAL        = 1.6f;
    inline constexpr float TURRET_MEMORY_TIME          = 3.f;
    inline constexpr float TURRET_DAMAGE_FLASH_TIME    = 0.12f;
    inline constexpr float TURRET_HEALTH_BAR_WIDTH     = 32.f;
    inline constexpr float TURRET_HEALTH_BAR_HEIGHT    = 4.f;
    inline constexpr float TURRET_HEALTH_BAR_OFFSET    = 22.f;
    inline constexpr float TURRET_GUNSHOT_HEARING_RADIUS = 700.f;

    inline constexpr float TURRET_SPRITE_SCALE         = 1.f;
    inline constexpr float TURRET_MUZZLE_DISTANCE      = 28.f;

    inline constexpr float TURRET_ROCKET_SPEED         = 360.f;
    inline constexpr float TURRET_ROCKET_TURN_RATE_DEG = 140.f;
    inline constexpr float TURRET_ROCKET_DAMAGE        = 2.f;
    inline constexpr float TURRET_ROCKET_LIFETIME      = 4.f;
    inline constexpr float TURRET_ROCKET_LENGTH        = 20.f;
    inline constexpr float TURRET_ROCKET_THICKNESS     = 6.f;
    inline constexpr float TURRET_ROCKET_HITBOX_SIZE   = 8.f;

    inline const sf::Color TURRET_FLASH_COLOR  = sf::Color(230, 60, 60);
    inline const sf::Color TURRET_WRECK_COLOR  = sf::Color(70, 70, 76);
    inline const sf::Color TURRET_ROCKET_COLOR = sf::Color(255, 80, 35);

    inline constexpr int   ROCKET_SPRITE_FRAME_WIDTH  = 8;
    inline constexpr int   ROCKET_SPRITE_FRAME_HEIGHT = 16;
    inline constexpr int   ROCKET_SPRITE_FRAMES       = 4;
    inline constexpr float ROCKET_SPRITE_FRAME_TIME   = 0.08f;
    inline constexpr float ROCKET_SPRITE_SCALE        = 2.f;
    inline constexpr float ROCKET_SPRITE_ROTATION_OFFSET = 90.f;

    inline constexpr float BOSS_SPRITE_SCALE        = 2.f;
    inline constexpr int   BOSS_FRAME_WIDTH         = 128;
    inline constexpr int   BOSS_FRAME_HEIGHT        = 96;
    inline constexpr float BOSS_SPRITE_ORIGIN_X     = 48.f;
    inline constexpr float BOSS_SPRITE_ORIGIN_Y     = 93.f;
    inline constexpr float BOSS_HITBOX_WIDTH        = 96.f;
    inline constexpr float BOSS_HITBOX_HEIGHT       = 124.f;
    inline constexpr float BOSS_WALK_SPEED_PHASE1   = 57.f;
    inline constexpr float BOSS_WALK_SPEED_PHASE2   = 69.f;
    inline constexpr float BOSS_WALK_SPEED_PHASE3   = 88.f;
    inline constexpr float BOSS_WALK_ANIM_TIME_SCALE = 1.8f;
    inline constexpr float BOSS_IDLE_TIME_MIN       = 1.2f;
    inline constexpr float BOSS_IDLE_TIME_MAX       = 2.6f;
    inline constexpr float BOSS_WALK_TIME_MIN       = 2.4f;
    inline constexpr float BOSS_WALK_TIME_MAX       = 4.8f;

    inline constexpr float BOSS_SHIELD_RADIUS        = 92.f;
    inline constexpr float BOSS_SHIELD_Y_SCALE       = 0.78f;
    inline constexpr float BOSS_SHIELD_OUTLINE       = 3.f;
    inline constexpr float BOSS_SHIELD_HIT_TIME      = 0.35f;
    inline constexpr float BOSS_SHIELD_OFF_TIME      = 0.6f;
    inline constexpr float BOSS_STAGGER_TIME         = 1.4f;
    inline constexpr float BOSS_PHASE_TRANSITION_TIME = 1.3f;

    inline constexpr float BOSS_ATTACK_COOLDOWN_MIN   = 3.2f;
    inline constexpr float BOSS_ATTACK_COOLDOWN_MAX   = 5.2f;
    inline constexpr float BOSS_ROCKET_ATTACK_TIME    = 1.15f;
    inline constexpr float BOSS_ROCKET_DAMAGE         = 1.f;
    inline constexpr float BOSS_ROCKET_SPEED          = 320.f;
    inline constexpr float BOSS_ROCKET_TURN_RATE_DEG  = 90.f;
    inline constexpr float BOSS_ROCKET_LIFETIME       = 5.f;
    inline constexpr float BOSS_FIRE_ATTACK_TIME      = 0.8f;
    inline constexpr float BOSS_FIRE_BULLET_DAMAGE    = 1.f;

    inline constexpr float BOSS_CORE_OVERHEAT_TIME    = 1.2f;
    inline constexpr float BOSS_CORE_STAGGER_TIME     = 0.9f;
    inline constexpr float BOSS_CORE_WINDOW_TIME      = 3.f;
    inline constexpr float BOSS_CORE_CLOSE_TIME       = 0.7f;
    inline constexpr float BOSS_CORE_HIT_TIME         = 0.6f;
    inline constexpr float BOSS_CORE_HITBOX_SIZE      = 44.f;
    inline constexpr float BOSS_CORE_LOCAL_X          = 50.f;
    inline constexpr float BOSS_CORE_LOCAL_Y          = 60.f;
    inline constexpr float BOSS_CORE_MARKER_RADIUS    = 16.f;

    inline const sf::Color BOSS_CORE_MARKER_COLOR     = sf::Color(255, 150, 60);

    inline constexpr float BOSS_MAX_HEALTH            = 250.f;
    inline constexpr float BOSS_FINAL_WALK_SPEED      = 120.f;
    inline constexpr float BOSS_FINAL_LASER_DPS       = 6.f;
    inline constexpr float BOSS_FINAL_LASER_HEAT_RATE = 55.f;
    inline constexpr float BOSS_FINAL_HEAT_COOL_RATE  = 45.f;
    inline constexpr float BOSS_FINAL_OVERHEAT_TIME   = 1.5f;
    inline constexpr float BOSS_FINAL_ROCKET_COOLDOWN = 0.9f;
    inline constexpr float BOSS_FINAL_ROCKET_DAMAGE   = 2.f;
    inline constexpr float BOSS_FINAL_ROCKET_SPEED    = 520.f;
    inline constexpr float BOSS_FINAL_ROCKET_LIFETIME = 3.f;
    inline constexpr float BOSS_FINAL_CONTACT_DAMAGE  = 1.f;
    inline constexpr int   BOSS_FINAL_MAX_ALIVE        = 18;
    inline constexpr float BOSS_FINAL_SPAWN_INTERVAL   = 0.3f;
    inline constexpr float BOSS_FINAL_WAVE_DELAY       = 2.f;

    inline constexpr float RUSH_MINION_SPEED          = 90.f;
    inline constexpr float RUSH_MINION_MAX_HEALTH     = 2.f;
    inline constexpr float RUSH_MINION_HITBOX_WIDTH   = 20.f;
    inline constexpr float RUSH_MINION_HITBOX_HEIGHT  = 48.f;
    inline constexpr float RUSH_MINION_SCALE          = 2.f;
    inline constexpr float RUSH_MINION_CONTACT_COOLDOWN = 1.0f;
    inline constexpr float RUSH_MINION_SECURITY_SPEED   = 140.f;
    inline constexpr float RUSH_MINION_MILITARY_SPEED   = 100.f;
    inline constexpr float RUSH_MINION_SECURITY_HEALTH  = 3.f;
    inline constexpr float RUSH_MINION_MILITARY_HEALTH  = 2.f;
    inline constexpr float RUSH_MINION_MELEE_STOP_DISTANCE = 50.f;
    inline constexpr float RUSH_MINION_MILITARY_STOP_DISTANCE = 320.f;
    inline constexpr float RUSH_MINION_MILITARY_FIRE_INTERVAL = 1.1f;
    inline constexpr float RUSH_MINION_MILITARY_BULLET_DAMAGE = 1.f;
    inline constexpr float RUSH_MINION_MILITARY_BULLET_SPEED = 480.f;
    inline constexpr float RUSH_MINION_MILITARY_MUZZLE_DISTANCE = 22.f;
    inline constexpr float BOSS_LASER_CHARGE_TIME     = 1.f;
    inline constexpr float BOSS_LASER_FIRE_TIME       = 0.75f;
    inline constexpr float BOSS_LASER_RECOVER_TIME    = 0.9f;
    inline constexpr float BOSS_LASER_DAMAGE          = 1.f;
    inline constexpr float BOSS_LASER_DAMAGE_INTERVAL = 0.25f;
    inline constexpr float BOSS_LASER_LENGTH          = 1800.f;
    inline constexpr float BOSS_LASER_THICKNESS       = 6.f;
    inline constexpr float BOSS_LASER_GLOW_THICKNESS  = 18.f;

    inline const sf::Color BOSS_LASER_COLOR           = sf::Color(255, 90, 50);
    inline const sf::Color BOSS_LASER_GLOW_COLOR      = sf::Color(255, 60, 40, 70);

    inline constexpr float GENERATOR_SIZE            = 56.f;
    inline constexpr float GENERATOR_MAX_HEALTH      = 3.f;
    inline constexpr float GENERATOR_CORE_RADIUS     = 12.f;
    inline constexpr float GENERATOR_HIT_FLASH_TIME  = 0.12f;
    inline constexpr float GENERATOR_HEALTH_BAR_WIDTH = 48.f;
    inline constexpr float GENERATOR_HEALTH_BAR_HEIGHT = 4.f;
    inline constexpr float GENERATOR_HEALTH_BAR_OFFSET = 38.f;

    inline const sf::Color GENERATOR_BODY_COLOR      = sf::Color(52, 58, 66);
    inline const sf::Color GENERATOR_EDGE_COLOR      = sf::Color(110, 122, 136);
    inline const sf::Color GENERATOR_CORE_COLOR      = sf::Color(80, 200, 255);
    inline const sf::Color GENERATOR_CORE_HIT_COLOR  = sf::Color(255, 245, 180);
    inline const sf::Color GENERATOR_DEAD_CORE_COLOR = sf::Color(52, 52, 56);
    inline const sf::Color BOSS_SHIELD_COLOR         = sf::Color(80, 180, 255);

    inline constexpr float LOS_STEP_SIZE       = 8.f;

    enum class TutorialStep
    {
        Movement,
        Dash,
        Jump,
        Possess,
        HostInfo,
        Heal,
        Eject,
        Exit
    };
}