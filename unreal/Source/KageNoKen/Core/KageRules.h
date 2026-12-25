// Regras do Kage no Ken em C++ puro (sem depender da Unreal), portadas de index.html.
// Distâncias em metros, tempos em segundos. A camada da Unreal converte para centímetros.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Kage
{
	// Sorteio em [0, 1). O jogo usa o aleatório da engine; os testes usam Mulberry32.
	using FRandom = std::function<double()>;

	class FMulberry32
	{
	public:
		explicit FMulberry32(uint32_t Seed) : State(Seed) {}
		double operator()();

	private:
		uint32_t State;
	};

	double Rand(const FRandom& Random, double Min, double Max);

	// ---------- itens ----------
	enum class ESlot : uint8_t { Katana, Armor, Amulet, Count };
	enum class EMaterial : uint8_t { Steel, Silk, Jade, Count };
	enum class ERarity : uint8_t { Common, Rare, Epic, Legendary, Relic };
	enum class EStat : uint8_t { Damage, Posture, Health, Defense, Speed, Crit, CritDamage, LifeSteal, SpiritGain, Deflect, PostureResist, Coins, Healing, Count };
	enum class EUnique : uint8_t { None, Feather, Sail, Mirror, Rosary, Shadow };

	constexpr int32_t StatCount = static_cast<int32_t>(EStat::Count);
	constexpr int32_t SlotCount = static_cast<int32_t>(ESlot::Count);
	constexpr int32_t WorldCount = 5;
	constexpr int32_t BagSize = 40;

	using FStatArray = std::array<double, StatCount>;

	struct FAffix
	{
		EStat Stat = EStat::Damage;
		double Value = 0.0;
	};

	struct FItem
	{
		int32_t Id = 0;
		ESlot Slot = ESlot::Katana;
		std::string Name;
		ERarity Rarity = ERarity::Common;
		int32_t Tier = 0;
		int32_t Level = 0;
		FStatArray Base{};
		std::vector<FAffix> Affixes;
		EUnique Unique = EUnique::None;
	};

	struct FCost
	{
		int32_t Coins = 0;
		int32_t Materials = 0;
		EMaterial Material = EMaterial::Steel;
	};

	int32_t WorldTier(int32_t World, int32_t Cycle);
	// ForcedBase < 0 sorteia o modelo.
	FItem MakeItem(int32_t Id, ESlot Slot, ERarity Rarity, int32_t Tier, const FRandom& Random, int32_t ForcedBase = -1);
	// Cada mundo tem uma relíquia, entregue pelo chefe.
	FItem MakeUnique(int32_t Id, int32_t World, int32_t Tier);
	ERarity RollRarity(int32_t Bonus, int32_t Tier, const FRandom& Random);
	FCost UpgradeCost(const FItem& Item);
	FCost SalvageValue(const FItem& Item);
	int32_t ItemPower(const FItem& Item);

	// ---------- atributos ----------
	struct FStats
	{
		double Damage = 8.0;
		double Posture = 8.0;
		double MaxHealth = 100.0;
		double Defense = 0.0;       // %
		double AttackSpeed = 1.0;   // multiplicador
		double Crit = 5.0;          // %
		double CritDamage = 50.0;   // %
		double LifeSteal = 0.0;     // %
		double SpiritGain = 1.0;    // multiplicador
		double DeflectWindow = 0.2; // segundos
		double PostureResist = 0.0; // %
		double Coins = 0.0;         // %
		double Healing = 0.0;       // %
		std::array<bool, 6> Uniques{};

		bool Has(EUnique Unique) const { return Uniques[static_cast<size_t>(Unique)]; }
	};

	FStats CalcStats(const std::vector<FItem>& Equipped);

	// ---------- golpes ----------
	enum class EMove : uint8_t { Combo1, Combo2, Combo3, Combo4, Heavy, Dash, Counter, Plunge, Land, Spin, Leap, Wave, Truth, Pray, Flurry, Count };

	struct FHit
	{
		double Time;
		double Damage;
		double Posture;
	};

	struct FMove
	{
		double Duration = 0.0;
		std::vector<FHit> Hits;
		double Lunge = 0.0;
		double Range = 2.7;
		double Arc = 0.15; // cosseno mínimo entre a frente e o alvo; -1 acerta em volta
		double Invulnerable = 0.0;
		bool bUnblockable = false;
	};

	const FMove& GetMove(EMove Move);

	struct FArt
	{
		const char* Name;
		const char* Kanji;
		int32_t Cost;
		EMove Move;
		int32_t UnlockWorld; // -1: disponível desde o início
	};

	const std::array<FArt, 6>& GetArts();

	// ---------- inimigos ----------
	enum class EEnemy : uint8_t { Ronin, Archer, Brute, Guardian, Boss, Count };

	struct FEnemyKind
	{
		const char* Name;
		double Health, Posture, Speed, Cooldown, Block, Perilous;
		int32_t Combo;
		double Damage, Scale;
		int32_t Lives, Coins;
		double Drop;
		bool bArmored;
	};

	const FEnemyKind& GetEnemyKind(EEnemy Kind);

	// ---------- combate ----------
	enum class EPlayerState : uint8_t { Idle, Move, Charge, Dodge, Heal, Stagger, Broken, Dead };
	enum class EEnemyState : uint8_t { Idle, Windup, Strike, Recover, Aim, Stagger, BlockStun, Broken, Dead };
	enum class EAttack : uint8_t { Slash, Sweep };

	struct FPlayer
	{
		double Health = 100.0, MaxHealth = 100.0;
		double Posture = 0.0, MaxPosture = 100.0;
		double Spirit = 30.0, Domain = 0.0;
		bool bSailUsed = false;
		EPlayerState State = EPlayerState::Idle;
	};

	struct FEnemy
	{
		EEnemy Kind = EEnemy::Ronin;
		double Health = 0.0, MaxHealth = 0.0;
		double Posture = 0.0, MaxPosture = 0.0;
		double Damage = 0.0, Block = 0.0;
		int32_t Lives = 1, Recent = 0;
		bool bRetaliate = false; // o chefe às vezes contra-ataca assim que bloqueia; quem trata a IA zera
		EEnemyState State = EEnemyState::Idle;
	};

	FEnemy MakeEnemy(EEnemy Kind, int32_t Tier, int32_t ArenaWave = 0, double BlockOverride = -1.0);

	struct FStrikeContext
	{
		EAttack Attack = EAttack::Slash;
		double PlayerHeight = 0.0;
		bool bGuarding = false;
		double SinceGuardPress = 99.0;
		bool bMirrorDomain = false; // domínio de A Verdade: toda guarda é perfeita
	};

	enum class EStrikeResult : uint8_t { Jumped, Hurt, Deflected, Blocked };
	// O alcance e a invulnerabilidade são verificados antes, por quem conhece as posições.
	EStrikeResult ResolveEnemyStrike(FPlayer& Player, FEnemy& Enemy, const FStats& Stats, const FStrikeContext& Context);

	enum class ESource : uint8_t { Sword, Shadow, Mirror, Domain };

	struct FHitContext
	{
		ESource Source = ESource::Sword;
		bool bUnblockable = false;
		bool bEnemyFacingPlayer = true;
	};

	enum class EHitResult : uint8_t { Ignored, Blocked, Hurt, Broken, Revived, Killed };
	EHitResult ResolveHit(FPlayer& Player, FEnemy& Enemy, const FStats& Stats, double Damage, double PostureDamage, const FHitContext& Context, const FRandom& Random);

	// ---------- masmorras ----------
	struct FRoom
	{
		int32_t X0, Z0, X1, Z1, CenterX, CenterZ;
	};

	struct FDungeon
	{
		static constexpr int32_t Size = 52;
		static constexpr double CellSize = 2.6;

		std::vector<uint8_t> Floor = std::vector<uint8_t>(Size * Size, 0);
		std::vector<FRoom> Rooms; // a primeira é a entrada; a última, a do Guardião

		bool IsSolid(double X, double Z) const;
	};

	FDungeon GenerateDungeon(uint32_t Seed);
}
