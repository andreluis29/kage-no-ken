// Mesmas contas de original.js, feitas com as regras em C++.
#include "../Source/KageNoKen/Core/KageRules.h"

#include <cmath>
#include <cstdio>

using namespace Kage;

static const char* SlotNames[] = {"katana", "armadura", "amuleto"};
static const char* StatNames[] = {"dmg", "post", "hp", "def", "spd", "crit", "critDmg", "ls", "spReg", "defl", "pres", "coin", "heal"};

static void PrintItem(const FItem& I)
{
	std::printf("item %s %d %d %d %d \"%s\"", SlotNames[int(I.Slot)], int(I.Rarity), I.Tier, I.Level, int(I.Unique), I.Name.c_str());
	for (double V : I.Base) std::printf(" %.6f", V);
	std::printf(" | ");
	for (size_t K = 0; K < I.Affixes.size(); ++K) std::printf("%s%s=%.6f", K ? " " : "", StatNames[int(I.Affixes[K].Stat)], I.Affixes[K].Value);
	const FCost U = UpgradeCost(I), S = SalvageValue(I);
	std::printf(" | %d %d %d %d %d\n", U.Coins, U.Materials, S.Coins, S.Materials, ItemPower(I));
}

int main()
{
	for (int Seed = 1; Seed <= 3000; ++Seed)
	{
		const int World = Seed % 5, Tier = Seed % 13;
		const FRandom Random = FMulberry32(uint32_t(Seed));
		std::vector<FItem> Made;
		for (int K = 0; K < SlotCount; ++K)
		{
			FItem Item = (Seed + K) % 7 == 0 ? MakeUnique(K + 1, (Seed + K) % 5, Tier) : MakeItem(K + 1, ESlot(K), ERarity(Seed % 5), Tier, Random);
			Item.Level = (Seed + K) % 11;
			PrintItem(Item);
			Made.push_back(Item);
		}
		// Uma peça por espaço: a última criada ocupa o lugar.
		std::vector<FItem> Equipped;
		for (int Slot = 0; Slot < SlotCount; ++Slot)
			for (int K = SlotCount - 1; K >= 0; --K)
				if (int(Made[size_t(K)].Slot) == Slot) { Equipped.push_back(Made[size_t(K)]); break; }
		const FStats S = CalcStats(Equipped);
		std::printf("stats");
		for (double V : {S.Damage, S.Posture, S.MaxHealth, S.Defense, S.AttackSpeed, S.Crit, S.CritDamage, S.LifeSteal, S.SpiritGain, S.DeflectWindow, S.PostureResist, S.Coins, S.Healing}) std::printf(" %.6f", V);
		std::printf(" ");
		for (int U = 1; U <= 5; ++U) std::printf("%d", int(S.Has(EUnique(U))));
		std::printf("\nrar %d\n", int(RollRarity(Seed % 3, World, Random)));

		FEnemy E = MakeEnemy(EEnemy(Seed % 5), World);
		FPlayer P;
		P.Health = P.MaxHealth = S.MaxHealth;
		FMulberry32 Rnd(uint32_t(Seed) * 7919u);
		for (int Step = 0; Step < 12; ++Step)
		{
			const double A = Rnd(), B = Rnd(), C = Rnd(), D = Rnd();
			const bool bOpen = E.State != EEnemyState::Dead && E.State != EEnemyState::Broken;
			if (P.State != EPlayerState::Dead) P.State = EPlayerState(int(B * 3));
			if (A < 0.5)
			{
				if (bOpen)
				{
					if (P.State == EPlayerState::Dead) continue;
					E.State = EEnemyState::Strike;
					ResolveEnemyStrike(P, E, S, {C < 0.25 ? EAttack::Sweep : EAttack::Slash, D < 0.4 ? 1.0 : 0.0, D > 0.3, 10.0 - (10.0 - D * 0.5), false});
				}
			}
			else
			{
				if (bOpen) E.State = EEnemyState(int(C * 7));
				ResolveHit(P, E, S, S.Damage * (1 + B * 2), S.Posture * (1 + C), {ESource(int(D * 4)), B > 0.8, D >= 0.3}, Random);
			}
			std::printf("turn %d %.6f %.6f %.6f %.6f %d %.6f %.6f %d %d %d %d\n", Step, P.Health, P.Posture, P.Spirit, P.Domain, int(P.State), E.Health, E.Posture, E.Lives, E.Recent, int(E.State), int(E.bRetaliate));
		}
	}
	for (uint32_t Seed = 0; Seed < 1000; ++Seed)
	{
		const FDungeon Dungeon = GenerateDungeon(Seed * 104729u);
		uint32_t Hash = 0;
		for (uint8_t Cell : Dungeon.Floor) Hash = Hash * 31u + Cell;
		std::printf("dungeon %u", Hash);
		for (const FRoom& R : Dungeon.Rooms) std::printf(" %d,%d,%d,%d", R.X0, R.Z0, R.X1, R.Z1);
		std::printf("\n");
	}
	for (int K = 0; K < int(EMove::Count); ++K)
	{
		const FMove& M = GetMove(EMove(K));
		std::printf("move %.6f %.6f %.6f %.6f %.6f %d ", M.Duration, M.Lunge, M.Range, M.Arc, M.Invulnerable, int(M.bUnblockable));
		for (size_t H = 0; H < M.Hits.size(); ++H) std::printf("%s%.6f %.6f %.6f", H ? " " : "", M.Hits[H].Time, M.Hits[H].Damage, M.Hits[H].Posture);
		std::printf("\n");
	}
	for (const FArt& A : GetArts()) std::printf("art %s %s %d %d %d\n", A.Name, A.Kanji, A.Cost, int(A.Move), A.UnlockWorld);
	for (int K = 0; K < int(EEnemy::Count); ++K)
	{
		const FEnemyKind& D = GetEnemyKind(EEnemy(K));
		std::printf("kind %s", D.Name);
		for (double V : {D.Health, D.Posture, D.Speed, D.Cooldown, D.Block, D.Perilous, double(D.Combo), D.Damage, D.Scale, double(D.Lives), double(D.Coins), D.Drop}) std::printf(" %.6f", V);
		std::printf(" %d\n", int(D.bArmored));
	}
}
