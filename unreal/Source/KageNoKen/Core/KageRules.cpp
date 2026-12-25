#include "KageRules.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace Kage
{
	namespace
	{
		constexpr size_t Idx(EStat Stat) { return static_cast<size_t>(Stat); }

		// Mesmo arredondamento do toFixed(1) do JavaScript: empates exatos sobem.
		double Round1(double Value)
		{
			const double Quarters = Value * 4.0;
			if (Quarters == std::floor(Quarters) && std::fmod(std::fabs(Quarters), 2.0) == 1.0)
			{
				return (std::floor(Value * 10.0) + 1.0) / 10.0;
			}
			char Text[64];
			std::snprintf(Text, sizeof(Text), "%.1f", Value);
			return std::strtod(Text, nullptr);
		}

		int32_t RoundInt(double Value) { return static_cast<int32_t>(std::floor(Value + 0.5)); }
		int32_t RandInt(const FRandom& Random, double Min, double Max) { return static_cast<int32_t>(std::floor(Rand(Random, Min, Max))); }

		struct FBase
		{
			const char* Name;
			std::vector<FAffix> Stats;
		};

		const std::vector<FBase>& Bases(ESlot Slot)
		{
			static const std::array<std::vector<FBase>, SlotCount> Table = {{
				{
					{"Katana de Ferro", {{EStat::Damage, 12}, {EStat::Posture, 12}}},
					{"Uchigatana Rōnin", {{EStat::Damage, 14}, {EStat::Posture, 13}}},
					{"Tachi do Vento", {{EStat::Damage, 13}, {EStat::Posture, 16}, {EStat::Speed, 8}}},
					{"Katana Carmesim", {{EStat::Damage, 17}, {EStat::Posture, 14}}},
					{"Nodachi Celeste", {{EStat::Damage, 21}, {EStat::Posture, 19}, {EStat::Speed, -10}}},
				},
				{
					{"Kimono Remendado", {{EStat::Health, 10}, {EStat::Defense, 2}}},
					{"Haori de Seda", {{EStat::Health, 20}, {EStat::Defense, 4}}},
					{"Dō Laqueado", {{EStat::Health, 30}, {EStat::Defense, 7}}},
					{"Ō-yoroi Vermelho", {{EStat::Health, 45}, {EStat::Defense, 10}}},
				},
				{
					{"Omamori Simples", {{EStat::SpiritGain, 10}, {EStat::Deflect, 10}}},
					{"Talismã de Jade", {{EStat::SpiritGain, 20}, {EStat::Deflect, 15}}},
					{"Contas de Prece", {{EStat::SpiritGain, 15}, {EStat::Deflect, 25}}},
					{"Selo do Dragão", {{EStat::SpiritGain, 30}, {EStat::Deflect, 20}}},
				},
			}};
			return Table[static_cast<size_t>(Slot)];
		}

		struct FRange
		{
			double Min, Max;
		};

		// Na ordem de EStat.
		constexpr FRange AffixRange[StatCount] = {
			{4, 10}, {5, 12}, {8, 18}, {2, 5}, {3, 7}, {3, 7}, {15, 30}, {1, 2.5}, {8, 18}, {10, 22}, {4, 10}, {10, 25}, {8, 18}};

		struct FUniqueDef
		{
			EUnique Id;
			ESlot Slot;
			const char* Name;
			std::vector<FAffix> Base;
			std::vector<EStat> Affixes;
		};

		const std::array<FUniqueDef, WorldCount>& UniqueDefs()
		{
			static const std::array<FUniqueDef, WorldCount> Table = {{
				{EUnique::Feather, ESlot::Amulet, "Pena do Passarinho", {{EStat::SpiritGain, 25}, {EStat::Deflect, 25}}, {EStat::Speed, EStat::Crit}},
				{EUnique::Sail, ESlot::Armor, "Vela da Mãe", {{EStat::Health, 55}, {EStat::Defense, 9}}, {EStat::Health, EStat::PostureResist}},
				{EUnique::Mirror, ESlot::Amulet, "Espelho da Verdade", {{EStat::SpiritGain, 20}, {EStat::Deflect, 40}}, {EStat::Posture, EStat::Deflect}},
				{EUnique::Rosary, ESlot::Armor, "Rosário da Oração", {{EStat::Health, 40}, {EStat::Defense, 12}}, {EStat::Healing, EStat::SpiritGain}},
				{EUnique::Shadow, ESlot::Katana, "Lâmina da Sombra", {{EStat::Damage, 24}, {EStat::Posture, 20}}, {EStat::Damage, EStat::CritDamage, EStat::LifeSteal}},
			}};
			return Table;
		}

		void Gain(double& Value, double Amount) { Value = std::min(100.0, Value + Amount); }

		void BreakPlayer(FPlayer& Player)
		{
			Player.State = EPlayerState::Broken;
			Player.Posture = Player.MaxPosture;
		}

		void HurtPlayer(FPlayer& Player, const FStats& Stats, double Damage, double PostureDamage)
		{
			Player.Health -= Damage * (1.0 - Stats.Defense / 100.0);
			Gain(Player.Domain, 4.0);
			Player.Posture = std::min(Player.MaxPosture, Player.Posture + PostureDamage * (1.0 - Stats.PostureResist / 100.0));
			if (Stats.Has(EUnique::Sail) && !Player.bSailUsed && Player.Health > 0.0 && Player.Health < Player.MaxHealth * 0.25)
			{
				Player.bSailUsed = true;
				Player.Health += Player.MaxHealth * 0.4;
			}
			if (Player.Health <= 0.0)
			{
				Player.Health = 0.0;
				Player.State = EPlayerState::Dead;
			}
			else if (Player.Posture >= Player.MaxPosture)
			{
				BreakPlayer(Player);
			}
			else if (Player.State != EPlayerState::Broken)
			{
				Player.State = EPlayerState::Stagger;
			}
		}

		void BreakEnemy(FEnemy& Enemy)
		{
			Enemy.State = EEnemyState::Broken;
			Enemy.Posture = Enemy.MaxPosture;
		}

		EHitResult Deathblow(FPlayer& Player, FEnemy& Enemy, const FStats& Stats)
		{
			--Enemy.Lives;
			Gain(Player.Spirit, 12.0 * Stats.SpiritGain);
			Gain(Player.Domain, 15.0);
			if (Enemy.Lives > 0)
			{
				Enemy.Health = Enemy.MaxHealth;
				Enemy.Posture = 0.0;
				Enemy.State = EEnemyState::Stagger;
				return EHitResult::Revived;
			}
			Enemy.State = EEnemyState::Dead;
			return EHitResult::Killed;
		}
	}

	double FMulberry32::operator()()
	{
		State += 0x6D2B79F5u;
		uint32_t T = (State ^ (State >> 15)) * (1u | State);
		T = (T + (T ^ (T >> 7)) * (61u | T)) ^ T;
		return static_cast<double>(T ^ (T >> 14)) / 4294967296.0;
	}

	double Rand(const FRandom& Random, double Min, double Max) { return Min + Random() * (Max - Min); }

	// ---------- itens ----------
	int32_t WorldTier(int32_t World, int32_t Cycle) { return World + Cycle * WorldCount; }

	FItem MakeItem(int32_t Id, ESlot Slot, ERarity Rarity, int32_t Tier, const FRandom& Random, int32_t ForcedBase)
	{
		const std::vector<FBase>& Options = Bases(Slot);
		const int32_t Last = static_cast<int32_t>(Options.size()) - 1;
		const double Rar = static_cast<double>(Rarity);
		const int32_t Choice = ForcedBase >= 0
			? std::min(ForcedBase, Last)
			: std::min(Last, RandInt(Random, 0.0, std::min(static_cast<double>(Options.size()), 1.2 + Tier * 0.8 + Rar * 0.7)));
		const FBase& Model = Options[static_cast<size_t>(Choice)];

		FItem Item;
		Item.Id = Id;
		Item.Slot = Slot;
		Item.Name = Model.Name;
		Item.Rarity = Rarity;
		Item.Tier = Tier;
		const double Scale = (1.0 + Tier * 0.25) * (1.0 + Rar * 0.12);
		for (const FAffix& Stat : Model.Stats)
		{
			Item.Base[Idx(Stat.Stat)] = Round1(Stat.Value * (Stat.Stat == EStat::Speed ? 1.0 : Scale));
		}

		constexpr size_t AffixCount[] = {0, 1, 2, 3, 3};
		const size_t Wanted = AffixCount[static_cast<size_t>(Rarity)];
		for (int32_t Try = 0; Item.Affixes.size() < Wanted && Try < 50; ++Try)
		{
			const int32_t Pick = RandInt(Random, 0.0, StatCount);
			const EStat Stat = static_cast<EStat>(Pick);
			const bool bRepeated = std::any_of(Item.Affixes.begin(), Item.Affixes.end(), [Stat](const FAffix& A) { return A.Stat == Stat; });
			if (bRepeated)
			{
				continue;
			}
			const FRange& Range = AffixRange[Pick];
			Item.Affixes.push_back({Stat, Round1(Rand(Random, Range.Min, Range.Max) * (1.0 + Rar * 0.35) * (1.0 + Tier * 0.2))});
		}
		return Item;
	}

	FItem MakeUnique(int32_t Id, int32_t World, int32_t Tier)
	{
		const FUniqueDef& Def = UniqueDefs()[static_cast<size_t>(World)];
		FItem Item;
		Item.Id = Id;
		Item.Slot = Def.Slot;
		Item.Name = Def.Name;
		Item.Rarity = ERarity::Relic;
		Item.Tier = Tier;
		Item.Unique = Def.Id;
		for (const FAffix& Stat : Def.Base)
		{
			Item.Base[Idx(Stat.Stat)] = Round1(Stat.Value * (1.0 + Tier * 0.25));
		}
		for (const EStat Stat : Def.Affixes)
		{
			Item.Affixes.push_back({Stat, Round1(AffixRange[Idx(Stat)].Max * 1.6 * (1.0 + Tier * 0.2))});
		}
		return Item;
	}

	ERarity RollRarity(int32_t Bonus, int32_t Tier, const FRandom& Random)
	{
		const double Roll = Random() * 100.0;
		const double Legendary = 1.0 + Tier * 0.6 + Bonus * 3.0;
		const double Epic = Legendary + 6.0 + Tier * 1.5 + Bonus * 7.0;
		const double Rare = Epic + 22.0 + Tier * 2.0 + Bonus * 10.0;
		return Roll < Legendary ? ERarity::Legendary : Roll < Epic ? ERarity::Epic : Roll < Rare ? ERarity::Rare : ERarity::Common;
	}

	FCost UpgradeCost(const FItem& Item)
	{
		const int32_t Rar = static_cast<int32_t>(Item.Rarity);
		return {RoundInt(40.0 * (Item.Level + 1) * (1.0 + Rar * 0.6) * (1.0 + Item.Tier * 0.3)), Item.Level + 1 + Rar, static_cast<EMaterial>(Item.Slot)};
	}

	FCost SalvageValue(const FItem& Item)
	{
		const int32_t Rar = static_cast<int32_t>(Item.Rarity);
		return {10 * (1 + Rar) * (1 + Item.Tier), 1 + Rar * 2 + Item.Level / 2, static_cast<EMaterial>(Item.Slot)};
	}

	int32_t ItemPower(const FItem& Item)
	{
		const double LevelScale = 1.0 + 0.1 * Item.Level;
		double Power = 0.0;
		for (size_t Stat = 0; Stat < Item.Base.size(); ++Stat)
		{
			const EStat Id = static_cast<EStat>(Stat);
			const double Weight = Id == EStat::Damage || Id == EStat::Defense ? 3.0 : Id == EStat::Posture ? 1.5 : Id == EStat::Health ? 0.6 : 1.0;
			Power += Item.Base[Stat] * LevelScale * Weight;
		}
		for (const FAffix& Affix : Item.Affixes)
		{
			Power += Affix.Value * LevelScale * 1.2;
		}
		return RoundInt(Power * (Item.Unique != EUnique::None ? 1.3 : 1.0));
	}

	// ---------- atributos ----------
	FStats CalcStats(const std::vector<FItem>& Equipped)
	{
		// Dano e postura: o valor da peça é fixo; o do atributo extra é percentual.
		double FlatDamage = 0.0, FlatPosture = 0.0;
		FStatArray Sum{};
		Sum[Idx(EStat::Health)] = 100.0;
		Sum[Idx(EStat::Crit)] = 5.0;
		Sum[Idx(EStat::CritDamage)] = 50.0;

		FStats Out;
		for (const FItem& Item : Equipped)
		{
			const double LevelScale = 1.0 + 0.1 * Item.Level;
			for (size_t Stat = 0; Stat < Item.Base.size(); ++Stat)
			{
				double& Target = Stat == Idx(EStat::Damage) ? FlatDamage : Stat == Idx(EStat::Posture) ? FlatPosture : Sum[Stat];
				Target += Item.Base[Stat] * LevelScale;
			}
			for (const FAffix& Affix : Item.Affixes)
			{
				Sum[Idx(Affix.Stat)] += Affix.Value * LevelScale;
			}
			if (Item.Unique != EUnique::None)
			{
				Out.Uniques[static_cast<size_t>(Item.Unique)] = true;
			}
		}
		if (FlatDamage == 0.0)
		{
			FlatDamage = FlatPosture = 8.0;
		}

		Out.Damage = FlatDamage * (1.0 + Sum[Idx(EStat::Damage)] / 100.0);
		Out.Posture = FlatPosture * (1.0 + Sum[Idx(EStat::Posture)] / 100.0);
		Out.MaxHealth = RoundInt(Sum[Idx(EStat::Health)]);
		Out.Defense = std::min(60.0, Sum[Idx(EStat::Defense)]);
		Out.AttackSpeed = std::clamp(1.0 + Sum[Idx(EStat::Speed)] / 100.0, 0.7, 1.6);
		Out.Crit = std::min(75.0, Sum[Idx(EStat::Crit)]);
		Out.CritDamage = Sum[Idx(EStat::CritDamage)];
		Out.LifeSteal = Sum[Idx(EStat::LifeSteal)];
		Out.SpiritGain = 1.0 + Sum[Idx(EStat::SpiritGain)] / 100.0;
		Out.DeflectWindow = 0.2 + Sum[Idx(EStat::Deflect)] / 1000.0;
		Out.PostureResist = std::min(60.0, Sum[Idx(EStat::PostureResist)]);
		Out.Coins = Sum[Idx(EStat::Coins)];
		Out.Healing = Sum[Idx(EStat::Healing)];
		return Out;
	}

	// ---------- golpes ----------
	const FMove& GetMove(EMove Move)
	{
		// Duração, acertos {tempo, dano, postura}, avanço, alcance, arco, invulnerável, imbloqueável.
		static const std::array<FMove, static_cast<size_t>(EMove::Count)> Table = {{
			{0.32, {{0.12, 1, 1}}, 5},
			{0.30, {{0.11, 1, 1}}, 4},
			{0.32, {{0.12, 1.1, 1.1}}, 4},
			{0.50, {{0.20, 1.9, 1.8}}, 12, 3.3, 0.45},
			{0.46, {{0.12, 0, 0}}, 8, 3}, // dano e postura dependem da carga
			{0.40, {{0.12, 1.5, 1.4}}, 17, 3, 0.15, 0.18},
			{0.34, {{0.09, 1.6, 2.6}}, 8, 2.7, 0.15, 0, true},
			{9.00, {}},
			{0.28, {}},
			{0.55, {{0.16, 1.3, 1.2}, {0.36, 1.3, 1.2}}, 0, 3.4, -1},
			{0.85, {{0.62, 2.4, 2.5}}, 0, 3.6, -1, 0.65},
			{0.95, {{0.12, 1.2, 1.2}, {0.42, 1.2, 1.2}, {0.72, 1.6, 1.7}}, 0, 3.1, 0.1},
			{0.95, {{0.62, 3.4, 4.2}}, 0, 4.4, 0.15, 0, true},
			{0.65, {}},
			{1.25, {{0.15, 0.9, 1}, {0.3, 0.9, 1}, {0.45, 0.9, 1}, {0.6, 0.9, 1}, {0.75, 0.9, 1}, {0.95, 1.7, 2.2}}, 0, 3.6, -1, 1.3, true},
		}};
		return Table[static_cast<size_t>(Move)];
	}

	const std::array<FArt, 6>& GetArts()
	{
		static const std::array<FArt, 6> Table = {{
			{"Redemoinho", "旋", 30, EMove::Spin, -1},
			{"Voo do Passarinho", "翔", 35, EMove::Leap, 0},
			{"Ondas do Mar", "波", 40, EMove::Wave, 1},
			{"Corte da Verdade", "真", 50, EMove::Truth, 2},
			{"Prece da Lâmina", "祈", 35, EMove::Pray, 3},
			{"Mil Sombras", "影", 70, EMove::Flurry, 4},
		}};
		return Table;
	}

	// ---------- inimigos ----------
	const FEnemyKind& GetEnemyKind(EEnemy Kind)
	{
		static const std::array<FEnemyKind, static_cast<size_t>(EEnemy::Count)> Table = {{
			{"Rōnin", 60, 60, 3.6, 1.5, 0.35, 0.15, 2, 14, 1.0, 1, 12, 0.14, false},
			{"Arqueiro", 34, 30, 3.4, 2.6, 0.1, 0.0, 1, 10, 0.95, 1, 9, 0.1, false},
			{"Guarda Pesado", 150, 120, 2.7, 2.1, 0.2, 0.4, 2, 24, 1.3, 1, 30, 0.4, true},
			{"Guardião das Profundezas", 240, 170, 3.4, 1.2, 0.45, 0.35, 3, 24, 1.5, 1, 120, 1.0, true},
			{"Chefe", 260, 160, 4.0, 0.95, 0.5, 0.3, 3, 22, 1.45, 2, 220, 1.0, true},
		}};
		return Table[static_cast<size_t>(Kind)];
	}

	FEnemy MakeEnemy(EEnemy Kind, int32_t Tier, int32_t ArenaWave, double BlockOverride)
	{
		const FEnemyKind& Def = GetEnemyKind(Kind);
		FEnemy Enemy;
		Enemy.Kind = Kind;
		Enemy.MaxHealth = Enemy.Health = Def.Health * (1.0 + 0.35 * Tier + 0.1 * ArenaWave);
		Enemy.MaxPosture = Def.Posture * (1.0 + Tier * 0.18);
		Enemy.Damage = Def.Damage * (1.0 + 0.22 * Tier);
		Enemy.Block = BlockOverride >= 0.0 ? BlockOverride : Def.Block;
		Enemy.Lives = Def.Lives;
		return Enemy;
	}

	// ---------- combate ----------
	EStrikeResult ResolveEnemyStrike(FPlayer& Player, FEnemy& Enemy, const FStats& Stats, const FStrikeContext& Context)
	{
		if (Context.Attack == EAttack::Sweep)
		{
			if (Context.PlayerHeight > 0.5)
			{
				Gain(Player.Spirit, 6.0 * Stats.SpiritGain);
				return EStrikeResult::Jumped;
			}
			HurtPlayer(Player, Stats, Enemy.Damage * 1.6, 25.0);
			return EStrikeResult::Hurt;
		}

		const bool bCanGuard = Player.State == EPlayerState::Idle || Player.State == EPlayerState::Charge;
		if (Context.bMirrorDomain || (bCanGuard && Context.SinceGuardPress < Stats.DeflectWindow))
		{
			Enemy.Posture += Enemy.Kind == EEnemy::Boss ? 24.0 : 26.0;
			Player.Posture = std::min(Player.MaxPosture, Player.Posture + 3.0);
			Gain(Player.Spirit, 8.0 * Stats.SpiritGain);
			if (Player.State == EPlayerState::Charge)
			{
				Player.State = EPlayerState::Idle;
			}
			if (Stats.Has(EUnique::Mirror))
			{
				ResolveHit(Player, Enemy, Stats, Enemy.Damage * 0.6, 8.0, {ESource::Mirror, true, true}, [] { return 0.0; });
			}
			Gain(Player.Domain, 12.0);
			// O reflexo do Espelho pode já ter derrubado ou matado o inimigo.
			if (Enemy.Posture >= Enemy.MaxPosture && Enemy.State != EEnemyState::Dead)
			{
				BreakEnemy(Enemy);
			}
			return EStrikeResult::Deflected;
		}

		if (bCanGuard && Context.bGuarding)
		{
			Player.Posture += Enemy.Damage * 1.05 * (1.0 - Stats.PostureResist / 100.0);
			Enemy.Posture += 4.0;
			Gain(Player.Spirit, 1.0);
			if (Player.Posture >= Player.MaxPosture)
			{
				BreakPlayer(Player);
			}
			return EStrikeResult::Blocked;
		}

		HurtPlayer(Player, Stats, Enemy.Damage, Enemy.Damage * 0.6);
		return EStrikeResult::Hurt;
	}

	EHitResult ResolveHit(FPlayer& Player, FEnemy& Enemy, const FStats& Stats, double Damage, double PostureDamage, const FHitContext& Context, const FRandom& Random)
	{
		if (Enemy.State == EEnemyState::Dead)
		{
			return EHitResult::Ignored;
		}
		if (Enemy.State == EEnemyState::Broken)
		{
			return Context.Source == ESource::Sword ? Deathblow(Player, Enemy, Stats) : EHitResult::Ignored;
		}

		const bool bReady = Enemy.State == EEnemyState::Idle || Enemy.State == EEnemyState::Recover || Enemy.State == EEnemyState::BlockStun || Enemy.State == EEnemyState::Aim;
		const bool bCanBlock = !Context.bUnblockable && Context.bEnemyFacingPlayer && (bReady || (Enemy.Recent >= 3 && Enemy.State == EEnemyState::Stagger));
		const bool bBlocked = bCanBlock && (Random() < Enemy.Block || Enemy.Recent >= 3);
		if (bBlocked)
		{
			Enemy.Posture += PostureDamage * 0.9;
			Enemy.Recent = std::max(0, Enemy.Recent - 1);
			Enemy.State = EEnemyState::BlockStun;
			Gain(Player.Spirit, 1.0);
			if (Enemy.Kind == EEnemy::Boss && Random() < 0.35)
			{
				Enemy.bRetaliate = true;
			}
		}
		else
		{
			Enemy.Health -= Damage;
			Enemy.Posture += PostureDamage * 0.6;
			++Enemy.Recent;
			Gain(Player.Spirit, 3.0 * Stats.SpiritGain);
			if (Context.Source != ESource::Domain)
			{
				Gain(Player.Domain, 2.0);
			}
			if (Stats.LifeSteal > 0.0 && Context.Source == ESource::Sword)
			{
				Player.Health = std::min(Player.MaxHealth, Player.Health + Damage * Stats.LifeSteal / 100.0);
			}
			const bool bHoldsStance = GetEnemyKind(Enemy.Kind).bArmored && Enemy.State == EEnemyState::Windup;
			if (!bHoldsStance && Enemy.State != EEnemyState::Strike)
			{
				Enemy.State = EEnemyState::Stagger;
			}
		}

		if (Enemy.Health <= 0.0)
		{
			Enemy.Health = 0.0;
			if (Enemy.Lives <= 1)
			{
				return Deathblow(Player, Enemy, Stats);
			}
			BreakEnemy(Enemy);
			return EHitResult::Broken;
		}
		if (Enemy.Posture >= Enemy.MaxPosture)
		{
			BreakEnemy(Enemy);
			return EHitResult::Broken;
		}
		return bBlocked ? EHitResult::Blocked : EHitResult::Hurt;
	}

	// ---------- masmorras ----------
	bool FDungeon::IsSolid(double X, double Z) const
	{
		const int32_t I = static_cast<int32_t>(std::floor(X / CellSize + Size / 2));
		const int32_t J = static_cast<int32_t>(std::floor(Z / CellSize + Size / 2));
		return I < 0 || J < 0 || I >= Size || J >= Size || Floor[static_cast<size_t>(J * Size + I)] == 0;
	}

	FDungeon GenerateDungeon(uint32_t Seed)
	{
		constexpr int32_t Size = FDungeon::Size;
		constexpr int32_t RoomCount = 8;
		const FRandom Random = FMulberry32(Seed);
		FDungeon Dungeon;
		std::vector<FRoom>& Rooms = Dungeon.Rooms;

		const auto Carve = [&Dungeon](int32_t XA, int32_t ZA, int32_t XB, int32_t ZB)
		{
			for (int32_t J = std::max(1, std::min(ZA, ZB)); J <= std::min(Size - 2, std::max(ZA, ZB)); ++J)
			{
				for (int32_t I = std::max(1, std::min(XA, XB)); I <= std::min(Size - 2, std::max(XA, XB)); ++I)
				{
					Dungeon.Floor[static_cast<size_t>(J * Size + I)] = 1;
				}
			}
		};

		const int32_t StartX = Size / 2, StartZ = Size - 8;
		Rooms.push_back({StartX - 3, StartZ - 3, StartX + 3, StartZ + 3, StartX, StartZ});

		constexpr int32_t Directions[4][2] = {{0, -1}, {0, -1}, {1, 0}, {-1, 0}};
		for (int32_t K = 1; K < RoomCount; ++K)
		{
			const bool bLast = K == RoomCount - 1;
			for (int32_t Try = 0; Try < 40; ++Try)
			{
				const int32_t Back = RandInt(Random, 0, 2);
				const FRoom From = Rooms[static_cast<size_t>(std::max(0, static_cast<int32_t>(Rooms.size()) - 1 - Back))];
				const int32_t HalfW = bLast ? 6 : RandInt(Random, 3, 5);
				const int32_t HalfH = bLast ? 6 : RandInt(Random, 3, 5);
				const int32_t* Dir = Directions[RandInt(Random, 0, 4)];
				const int32_t Distance = RandInt(Random, 10, 14);
				const int32_t X = From.CenterX + Dir[0] * Distance, Z = From.CenterZ + Dir[1] * Distance;
				const FRoom Room{X - HalfW, Z - HalfH, X + HalfW, Z + HalfH, X, Z};
				const bool bOutside = Room.X0 < 2 || Room.Z0 < 2 || Room.X1 > Size - 3 || Room.Z1 > Size - 3;
				const bool bOverlaps = std::any_of(Rooms.begin(), Rooms.end(), [&Room](const FRoom& Other)
				{
					return Room.X0 - 2 < Other.X1 && Room.X1 + 2 > Other.X0 && Room.Z0 - 2 < Other.Z1 && Room.Z1 + 2 > Other.Z0;
				});
				if (bOutside || bOverlaps)
				{
					continue;
				}
				Rooms.push_back(Room);
				Carve(From.CenterX, From.CenterZ, From.CenterX + 1, Z);
				Carve(From.CenterX, Z, X, Z + 1);
				break;
			}
		}
		for (const FRoom& Room : Rooms)
		{
			Carve(Room.X0, Room.Z0, Room.X1, Room.Z1);
		}
		return Dungeon;
	}
}
