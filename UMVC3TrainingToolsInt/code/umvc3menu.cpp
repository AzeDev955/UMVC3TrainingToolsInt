#include "umvc3menu.h"
#include <iostream>
//#include "proc.h"
//#include "gui.h"
#include <Windows.h>
#include <TlHelp32.h>
#include <vector>
#include <chrono>
//#include "..\utils\addr.h"
#include <thread>
#include <stdio.h>
#include <stdlib.h>
#include <commdlg.h>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <ctime>
#include "umvc3utils.h"
#include "TrainingTeamEditor.h"
#include "TrainingPad.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <optional>
#include <string_view>


//Gotta port these to safer internal commands.

//Should speak for itself.
bool CheckTheMode()
{
	const auto settings = *reinterpret_cast<const uintptr_t*>(_addr(0x140d50e58));
	int mode = 0;
	SIZE_T bytes = 0;
	// The game can free the settings object while the tool window thread is polling it.
	if (!settings || !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(settings + 0x34c),
		&mode, sizeof(mode), &bytes) || bytes != sizeof(mode))
	{
		sBattleSetting = 0;
		return false;
	}

	sBattleSetting = settings;
	GameMode = mode;
	return mode == 5;
}

void CheckIfInMatch()
{

	if (Player1CharNodeTree == 0 && Player2CharNodeTree == 0)
	{
		InMatch = false;
	}
	else
	{
		InMatch = true;
	}
}

//Gets the Pointers to the Tables needed for everything else.
void GetMainPointers()
{

	ThreeManager = ((sMvc3Manager * (__fastcall*)())_addr(0x140001af0))();
	if (GameMode == 5)
	{

		//Reads The Needed Pointers.
		gSound = *(uint64_t*)_addr(0x140d533e0);
		sAction = *(uint64_t*)_addr(0x140d47e68);
		sBattleSetting = *(uint64_t*)_addr(0x140d50e58);

		team1ptr = sAction + 0x350;
		team2ptr = sAction + 0x610;

		//Gets better Pointers.
		sCharacter = *(uint64_t*)_addr(0x140D44A70);
		if (sCharacter) {
			Player1CharNodeTree = *(uint64_t*)_addr(sCharacter + 0x58);
			Player2CharNodeTree = *(uint64_t*)_addr(sCharacter + 0x328);
		}

		//Gets Even More Pointers.
		if (sAction) {
			Player1TeamTable = *(uint64_t*)_addr(sAction + 0x350);
			Player2TeamTable = *(uint64_t*)_addr(sAction + 0x610);
		}
		sGameConfig = *(uint64_t*)_addr(0x140D50F88);
		PointerToGameSpeedA = *(uint64_t*)_addr(0x140E177e8);

	}
}

//Gets the active characters based on the Table Pointers.
void GetCharacterIDs()
{
	if (GameMode == 5 && sBattleSetting)
	{
		P1Character1ID = *((int*)(sBattleSetting + 0x44));
		P1Character2ID = *((int*)(sBattleSetting + 0x44 + 0x58));
		P1Character3ID = *((int*)(sBattleSetting + 0x44 + 0x58 + 0x58));
		P2Character1ID = *((int*)(sBattleSetting + 0x44 + 0x58 + 0x58 + 0x58));
		P2Character2ID = *((int*)(sBattleSetting + 0x44 + 0x58 + 0x58 + 0x58 + 0x58));
		P2Character3ID = *((int*)(sBattleSetting + 0x44 + 0x58 + 0x58 + 0x58 + 0x58 + 0x58));

	}
}

//Gets the Active Player pointers.
void GetPlayerData()
{
	if (GameMode == 5)
	{
		if (Player1CharNodeTree && Player2CharNodeTree)
		{
			uint64_t TempA = *(uint64_t*)_addr(Player1CharNodeTree + 0x10);
			uint64_t TempB = *(uint64_t*)_addr(Player2CharNodeTree + 0x10);
			if (TempA && TempB) {
				P1Character1Data = *(uint64_t*)_addr(Player1CharNodeTree + 0x8);
				P1Character2Data = *(uint64_t*)_addr(TempA + 0x8);
				P1Character3Data = *(uint64_t*)_addr(P1Character2Data + 0x18);

				P2Character1Data = *(uint64_t*)_addr(Player2CharNodeTree + 0x8);
				P2Character2Data = *(uint64_t*)_addr(TempB + 0x8);
				P2Character3Data = *(uint64_t*)_addr(P2Character2Data + 0x18);

				Player1ActiveCharacter = *(uint64_t*)_addr(Player1TeamTable + 0x48);
				Player2ActiveCharacter = *(uint64_t*)_addr(Player2TeamTable + 0x48);
			}
		}

	}
}

//Forces the X Factor Timer to stay at a stupid high time to be unlimited.
void EndlessXFactorUpdate()
{
	GetMainPointers();
	GetPlayerData();
	//float fli = 7000.0;

	//Team1.
	if (EndlessXFactorP1) {
		*(float*)(team1ptr + 0xC0) = 7000.0;

	}
	//Team2.
	if (EndlessXFactorP2)
	{
		*(float*)(team2ptr + 0xC0) = 7000.0;

	}
}

//Checks for valid vtable address at start of struct to hopefully stop crashing/running when input display is either off or not present.
bool InputDisplayValidator()
{

	long long vftaddress = *((long long*)(uBtKeyDisp));
	/*ReadProcessMemory(hProcess, (LPVOID*)(uBtKeyDisp), &vftaddress, sizeof(vftaddress), 0);*/

	if (vftaddress == 5380359088)
	{
		return true;
	}
	else
	{
		return false;
	}
	return false;
}

void LeftSideInputDisplay()
{
	if (MoveInputDisplay == true)
	{
		uint64_t TempA = *(uint64_t*)_addr(0x140E1BC98);
		uint64_t TempB = *(uint64_t*)_addr(TempA + 0x70);
		if (TempA && TempB)
		{
			uint64_t TempC = *(uint64_t*)_addr(TempB + 0x20);
			uint64_t TempD = *(uint64_t*)_addr(TempC + 0x70);
			uint64_t TempE = *(uint64_t*)_addr(TempD);
			uBtKeyDisp = TempD;

			float TempFloat = 0.0;
			float TempFloatTwo = 0.7;
			if (InputDisplayValidator())
			{
				if (TempA == 0 || TempB == 0 || TempC == 0 || uBtKeyDisp == 0)
				{
				}
				else
				{
					//InputDisplayDataPointer stuff.
					TempFloat = 15;

					*(float*)(uBtKeyDisp + 0x70) = TempFloat;

					TempFloat = 15;

					*(float*)(uBtKeyDisp + 0x74) = TempFloat;

					TempFloat = 0;

					*(float*)(uBtKeyDisp + 0x78) = TempFloat;

					*(float*)(uBtKeyDisp + 0x7C) = TempFloat;

					TempFloat = 0.00146484;

					*(float*)(uBtKeyDisp + 0x80) = TempFloat;

					TempFloat = 0.7;

					*(float*)(uBtKeyDisp + 0x84) = TempFloat;

					TempFloat = 0;

					*(float*)(uBtKeyDisp + 0x88) = TempFloat;

					*(float*)(uBtKeyDisp + 0x8C) = TempFloat;

					TempFloat = 0.7;

					*(float*)(uBtKeyDisp + 0x90) = TempFloat;

					TempFloat = 0.00146484;

					*(float*)(uBtKeyDisp + 0x94) = TempFloat;

					TempFloat = 0;

					*(float*)(uBtKeyDisp + 0x98) = TempFloat;

					*(float*)(uBtKeyDisp + 0x9C) = TempFloat;

					//Part Two. This part gets the uBtKeyDispBtn table for scaling purposes. I wonder if I can do this without
					//affecting perforamnce...

					ButtonCount = *((int*)(uBtKeyDisp + 0x50));

					uBtKeyDispBtnTable = *(uint64_t*)_addr(uBtKeyDisp + 0x60);

					uint64_t TempF = uBtKeyDispBtnTable;
					uint64_t TempG = 0;
					for (int v = 0; v < ButtonCount; v++)
					{
						TempG = *(uint64_t*)_addr(TempF);

						*(float*)(TempG + 0x60) = TempFloatTwo;
						*(float*)(TempG + 0x64) = TempFloatTwo;

						TempF = TempF + 0x08;
					}

				}

			}
		}
	}





}

//Sets Individual Character HP on Training Mode restarts.
void SetIndividualCharacterHealth()
{

	//Gets the Max HP Value for the active characters. They are ints instead of floats.
	P1C1MaxHP = *(uint64_t*)_addr((P1Character1Data + 0x154C));
	P1C2MaxHP = *(uint64_t*)_addr((P1Character2Data + 0x154C));
	P1C3MaxHP = *(uint64_t*)_addr((P1Character3Data + 0x154C));
	P2C1MaxHP = *(uint64_t*)_addr((P2Character1Data + 0x154C));
	P2C2MaxHP = *(uint64_t*)_addr((P2Character2Data + 0x154C));
	P2C3MaxHP = *(uint64_t*)_addr((P2Character3Data + 0x154C));


	if (SetIndividualHP == true)
	{



		//P1 Character 1.
		*(float*)(P1Character1Data + 0x1550) = P1C1MaxHP * P1Char1Health;

		//P1 Character 2.
		*(float*)(P1Character2Data + 0x1550) = P1C2MaxHP * P1Char3Health;

		//P1 Character 3.
		*(float*)(P1Character3Data + 0x1550) = P1C3MaxHP * P1Char3Health;

		//P2 Character 1.
		*(float*)(P2Character1Data + 0x1550) = P2C1MaxHP * P2Char1Health;

		//P2 Character 2.
		*(float*)(P2Character2Data + 0x1550) = P2C2MaxHP * P2Char2Health;

		//P2 Character 3.
		*(float*)(P2Character3Data + 0x1550) = P2C3MaxHP * P2Char3Health;

		//Applies the requested values to the characters' red health as well.
		if (AlsoSetRedHealthP1 == true)
		{

			//P1 Character 1.
			*(float*)(P1Character1Data + 0x1558) = P1C1MaxHP * P1Char1Health;

			//P1 Character 2.
			*(float*)(P1Character2Data + 0x1558) = P1C2MaxHP * P1Char3Health;

			//P1 Character 3.
			*(float*)(P1Character3Data + 0x1558) = P1C3MaxHP * P1Char3Health;

		}

		if (AlsoSetRedHealthP2 == true)
		{

			//P2 Character 1.
			*(float*)(P2Character1Data + 0x1558) = P2C1MaxHP * P2Char1Health;

			//P2 Character 2.
			*(float*)(P2Character2Data + 0x1558) = P2C2MaxHP * P2Char2Health;

			//P2 Character 3.
			*(float*)(P2Character3Data + 0x1558) = P2C3MaxHP * P2Char3Health;
		}

	}



}

//Adjusts Frank's level based on the Slider's value.
void ChangeFrankLevel(int FrankLevel)
{
	GetPlayerData();
	GetCharacterIDs();
	//Sets Prestige Points based on level chosen.
	switch (FrankLevel)
	{
	case 1:
		PrestigePoints = 0.0;
		break;
	case 2:
		PrestigePoints = 5.0;
		break;
	case 3:
		PrestigePoints = 20.0;
		break;
	case 4:
		PrestigePoints = 50.0;
		break;
	case 5:
		PrestigePoints = 100.0;
		break;
	default:
		PrestigePoints = 0.0;
		break;

	}

	if (P1Character1ID != 0)
	{
		if (P1Character1ID == 9)
		{
			*(int*)_addr(P1Character1Data + 0x69C4) = FrankLevel;
			*(float*)(P1Character1Data + 0x69DC) = PrestigePoints;

		}

		if (P1Character2ID == 9)
		{
			*(int*)_addr(P1Character2Data + 0x69C4) = FrankLevel;
			*(float*)(P1Character2Data + 0x69DC) = PrestigePoints;

		}

		if (P1Character3ID == 9)
		{
			*(int*)_addr(P1Character3Data + 0x69C4) = FrankLevel;
			*(float*)(P1Character3Data + 0x69DC) = PrestigePoints;

		}

		if (P2Character1ID == 9)
		{
			*(int*)_addr(P2Character1Data + 0x69C4) = FrankLevel;
			*(float*)(P2Character1Data + 0x69DC) = PrestigePoints;

		}

		if (P2Character2ID == 9)
		{
			*(int*)_addr(P2Character2Data + 0x69C4) = FrankLevel;
			*(float*)(P2Character2Data + 0x69DC) = PrestigePoints;

		}

		if (P2Character3ID == 9)
		{
			*(int*)_addr(P2Character3Data + 0x69C4) = FrankLevel;
			*(float*)(P2Character3Data + 0x69DC) = PrestigePoints;

		}
	}




}

//Sets Evidence based on selection.
void ChangeWrightEvidence()
{
	GetPlayerData();
	GetCharacterIDs();

	//Checks Character ID.
	if (P1Character1ID == 23)
	{
		*(int*)_addr(P1Character1Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P1Character1Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P1Character1Data + 0x6920) = WrightEvidenceC;
	}
	if (P1Character2ID == 23)
	{
		*(int*)_addr(P1Character2Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P1Character2Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P1Character2Data + 0x6920) = WrightEvidenceC;
	}
	if (P1Character3ID == 23)
	{
		*(int*)_addr(P1Character3Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P1Character3Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P1Character3Data + 0x6920) = WrightEvidenceC;
	}
	if (P2Character1ID == 23)
	{
		*(int*)_addr(P2Character1Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P2Character1Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P2Character1Data + 0x6920) = WrightEvidenceC;
	}
	if (P2Character2ID == 23)
	{
		*(int*)_addr(P2Character2Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P2Character2Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P2Character2Data + 0x6920) = WrightEvidenceC;
	}
	if (P2Character3ID == 23)
	{
		*(int*)_addr(P2Character3Data + 0x6918) = WrightEvidenceA;
		*(int*)_addr(P2Character3Data + 0x691C) = WrightEvidenceB;
		*(int*)_addr(P2Character3Data + 0x6920) = WrightEvidenceC;
	}

}

int EvidenceNameToID(const char* name)
{

	if (name == "Nothing")
	{
		return -1;
	}
	else if (name == "Photo")
	{
		return 0;
	}
	else if (name == "Watch")
	{
		return 1;
	}
	else if (name == "Vase")
	{
		return 2;
	}
	else if (name == "Folder")
	{
		return 3;
	}
	else if (name == "Phone")
	{
		return 4;
	}
	else if (name == "Knife")
	{
		return 5;
	}
	else if (name == "Sunglasses")
	{
		return 6;
	}
	else if (name == "Beer")
	{
		return 7;
	}
	else if (name == "Bonsai")
	{
		return 8;
	}
	else if (name == "Doll")
	{
		return 9;
	}
	else if (name == "Figurine")
	{
		return 10;
	}
	else if (name == "Plunger")
	{
		return 11;
	}
	else if (name == "Chicken")
	{
		return 12;
	}

	return -1;

}

//Rough version of Turnabout Mode.
void Objection()
{
	int TBOn = 2;
	int TBOff = 0;
	GetPlayerData();
	GetCharacterIDs();

	if (P1Character1ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P1Character1Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P1Character1Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P1Character1Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P1Character1Data + 0x1548) = TBOff;
		}
	}
	if (P1Character2ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P1Character2Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P1Character2Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P1Character2Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P1Character2Data + 0x1548) = TBOff;
		}
	}
	if (P1Character3ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P1Character3Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P1Character3Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P1Character3Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P1Character3Data + 0x1548) = TBOff;
		}
	}
	if (P2Character1ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P2Character1Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P2Character1Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P2Character1Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P2Character1Data + 0x1548) = TBOff;
		}
	}
	if (P2Character2ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P2Character2Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P2Character2Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P2Character2Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P2Character2Data + 0x1548) = TBOff;
		}
	}
	if (P2Character3ID == 23)
	{
		if (Turnabout == true)
		{
			*(FighterInstall*)_addr(P2Character3Data + 0x15F0) = TurnaboutMode;
			*(int*)_addr(P2Character3Data + 0x1548) = TBOn;
		}
		else
		{
			*(FighterInstall*)_addr(P2Character3Data + 0x15F0) = InvestigationMode;
			*(int*)_addr(P2Character3Data + 0x1548) = TBOff;
		}
	}

}

void PopTheBird()
{
	int DPOnA = 1;
	int DPOnB = 0;
	int DPOffA = 0;
	int DPOffB = 16;

	GetPlayerData();
	GetCharacterIDs();

	if (P1Character1ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P1Character1Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P1Character1Data + 0x6930) = DPOnA;
			*(int*)(P1Character1Data + 0x1548) = DPOnA;
			*(int*)(P1Character1Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P1Character1Data + 0x15F0) = EmptyInstall;
			*(int*)(P1Character1Data + 0x6930) = DPOffA;
			*(int*)(P1Character1Data + 0x1548) = DPOffA;
			*(int*)(P1Character1Data + 0x1588) = DPOffB;
		}
	}

	if (P1Character2ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P1Character2Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P1Character2Data + 0x6930) = DPOnA;
			*(int*)(P1Character2Data + 0x1548) = DPOnA;
			*(int*)(P1Character2Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P1Character2Data + 0x15F0) = EmptyInstall;
			*(int*)(P1Character2Data + 0x6930) = DPOffA;
			*(int*)(P1Character2Data + 0x1548) = DPOffA;
			*(int*)(P1Character2Data + 0x1588) = DPOffB;
		}
	}

	if (P1Character3ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P1Character3Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P1Character3Data + 0x6930) = DPOnA;
			*(int*)(P1Character3Data + 0x1548) = DPOnA;
			*(int*)(P1Character3Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P1Character3Data + 0x15F0) = EmptyInstall;
			*(int*)(P1Character3Data + 0x6930) = DPOffA;
			*(int*)(P1Character3Data + 0x1548) = DPOffA;
			*(int*)(P1Character3Data + 0x1588) = DPOffB;
		}
	}

	if (P2Character1ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P2Character1Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P2Character1Data + 0x6930) = DPOnA;
			*(int*)(P2Character1Data + 0x1548) = DPOnA;
			*(int*)(P2Character1Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P2Character1Data + 0x15F0) = EmptyInstall;
			*(int*)(P2Character1Data + 0x6930) = DPOffA;
			*(int*)(P2Character1Data + 0x1548) = DPOffA;
			*(int*)(P2Character1Data + 0x1588) = DPOffB;
		}
	}

	if (P2Character2ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P2Character2Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P2Character2Data + 0x6930) = DPOnA;
			*(int*)(P2Character2Data + 0x1548) = DPOnA;
			*(int*)(P2Character2Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P2Character2Data + 0x15F0) = EmptyInstall;
			*(int*)(P2Character2Data + 0x6930) = DPOffA;
			*(int*)(P2Character2Data + 0x1548) = DPOffA;
			*(int*)(P2Character2Data + 0x1588) = DPOffB;
		}
	}

	if (P2Character3ID == 36)
	{
		if (DarkPhoenix == true)
		{
			*(FighterInstall*)(P2Character3Data + 0x15F0) = DarkPhoenixInstall;
			*(int*)(P2Character3Data + 0x6930) = DPOnA;
			*(int*)(P2Character3Data + 0x1548) = DPOnA;
			*(int*)(P2Character3Data + 0x1588) = DPOnB;

		}
		else
		{
			*(FighterInstall*)(P2Character3Data + 0x15F0) = EmptyInstall;
			*(int*)(P2Character3Data + 0x6930) = DPOffA;
			*(int*)(P2Character3Data + 0x1548) = DPOffA;
			*(int*)(P2Character3Data + 0x1588) = DPOffB;
		}
	}

}

//Adjusts MODOK's level of Understanding.
void ChangeMODOKUnderstanding(int MODOKLOU)
{
	GetPlayerData();
	GetCharacterIDs();

	if (P1Character1ID == 38)
	{

		*((int*)(P1Character1Data + 0x68F0)) = MODOKLOU;
		*((int*)(P1Character1Data + 0x68F4)) = MODOKLOU;
	}

	if (P1Character2ID == 38)
	{
		*((int*)(P1Character2Data + 0x68F0)) = MODOKLOU;
		*((int*)(P1Character2Data + 0x68F4)) = MODOKLOU;
	}

	if (P1Character3ID == 38)
	{
		*((int*)(P1Character3Data + 0x68F0)) = MODOKLOU;
		*((int*)(P1Character3Data + 0x68F4)) = MODOKLOU;
	}

	if (P2Character1ID == 38)
	{
		*((int*)(P2Character1Data + 0x68F0)) = MODOKLOU;
		*((int*)(P2Character1Data + 0x68F4)) = MODOKLOU;
	}

	if (P2Character2ID == 38)
	{
		*((int*)(P2Character2Data + 0x68F0)) = MODOKLOU;
		*((int*)(P2Character2Data + 0x68F4)) = MODOKLOU;
	}

	if (P2Character3ID == 38)
	{
		*((int*)(P2Character3Data + 0x68F0)) = MODOKLOU;
		*((int*)(P2Character3Data + 0x68F4)) = MODOKLOU;
	}

}

//Sets Dormammu Spell Charges.
void SetDormSpellLevels()
{
	GetPlayerData();
	GetCharacterIDs();
	//Sets Both Spell Values.
	if (P1Character1ID == 39)
	{
		*((int*)(P1Character1Data + 0x68F0)) = DormRed;
		*((int*)(P1Character1Data + 0x68F4)) = DormBlue;
	}

	if (P1Character2ID == 39)
	{
		*((int*)(P1Character2Data + 0x68F0)) = DormRed;
		*((int*)(P1Character2Data + 0x68F4)) = DormBlue;
	}

	if (P1Character3ID == 39)
	{
		*((int*)(P1Character3Data + 0x68F0)) = DormRed;
		*((int*)(P1Character3Data + 0x68F4)) = DormBlue;
	}

	if (P2Character1ID == 39)
	{
		*((int*)(P2Character1Data + 0x68F0)) = DormRed;
		*((int*)(P2Character1Data + 0x68F4)) = DormBlue;
	}

	if (P2Character2ID == 39)
	{
		*((int*)(P2Character2Data + 0x68F0)) = DormRed;
		*((int*)(P2Character2Data + 0x68F4)) = DormBlue;
	}

	if (P2Character3ID == 39)
	{
		*((int*)(P2Character3Data + 0x68F0)) = DormRed;
		*((int*)(P2Character3Data + 0x68F4)) = DormBlue;
	}

}

//Sets Infnite Install Time for Several Characters.
void EndlessInstallBoolUpdate()
{
	float flo = 21600.0;
	char FlagA = 0;
	GetMainPointers();
	GetPlayerData();
	GetCharacterIDs();
	//Checks for these characters as these are the ones compatible with this method.
	if (P1Character1ID == 1 || P1Character1ID == 7 || P1Character1ID == 11 || P1Character1ID == 13 || P1Character1ID == 15 || P1Character1ID == 16
		|| P1Character1ID == 17 || P1Character1ID == 20 || P1Character1ID == 21 || P1Character1ID == 22 || P1Character1ID == 23 || P1Character1ID == 24 || P1Character1ID == 28
		|| P1Character1ID == 37 || P1Character1ID == 44)
	{
		FlagA = *((char*)(P1Character1Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P1Character1Data + 0x1600)) = flo;
		}
	}

	//Checks for these characters as these are the ones compatible with this method.
	if (P1Character2ID == 1 || P1Character2ID == 7 || P1Character2ID == 11 || P1Character2ID == 13 || P1Character2ID == 15 || P1Character2ID == 16
		|| P1Character2ID == 17 || P1Character2ID == 20 || P1Character2ID == 21 || P1Character2ID == 22 || P1Character2ID == 23 || P1Character2ID == 24 || P1Character2ID == 28
		|| P1Character2ID == 37 || P1Character2ID == 44)
	{
		FlagA = *((char*)(P1Character2Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P1Character2Data + 0x1600)) = flo;
		}
	}

	//Checks for these characters as these are the ones compatible with this method.
	if (P1Character3ID == 1 || P1Character3ID == 7 || P1Character3ID == 11 || P1Character3ID == 13 || P1Character3ID == 15 || P1Character3ID == 16
		|| P1Character3ID == 17 || P1Character3ID == 20 || P1Character3ID == 21 || P1Character3ID == 22 || P1Character3ID == 23 || P1Character3ID == 24 || P1Character3ID == 28
		|| P1Character3ID == 37 || P1Character3ID == 44)
	{
		FlagA = *((char*)(P1Character3Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P1Character3Data + 0x1600)) = flo;
		}
	}

	//Checks for these characters as these are the ones compatible with this method.
	if (P2Character1ID == 1 || P2Character1ID == 7 || P2Character1ID == 11 || P2Character1ID == 13 || P2Character1ID == 15 || P2Character1ID == 16
		|| P2Character1ID == 17 || P2Character1ID == 20 || P2Character1ID == 21 || P2Character1ID == 22 || P2Character1ID == 23 || P2Character1ID == 24 || P2Character1ID == 28
		|| P2Character1ID == 37 || P2Character1ID == 44)
	{
		FlagA = *((char*)(P2Character1Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P2Character1Data + 0x1600)) = flo;
		}
	}

	//Checks for these characters as these are the ones compatible with this method.
	if (P2Character2ID == 1 || P2Character2ID == 7 || P2Character2ID == 11 || P2Character2ID == 13 || P2Character2ID == 15 || P2Character2ID == 16
		|| P2Character2ID == 17 || P2Character2ID == 20 || P2Character2ID == 21 || P2Character2ID == 22 || P2Character2ID == 23 || P2Character2ID == 24 || P2Character2ID == 28
		|| P2Character2ID == 37 || P2Character2ID == 44)
	{

		FlagA = *((char*)(P2Character2Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P2Character2Data + 0x1600)) = flo;
		}
	}

	//Checks for these characters as these are the ones compatible with this method.
	if (P2Character3ID == 1 || P2Character3ID == 7 || P2Character3ID == 11 || P2Character3ID == 13 || P2Character3ID == 15 || P2Character3ID == 16
		|| P2Character3ID == 17 || P2Character3ID == 20 || P2Character3ID == 21 || P2Character3ID == 22 || P2Character3ID == 23 || P2Character3ID == 24 || P2Character3ID == 28
		|| P2Character3ID == 37 || P2Character3ID == 44)
	{
		FlagA = *((char*)(P2Character3Data + 0x15F8));
		if (FlagA == 17 || FlagA == 16)
		{
			*((float*)(P2Character3Data + 0x1600)) = flo;
		}
	}

}

void SetDeadpoolTeleport()
{
	GetPlayerData();
	GetCharacterIDs();
	if (P1Character1ID == 40)
	{
		*((int*)(P1Character1Data + 0x68F0)) = DeadpoolTeleportCount;

	}

	if (P1Character2ID == 40)
	{
		*((int*)(P1Character2Data + 0x68F0)) = DeadpoolTeleportCount;

	}

	if (P1Character3ID == 40)
	{
		*((int*)(P1Character3Data + 0x68F0)) = DeadpoolTeleportCount;

	}

	if (P2Character1ID == 40)
	{
		*((int*)(P2Character1Data + 0x68F0)) = DeadpoolTeleportCount;

	}

	if (P2Character2ID == 40)
	{
		*((int*)(P2Character2Data + 0x68F0)) = DeadpoolTeleportCount;

	}

	if (P2Character3ID == 40)
	{
		*((int*)(P2Character3Data + 0x68F0)) = DeadpoolTeleportCount;

	}


}

void BreakWeskerGlasses()
{
	GetPlayerData();
	GetCharacterIDs();

	if (P1Character1ID == 5)
	{
		*((float*)(P1Character1Data + 0x6908)) = ZeroHP;

	}
	if (P1Character2ID == 5)
	{

		*((float*)(P1Character2Data + 0x6908)) = ZeroHP;

	}
	if (P1Character3ID == 5)
	{

		*((float*)(P1Character3Data + 0x6908)) = ZeroHP;

	}

	if (P2Character1ID == 5)
	{

		*((float*)(P2Character1Data + 0x6908)) = ZeroHP;

	}
	if (P2Character2ID == 5)
	{

		*((float*)(P2Character2Data + 0x6908)) = ZeroHP;

	}
	if (P2Character3ID == 5)
	{

		*((float*)(P2Character3Data + 0x6908)) = ZeroHP;

	}

}

int CheckInstallSlotA(int InstallSlot, int CharID, FighterInstall install, uint64_t PlayerDataPointer)
{

	if (CharID == 22)
	{


		CheckedID = *((int*)(PlayerDataPointer + 0x15F8));
		CheckedMType = *((int*)(PlayerDataPointer + 0x15FC));

		if ((CheckedID == 0 && CheckedMType == 0) || (CheckedID == 0 && CheckedMType == 34))
		{
			return 1;
		}



		CheckedID = *((int*)(PlayerDataPointer + 0x1678));
		CheckedMType = *((int*)(PlayerDataPointer + 0x167C));

		if ((CheckedID == 0 && CheckedMType == 0) || (CheckedID == 0 && CheckedMType == 34))
		{
			return 2;
		}


		CheckedID = *((int*)(PlayerDataPointer + 0x16F8));
		CheckedMType = *((int*)(PlayerDataPointer + 0x16FC));

		if ((CheckedID == 0 && CheckedMType == 0) || (CheckedID == 0 && CheckedMType == 34))
		{
			return 3;
		}


		CheckedID = *((int*)(PlayerDataPointer + 0x1778));
		CheckedMType = *((int*)(PlayerDataPointer + 0x177C));

		if ((CheckedID == 0 && CheckedMType == 0) || (CheckedID == 0 && CheckedMType == 34))
		{
			return 4;
		}


		CheckedID = *((int*)(PlayerDataPointer + 0x17F8));
		CheckedMType = *((int*)(PlayerDataPointer + 0x17FC));

		if ((CheckedID == 0 && CheckedMType == 0) || (CheckedID == 0 && CheckedMType == 34))
		{
			return 5;
		}
	}

	return -1;


}

void VergilSpiralSwords()
{
	int8_t SSOn = 1;
	int8_t SSOff = 0;
	GetPlayerData();
	GetCharacterIDs();



	if (P1Character1ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P1Character1Data))

			{
			case 1:

				*((FighterInstall*)(P1Character1Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P1Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P1Character1Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P1Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P1Character1Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P1Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P1Character1Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P1Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P1Character1Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P1Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character1Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P1Character1Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P1Character1Data + 0x68f0)) = SSOff;
			*((int8_t*)(P1Character1Data + 0x68f1)) = SSOff;
			*((int8_t*)(P1Character1Data + 0x68f2)) = SSOff;
			*((int8_t*)(P1Character1Data + 0x68f3)) = SSOff;
			*((int8_t*)(P1Character1Data + 0x68f4)) = SSOff;
			*((int8_t*)(P1Character1Data + 0x68f5)) = SSOff;

		}
	}

	if (P1Character2ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P1Character2Data))

			{
			case 1:

				*((FighterInstall*)(P1Character2Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P1Character2Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P1Character2Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P1Character2Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P1Character2Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P1Character2Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P1Character2Data + 0x68f0)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f1)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f2)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f3)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f4)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f5)) = SSOff;

		}
	}

	if (P1Character3ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P1Character3Data))

			{
			case 1:

				*((FighterInstall*)(P1Character3Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P1Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P1Character3Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P1Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P1Character3Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P1Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P1Character3Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P1Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P1Character3Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P1Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character3Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P1Character3Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P1Character3Data + 0x68f0)) = SSOff;
			*((int8_t*)(P1Character3Data + 0x68f1)) = SSOff;
			*((int8_t*)(P1Character3Data + 0x68f2)) = SSOff;
			*((int8_t*)(P1Character3Data + 0x68f3)) = SSOff;
			*((int8_t*)(P1Character3Data + 0x68f4)) = SSOff;
			*((int8_t*)(P1Character3Data + 0x68f5)) = SSOff;

		}
	}

	if (P2Character1ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P2Character1Data))

			{
			case 1:

				*((FighterInstall*)(P2Character1Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P2Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P2Character1Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P2Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P2Character1Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P2Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P2Character1Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P2Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P2Character1Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P2Character1Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character1Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P2Character1Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P2Character1Data + 0x68f0)) = SSOff;
			*((int8_t*)(P2Character1Data + 0x68f1)) = SSOff;
			*((int8_t*)(P2Character1Data + 0x68f2)) = SSOff;
			*((int8_t*)(P2Character1Data + 0x68f3)) = SSOff;
			*((int8_t*)(P2Character1Data + 0x68f4)) = SSOff;
			*((int8_t*)(P2Character1Data + 0x68f5)) = SSOff;

		}
	}

	if (P2Character2ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P1Character2Data))

			{
			case 1:

				*((FighterInstall*)(P1Character2Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P1Character2Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P1Character2Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P1Character2Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P1Character2Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P1Character2Data + 0x68f0)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f1)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f2)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f3)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f4)) = SSOn;
				*((int8_t*)(P1Character2Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P1Character2Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P1Character2Data + 0x68f0)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f1)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f2)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f3)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f4)) = SSOff;
			*((int8_t*)(P1Character2Data + 0x68f5)) = SSOff;

		}
	}

	if (P2Character3ID == 22)
	{
		if (VergilSpiralSwordsForever == true)
		{
			//Check if Install slot has Swords already.
			switch (CheckInstallSlotA(1, 22, VergilSwords, P2Character3Data))

			{
			case 1:

				*((FighterInstall*)(P2Character3Data + 0x15F0)) = VergilSwords;
				*((int8_t*)(P2Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f5)) = SSOn;

				break;

			case 2:

				*((FighterInstall*)(P2Character3Data + 0x1670)) = VergilSwords;
				*((int8_t*)(P2Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f5)) = SSOn;

				break;

			case 3:
				*((FighterInstall*)(P2Character3Data + 0x16F0)) = VergilSwords;
				*((int8_t*)(P2Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f5)) = SSOn;
				break;

			case 4:
				*((FighterInstall*)(P2Character3Data + 0x1770)) = VergilSwords;
				*((int8_t*)(P2Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f5)) = SSOn;
				break;

			case 5:
				*((FighterInstall*)(P2Character3Data + 0x17F0)) = VergilSwords;
				*((int8_t*)(P2Character3Data + 0x68f0)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f1)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f2)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f3)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f4)) = SSOn;
				*((int8_t*)(P2Character3Data + 0x68f5)) = SSOn;
				break;

			default:
				break;

			}
		}


		else
		{
			*((FighterInstall*)(P2Character3Data + 0x1670)) = EmptyInstall;
			*((int8_t*)(P2Character3Data + 0x68f0)) = SSOff;
			*((int8_t*)(P2Character3Data + 0x68f1)) = SSOff;
			*((int8_t*)(P2Character3Data + 0x68f2)) = SSOff;
			*((int8_t*)(P2Character3Data + 0x68f3)) = SSOff;
			*((int8_t*)(P2Character3Data + 0x68f4)) = SSOff;
			*((int8_t*)(P2Character3Data + 0x68f5)) = SSOff;

		}
	}



}

void TurnOnTheSwords() {}

//Sets whether or not the specified characters are hit by Jamming Bomb.
void JammingToggle()
{
	GetPlayerData();
	if ((P1C1Jammed && !P1C1JammedAlready) || (P1C2Jammed && !P1C2JammedAlready)
		|| (P1C3Jammed && !P1C3JammedAlready) || (P2C1Jammed && !P2C1JammedAlready)
		|| (P2C2Jammed && !P2C2JammedAlready) || (P2C3Jammed && !P2C3JammedAlready))
		GetActiveInstallData();

	if (P1C1Jammed == true)
	{

		if (P1C1Slot2Free == true && !P1C1JammedAlready)
		{
			P1C1JammedSlot = 2;
			P1C1JammedAlready = true;
			*((FighterInstall*)(P1Character1Data + 0x15F0)) = Jammed;
		}
		else if (P1C1Slot3Free == true && !P1C1JammedAlready)
		{
			P1C1JammedSlot = 3;
			P1C1JammedAlready = true;
			*((FighterInstall*)(P1Character1Data + 0x1670)) = Jammed;
		}
		else if (P1C1Slot4Free == true && !P1C1JammedAlready)
		{
			P1C1JammedAlready = true;
			P1C1JammedSlot = 4;
			*((FighterInstall*)(P1Character1Data + 0x16F0)) = Jammed;
		}
		else if (P1C1Slot5Free == true && !P1C1JammedAlready)
		{
			P1C1JammedAlready = true;
			P1C1JammedSlot = 5;
			*((FighterInstall*)(P1Character1Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P1C1JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P1Character1Data + 0x1770)) = EmptyInstall;
			P1C1JammedSlot = 0;
			P1C1JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P1Character1Data + 0x16F0)) = EmptyInstall;
			P1C1JammedSlot = 0;
			P1C1JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P1Character1Data + 0x1670)) = EmptyInstall;
			P1C1JammedSlot = 0;
			P1C1JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P1Character1Data + 0x15F0)) = EmptyInstall;
			P1C1JammedSlot = 0;
			P1C1JammedAlready = false;
			break;
		default:
			P1C1JammedSlot = 0;
			P1C1JammedAlready = false;
			break;
		}
	}

	if (P1C2Jammed == true)
	{

		if (P1C2Slot2Free == true && !P1C2JammedAlready)
		{
			P1C2JammedSlot = 2;
			P1C2JammedAlready = true;
			*((FighterInstall*)(P1Character2Data + 0x15F0)) = Jammed;
		}
		else if (P1C2Slot3Free == true && !P1C2JammedAlready)
		{
			P1C2JammedSlot = 3;
			P1C2JammedAlready = true;
			*((FighterInstall*)(P1Character2Data + 0x1670)) = Jammed;
		}
		else if (P1C2Slot4Free == true && !P1C2JammedAlready)
		{
			P1C2JammedAlready = true;
			P1C2JammedSlot = 4;
			*((FighterInstall*)(P1Character2Data + 0x16F0)) = Jammed;
		}
		else if (P1C2Slot5Free == true && !P1C2JammedAlready)
		{
			P1C2JammedAlready = true;
			P1C2JammedSlot = 5;
			*((FighterInstall*)(P1Character2Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P1C2JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P1Character2Data + 0x1770)) = EmptyInstall;
			P1C2JammedSlot = 0;
			P1C2JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P1Character2Data + 0x16F0)) = EmptyInstall;
			P1C2JammedSlot = 0;
			P1C2JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P1Character2Data + 0x1670)) = EmptyInstall;
			P1C2JammedSlot = 0;
			P1C2JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P1Character2Data + 0x15F0)) = EmptyInstall;
			P1C2JammedSlot = 0;
			P1C2JammedAlready = false;
			break;
		default:
			P1C2JammedSlot = 0;
			P1C2JammedAlready = false;
			break;
		}
	}

	if (P1C3Jammed == true)
	{

		if (P1C3Slot2Free == true && !P1C3JammedAlready)
		{
			P1C3JammedSlot = 2;
			P1C3JammedAlready = true;
			*((FighterInstall*)(P1Character3Data + 0x15F0)) = Jammed;
		}
		else if (P1C3Slot3Free == true && !P1C3JammedAlready)
		{
			P1C3JammedSlot = 3;
			P1C3JammedAlready = true;
			*((FighterInstall*)(P1Character3Data + 0x1670)) = Jammed;
		}
		else if (P1C3Slot4Free == true && !P1C3JammedAlready)
		{
			P1C3JammedAlready = true;
			P1C3JammedSlot = 4;
			*((FighterInstall*)(P1Character3Data + 0x16F0)) = Jammed;
		}
		else if (P1C3Slot5Free == true && !P1C3JammedAlready)
		{
			P1C3JammedAlready = true;
			P1C3JammedSlot = 5;
			*((FighterInstall*)(P1Character3Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P1C3JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P1Character3Data + 0x1770)) = EmptyInstall;
			P1C3JammedSlot = 0;
			P1C3JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P1Character3Data + 0x16F0)) = EmptyInstall;
			P1C3JammedSlot = 0;
			P1C3JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P1Character3Data + 0x1670)) = EmptyInstall;
			P1C3JammedSlot = 0;
			P1C3JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P1Character3Data + 0x15F0)) = EmptyInstall;
			P1C3JammedSlot = 0;
			P1C3JammedAlready = false;
			break;
		default:
			P1C3JammedSlot = 0;
			P1C3JammedAlready = false;
			break;
		}
	}

	if (P2C1Jammed == true)
	{

		if (P2C1Slot2Free == true && !P2C1JammedAlready)
		{
			P2C1JammedSlot = 2;
			P2C1JammedAlready = true;
			*((FighterInstall*)(P2Character1Data + 0x15F0)) = Jammed;
		}
		else if (P2C1Slot3Free == true && !P2C1JammedAlready)
		{
			P2C1JammedSlot = 3;
			P2C1JammedAlready = true;
			*((FighterInstall*)(P2Character1Data + 0x1670)) = Jammed;
		}
		else if (P2C1Slot4Free == true && !P2C1JammedAlready)
		{
			P2C1JammedAlready = true;
			P2C1JammedSlot = 4;
			*((FighterInstall*)(P2Character1Data + 0x16F0)) = Jammed;
		}
		else if (P2C1Slot5Free == true && !P2C1JammedAlready)
		{
			P2C1JammedAlready = true;
			P2C1JammedSlot = 5;
			*((FighterInstall*)(P2Character1Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P2C1JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P2Character1Data + 0x1770)) = EmptyInstall;
			P2C1JammedSlot = 0;
			P2C1JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P2Character1Data + 0x16F0)) = EmptyInstall;
			P2C1JammedSlot = 0;
			P2C1JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P2Character1Data + 0x1670)) = EmptyInstall;
			P2C1JammedSlot = 0;
			P2C1JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P2Character1Data + 0x15F0)) = EmptyInstall;
			P2C1JammedSlot = 0;
			P2C1JammedAlready = false;
			break;
		default:
			P2C1JammedSlot = 0;
			P2C1JammedAlready = false;
			break;
		}
	}

	if (P2C2Jammed == true)
	{

		if (P2C2Slot2Free == true && !P2C2JammedAlready)
		{
			P2C2JammedSlot = 2;
			P2C2JammedAlready = true;
			*((FighterInstall*)(P2Character2Data + 0x15F0)) = Jammed;
		}
		else if (P2C2Slot3Free == true && !P2C2JammedAlready)
		{
			P2C2JammedSlot = 3;
			P2C2JammedAlready = true;
			*((FighterInstall*)(P2Character2Data + 0x1670)) = Jammed;
		}
		else if (P2C2Slot4Free == true && !P2C2JammedAlready)
		{
			P2C2JammedAlready = true;
			P2C2JammedSlot = 4;
			*((FighterInstall*)(P2Character2Data + 0x16F0)) = Jammed;
		}
		else if (P2C2Slot5Free == true && !P2C2JammedAlready)
		{
			P2C2JammedAlready = true;
			P2C2JammedSlot = 5;
			*((FighterInstall*)(P2Character2Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P2C2JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P2Character2Data + 0x1770)) = EmptyInstall;
			P2C2JammedSlot = 0;
			P2C2JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P2Character2Data + 0x16F0)) = EmptyInstall;
			P2C2JammedSlot = 0;
			P2C2JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P2Character2Data + 0x1670)) = EmptyInstall;
			P2C2JammedSlot = 0;
			P2C2JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P2Character2Data + 0x15F0)) = EmptyInstall;
			P2C2JammedSlot = 0;
			P2C2JammedAlready = false;
			break;
		default:
			P2C2JammedSlot = 0;
			P2C2JammedAlready = false;
			break;
		}
	}

	if (P2C3Jammed == true)
	{

		if (P2C3Slot2Free == true && !P2C3JammedAlready)
		{
			P2C3JammedSlot = 2;
			P2C3JammedAlready = true;
			*((FighterInstall*)(P2Character3Data + 0x15F0)) = Jammed;
		}
		else if (P2C3Slot3Free == true && !P2C3JammedAlready)
		{
			P2C3JammedSlot = 3;
			P2C3JammedAlready = true;
			*((FighterInstall*)(P2Character3Data + 0x1670)) = Jammed;
		}
		else if (P2C3Slot4Free == true && !P2C3JammedAlready)
		{
			P2C3JammedAlready = true;
			P2C3JammedSlot = 4;
			*((FighterInstall*)(P2Character3Data + 0x16F0)) = Jammed;
		}
		else if (P2C3Slot5Free == true && !P2C3JammedAlready)
		{
			P2C3JammedAlready = true;
			P2C3JammedSlot = 5;
			*((FighterInstall*)(P2Character3Data + 0x1770)) = Jammed;
		}

	}
	else
	{
		switch (P2C3JammedSlot)
		{
		case 5:
			*((FighterInstall*)(P2Character3Data + 0x1770)) = EmptyInstall;
			P2C3JammedSlot = 0;
			P2C3JammedAlready = false;
			break;
		case 4:
			*((FighterInstall*)(P2Character3Data + 0x16F0)) = EmptyInstall;
			P2C3JammedSlot = 0;
			P2C3JammedAlready = false;
			break;
		case 3:
			*((FighterInstall*)(P2Character3Data + 0x1670)) = EmptyInstall;
			P2C3JammedSlot = 0;
			P2C3JammedAlready = false;
			break;
		case 2:
			*((FighterInstall*)(P2Character3Data + 0x15F0)) = EmptyInstall;
			P2C3JammedSlot = 0;
			P2C3JammedAlready = false;
			break;
		default:
			P2C3JammedSlot = 0;
			P2C3JammedAlready = false;
			break;
		}
	}

}

void JammingToggleRestart()
{

	if (P1C1Jammed == true)
	{
		switch (P1C1JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P1Character1Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P1Character1Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P1Character1Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P1Character1Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

	if (P1C2Jammed == true)
	{
		switch (P1C2JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P1Character2Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P1Character2Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P1Character2Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P1Character2Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

	if (P1C3Jammed == true)
	{
		switch (P1C3JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P1Character3Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P1Character3Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P1Character3Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P1Character3Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

	if (P2C1Jammed == true)
	{
		switch (P2C1JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P2Character1Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P2Character1Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P2Character1Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P2Character1Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

	if (P2C2Jammed == true)
	{
		switch (P2C2JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P2Character2Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P2Character2Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P2Character2Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P2Character2Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

	if (P2C3Jammed == true)
	{
		switch (P2C3JammedSlot)
		{
		case 2:
			*((FighterInstall*)(P2Character3Data + 0x15F0)) = Jammed;
			break;
		case 3:
			*((FighterInstall*)(P2Character3Data + 0x1670)) = Jammed;
			break;
		case 4:
			*((FighterInstall*)(P2Character3Data + 0x16F0)) = Jammed;
			break;
		case 5:
			*((FighterInstall*)(P2Character3Data + 0x1770)) = Jammed;
			break;
		default:
			break;
		}
	}

}

void SetGlobalPlayerSpeed()
{
	GetPlayerData();
	if (P1Character1Data && P2Character1Data)
	{
		*((float*)(P1Character1Data + 0x15B4)) = P1Char1Speed;
		*((float*)(P2Character1Data + 0x15B4)) = P2Char1Speed;
	}
}

void SetGameSpeed(float GameSpeed)
{
	GetMainPointers();
	*((float*)(PointerToGameSpeedA + 0x8c)) = GameSpeed;
}

void ResetGameSpeed()
{


	GameSpeed = 1.0;
	GetMainPointers();
	if (PointerToGameSpeedA)
	{
		*((float*)(PointerToGameSpeedA + 0x8c)) = GameSpeed;
	}
}

void GetActiveInstallData()
{
	if (P1Character1Data) {
		P1C1InstallID1 = *((int*)((P1Character1Data + 0x1578)));
		P1C1InstallID2 = *((int*)(P1Character1Data + 0x15F8));
		P1C1InstallID3 = *((int*)(P1Character1Data + 0x1678));
		P1C1InstallID4 = *((int*)(P1Character1Data + 0x16F8));
		P1C1InstallID5 = *((int*)(P1Character1Data + 0x1778));
		P1C1InstallType1 = *((int*)(P1Character1Data + 0x157C));
		P1C1InstallType2 = *((int*)(P1Character1Data + 0x15FC));
		P1C1InstallType3 = *((int*)(P1Character1Data + 0x167C));
		P1C1InstallType4 = *((int*)(P1Character1Data + 0x16FC));
		P1C1InstallType5 = *((int*)(P1Character1Data + 0x177C));

		P1C2InstallID1 = *((int*)(P1Character2Data + 0x1578));
		P1C2InstallID2 = *((int*)(P1Character2Data + 0x15F8));
		P1C2InstallID3 = *((int*)(P1Character2Data + 0x1678));
		P1C2InstallID4 = *((int*)(P1Character2Data + 0x16F8));
		P1C2InstallID5 = *((int*)(P1Character2Data + 0x1778));
		P1C2InstallType1 = *((int*)(P1Character2Data + 0x157C));
		P1C2InstallType2 = *((int*)(P1Character2Data + 0x15FC));
		P1C2InstallType3 = *((int*)(P1Character2Data + 0x167C));
		P1C2InstallType4 = *((int*)(P1Character2Data + 0x16FC));
		P1C2InstallType5 = *((int*)(P1Character2Data + 0x177C));

		P1C3InstallID1 = *((int*)(P1Character3Data + 0x1578));
		P1C3InstallID2 = *((int*)(P1Character3Data + 0x15F8));
		P1C3InstallID3 = *((int*)(P1Character3Data + 0x1678));
		P1C3InstallID4 = *((int*)(P1Character3Data + 0x16F8));
		P1C3InstallID5 = *((int*)(P1Character3Data + 0x1778));
		P1C3InstallType1 = *((int*)(P1Character3Data + 0x157C));
		P1C3InstallType2 = *((int*)(P1Character3Data + 0x15FC));
		P1C3InstallType3 = *((int*)(P1Character3Data + 0x167C));
		P1C3InstallType4 = *((int*)(P1Character3Data + 0x16FC));
		P1C3InstallType5 = *((int*)(P1Character3Data + 0x177C));

		P2C1InstallID1 = *((int*)(P2Character1Data + 0x1578));
		P2C1InstallID2 = *((int*)(P2Character1Data + 0x15F8));
		P2C1InstallID3 = *((int*)(P2Character1Data + 0x1678));
		P2C1InstallID4 = *((int*)(P2Character1Data + 0x16F8));
		P2C1InstallID5 = *((int*)(P2Character1Data + 0x1778));
		P2C1InstallType1 = *((int*)(P2Character1Data + 0x157C));
		P2C1InstallType2 = *((int*)(P2Character1Data + 0x15FC));
		P2C1InstallType3 = *((int*)(P2Character1Data + 0x167C));
		P2C1InstallType4 = *((int*)(P2Character1Data + 0x16FC));
		P2C1InstallType5 = *((int*)(P2Character1Data + 0x177C));

		P2C2InstallID1 = *((int*)(P2Character2Data + 0x1578));
		P2C2InstallID2 = *((int*)(P2Character2Data + 0x15F8));
		P2C2InstallID3 = *((int*)(P2Character2Data + 0x1678));
		P2C2InstallID4 = *((int*)(P2Character2Data + 0x16F8));
		P2C2InstallID5 = *((int*)(P2Character2Data + 0x1778));
		P2C2InstallType1 = *((int*)(P2Character2Data + 0x157C));
		P2C2InstallType2 = *((int*)(P2Character2Data + 0x15FC));
		P2C2InstallType3 = *((int*)(P2Character2Data + 0x167C));
		P2C2InstallType4 = *((int*)(P2Character2Data + 0x16FC));
		P2C2InstallType5 = *((int*)(P2Character2Data + 0x177C));

		P2C3InstallID1 = *((int*)(P2Character3Data + 0x1578));
		P2C3InstallID2 = *((int*)(P2Character3Data + 0x15F8));
		P2C3InstallID3 = *((int*)(P2Character3Data + 0x1678));
		P2C3InstallID4 = *((int*)(P2Character3Data + 0x16F8));
		P2C3InstallID5 = *((int*)(P2Character3Data + 0x1778));
		P2C3InstallType1 = *((int*)(P2Character3Data + 0x157C));
		P2C3InstallType2 = *((int*)(P2Character3Data + 0x15FC));
		P2C3InstallType3 = *((int*)(P2Character3Data + 0x167C));
		P2C3InstallType4 = *((int*)(P2Character3Data + 0x16FC));
		P2C3InstallType5 = *((int*)(P2Character3Data + 0x177C));

		if (P1C1InstallID2 == 0 && P1C1InstallType2 == 0)
		{
			P1C1Slot2Free = true;
		}
		else
		{
			P1C1Slot2Free = false;
		}

		if (P1C1InstallID3 == 0 && P1C1InstallType3 == 0)
		{
			P1C1Slot3Free = true;
		}
		else
		{
			P1C1Slot3Free = false;
		}

		if (P1C1InstallID4 == 0 && P1C1InstallType4 == 0)
		{
			P1C1Slot4Free = true;
		}
		else
		{
			P1C1Slot4Free = false;
		}

		if (P1C1InstallID5 == 0 && P1C1InstallType5 == 0)
		{
			P1C1Slot5Free = true;
		}
		else
		{
			P1C1Slot5Free = false;
		}

		if (P1C2InstallID2 == 0 && P1C2InstallType2 == 0)
		{
			P1C2Slot2Free = true;
		}
		else
		{
			P1C2Slot2Free = false;
		}

		if (P1C2InstallID3 == 0 && P1C2InstallType3 == 0)
		{
			P1C2Slot3Free = true;
		}
		else
		{
			P1C2Slot3Free = false;
		}

		if (P1C2InstallID4 == 0 && P1C2InstallType4 == 0)
		{
			P1C2Slot4Free = true;
		}
		else
		{
			P1C2Slot4Free = false;
		}

		if (P1C2InstallID5 == 0 && P1C2InstallType5 == 0)
		{
			P1C2Slot5Free = true;
		}
		else
		{
			P1C2Slot5Free = false;
		}

		if (P1C3InstallID2 == 0 && P1C3InstallType2 == 0)
		{
			P1C3Slot2Free = true;
		}
		else
		{
			P1C3Slot2Free = false;
		}

		if (P1C3InstallID3 == 0 && P1C3InstallType3 == 0)
		{
			P1C3Slot3Free = true;
		}
		else
		{
			P1C3Slot3Free = false;
		}

		if (P1C3InstallID4 == 0 && P1C3InstallType4 == 0)
		{
			P1C3Slot4Free = true;
		}
		else
		{
			P1C3Slot4Free = false;
		}

		if (P1C3InstallID5 == 0 && P1C3InstallType5 == 0)
		{
			P1C3Slot5Free = true;
		}
		else
		{
			P1C3Slot5Free = false;
		}

		if (P2C1InstallID2 == 0 && P2C1InstallType2 == 0)
		{
			P2C1Slot2Free = true;
		}
		else
		{
			P2C1Slot2Free = false;
		}

		if (P2C1InstallID3 == 0 && P2C1InstallType3 == 0)
		{
			P2C1Slot3Free = true;
		}
		else
		{
			P2C1Slot3Free = false;
		}

		if (P2C1InstallID4 == 0 && P2C1InstallType4 == 0)
		{
			P2C1Slot4Free = true;
		}
		else
		{
			P2C1Slot4Free = false;
		}

		if (P2C1InstallID5 == 0 && P2C1InstallType5 == 0)
		{
			P2C1Slot5Free = true;
		}
		else
		{
			P2C1Slot5Free = false;
		}

		if (P2C2InstallID2 == 0 && P2C2InstallType2 == 0)
		{
			P2C2Slot2Free = true;
		}
		else
		{
			P2C2Slot2Free = false;
		}

		if (P2C2InstallID3 == 0 && P2C2InstallType3 == 0)
		{
			P2C2Slot3Free = true;
		}
		else
		{
			P2C2Slot3Free = false;
		}

		if (P2C2InstallID4 == 0 && P2C2InstallType4 == 0)
		{
			P2C2Slot4Free = true;
		}
		else
		{
			P2C2Slot4Free = false;
		}

		if (P2C2InstallID5 == 0 && P2C2InstallType5 == 0)
		{
			P2C2Slot5Free = true;
		}
		else
		{
			P2C2Slot5Free = false;
		}

		if (P2C3InstallID2 == 0 && P2C3InstallType2 == 0)
		{
			P2C3Slot2Free = true;
		}
		else
		{
			P2C3Slot2Free = false;
		}

		if (P2C3InstallID3 == 0 && P2C3InstallType3 == 0)
		{
			P2C3Slot3Free = true;
		}
		else
		{
			P2C3Slot3Free = false;
		}

		if (P2C3InstallID4 == 0 && P2C3InstallType4 == 0)
		{
			P2C3Slot4Free = true;
		}
		else
		{
			P2C3Slot4Free = false;
		}

		if (P2C3InstallID5 == 0 && P2C3InstallType5 == 0)
		{
			P2C3Slot5Free = true;
		}
		else
		{
			P2C3Slot5Free = false;
		}

	}


}

void SetMeters()
{
	float P1MeterToFloat = P1Meter;
	float P2MeterToFloat = P2Meter;

	*((float*)(team1ptr + 0x78)) = P1MeterToFloat;
	*((float*)(team2ptr + 0x78)) = P2MeterToFloat;

}

void GetShots()
{
	sShotList = *(uint64_t*)_addr(0x140D47F98);
	P1Shots = *(uint64_t*)_addr(0x140D47FA0);
	P2Shots = *(uint64_t*)_addr(0x140D47FC8);

}

void GetDebugData()
{

}

static std::string HashToTypeName(uint64_t Hash)
{

	switch (Hash)
	{

		//Ryu Shots.
	case 0x140ad4eb0:
		return "uShotLaserReflectSinkuHadouken";

	case 0x140ad5330:
		return "uShotLaserSinkuHadouken";

	case 0x140ad5780:
		return "uShotVulcanHadouken";

		//Chun-Li Shots.

	case 0x140a9ff60:
		return "uShotVulcanKikouken";

	case 0x140a9faf0:
		return "uShotShieldKikousyou";

		//Gouki A.K.A. Akuma Shots.
	case 0x140ab4640:
		return "uShotVulcanGouHadouken";

	case 0x140ab41b0:
		return "uShotLaserMessatsuGouHadou";

	case 0x140ab4a90:
		return "uShotVulcanTenmaGouZanku";

		//Chris Shots.
	case 0x140a9b050:
		return "uShotLaserSatelliteLaser";

	case 0x140a9b4c0:
		return "uShotMissileGrenadeLauncher";

	case 0x140a9b920:
		return "uShotShieldFlameGun";

	case 0x140a9bd70:
		return "uShotVulcanFireGrenadeBomb";

	case 0x140a9c210:
		return "uShotVulcanFireGrenadeExplode";

	case 0x140a9c670:
		return "uShotVulcanFireGrenadeGroundFlame";

	case 0x140a9cad0:
		return "uShotVulcanGrenadeLauncherExplode";

	case 0x140a9cf30:
		return "uShotVulcanHandGrenadeBomb";

	case 0x140a9d380:
		return "uShotVulcanHandGrenadeExplode";

	case 0x140a9d7e0:
		return "uShotVulcanHandGun";

	case 0x140a9dc30:
		return "uShotVulcanLandMine";

	case 0x140a9e0a0:
		return "uShotVulcanLandMineExplode";

	case 0x140a9e4f0:
		return "uShotVulcanMachineGun";

	case 0x140a9e940:
		return "uShotVulcanMagnumGun";

	case 0x140a9ed90:
		return "uShotVulcanRocketLauncher";

	case 0x140a9f210:
		return "uShotVulcanSatelliteLaserLock";

	case 0x140a9f6a0:
		return "uShotVulcanShotGun";

		//Wesker's Samurai Edge.
	case 0x140ae5b40:
		return "uShotVulcanWeskerHandGun";

		//Viewtiful Joe's Shots.
	case 0x140ae4990:
		return "uShotVulcanBoomerang";

	case 0x140ae4e10:
		return "uShotVulcanShockingPinkBomb";

	case 0x140ae5290:
		return "uShotVulcanShockingPinkExplode";

	case 0x140ae56f0:
		return "uShotVulcanSixCannon";

		//Dante's Shots.		
	case 0x140aa10d0:
		return "uShotLaserCrystal";

	case 0x140aa1540:
		return "uShotLaserMillionCarat";

	case 0x140aa19b0:
		return "uShotLaserThunderBolt";

	case 0x140aa1e30:
		return "uShotLaserTwister";

	case 0x140aa2280:
		return "uShotMissileHysteric";

	case 0x140aa26f0:
		return "uShotOptionGrapple";

	case 0x140aa2b60:
		return "uShotShieldJamSession";

	case 0x140aa2fd0:
		return "uShotShieldTempest";

	case 0x140aa3420:
		return "uShotVulcanAcidRain";

	case 0x140aa3890:
		return "uShotVulcanAirPlay";

	case 0x140aa3cf0:
		return "uShotVulcanBulletDanceFinish";

	case 0x140aa4150:
		return "uShotVulcanDrive";

	case 0x140aa45a0:
		return "uShotVulcanEbonyAndIvory";

	case 0x140aa49f0:
		return "uShotVulcanFireWorks";

	case 0x140aa4e40:
		return "uShotVulcanMultiLock";

	case 0x140aa5290:
		return "uShotVulcanDualShot";

		//Trish.

	case 0x140adfaa0:
		return "uShotMissileTrishBullet";

	case 0x140adff10:
		return "uShotOptionSpadaBoomerang";

	case 0x140ae03a0:
		return "uShotVulcanBarrier";

	case 0x140ae07f0:
		return "uShotVulcanBarrierSpread";

	case 0x140ae0c40:
		return "uShotVulcanEnergyBolt";

		//Frank.

	case 0x140ab06e0:
		return "uShotLaserLikeAMegaman";//Unused.

	case 0x140ab0b50:
		return "uShotShieldWeaponCartSpread";

	case 0x140ab0ff0:
		return "uShotShieldWildPitchHit";

	case 0x140ab1460:
		return "uShotVulcanThrowWeapon";

	case 0x140ab18b0:
		return "uShotVulcanThrowWeaponB";

	case 0x140ab1d20:
		return "uShotVulcanWeaponCart";

	case 0x140ab2330:
		return "uShotVulcanWeaponCartSpread";

	case 0x140ab2780:
		return "uShotVulcanWildPitch";

		//Spencer.
	case 0x140ad91f0:
		return "uShotOptionAttackWire";

	case 0x140ad96a0:
		return "uShotOptionSwingWire";

	case 0x140ad9b00:
		return "uShotVulcanFurisosoguShi";//Bionic Bomber...?

	case 0x140ad9f50:
		return "uShotVulcanSwingWire";

		//Arthur.

	case 0x140a97a90:
		return "uShotMissileArrow";

	case 0x140a97f20:
		return "uShotOptionSickleBoomerang";

	case 0x140a983c0:
		return "uShotShieldKnightShield";

	case 0x140a98840:
		return "uShotVulcanAxe";

	case 0x140a98ca0:
		return "uShotVulcanBraceletOfGoddess";

	case 0x140a99100:
		return "uShotVulcanCrossSword";

	case 0x140a995a0:
		return "uShotVulcanGreatSorcery";

	case 0x140a99a20:
		return "uShotVulcanJavelin";

	case 0x140a99e90:
		return "uShotVulcanKnife";

	case 0x140a9a2f0:
		return "uShotVulcanTorch";

	case 0x140a9a750:
		return "uShotVulcanTorchFirePillar";

		//Amaterasu.

	case 0x140a94a10:
		return "uShotVulcanBakuen";

	case 0x140a94e80:
		return "uShotVulcanExtentThunder";

	case 0x140a952e0:
		return "uShotVulcanHyoran";

	case 0x140a95760:
		return "uShotVulcanMagatama";

	case 0x140a95be0:
		return "uShotVulcanOneSpark";

	case 0x140a96070:
		return "uShotVulcanOneSparkZan";

	case 0x140a964c0:
		return "uShotVulcanRaikou";

	case 0x140a96910:
		return "uShotVulcanRaikouSub";

	case 0x140a96d60:
		return "uShotVulcanTekadama";

	case 0x140a971c0:
		return "uShotVulcanTekadamaExplode";

	case 0x140a97620:
		return "uShotVulcanTsutamaki";

		//Zero.

	case 0x140ae5fb0:
		return "uShotLaserRaikousen";

	case 0x140ae6420:
		return "uShotLaserRekkouha";

	case 0x140ae6870:
		return "uShotVulcanGenmuZero";

	case 0x140ae6cc0:
		return "uShotVulcanHadangeki";

	case 0x140ae7110:
		return "uShotVulcanZeroBuster";


		//Tron Bonne.

	case 0x140ae1090:
		return "uShotVulcanChushokuRash";

	case 0x140ae1530:
		return "uShotVulcanKingKobun";

	case 0x140ae19a0:
		return "uShotVulcanKobunLauncher";

	case 0x140ae1df0:
		return "uShotVulcanRockThrow";

	case 0x140ae2260:
		return "uShotVulcanShikiDan";

	case 0x140ae26b0:
		return "uShotVulcanShikiDanKobun";

		//Morrigan.

	case 0x140ac5860:
		return "uShotOptionSoulFistAbsorb";

	case 0x140ac5d10:
		return "uShotVulcanFinishingShower";

	case 0x140ac61b0:
		return "uShotVulcanShilhouetteBlade";

	case 0x140ac6600:
		return "uShotVulcanSoulFist";

		//Hsien-Ko/Lei-Lei.

	case 0x140abf2e0:
		return "uShotVulcanAnkihouBomb";

	case 0x140abf790:
		return "uShotVulcanAnkihouBombExplode";

	case 0x140abfbf0:
		return "uShotVulcanAnkihouKobun";

	case 0x140ac00c0:
		return "uShotVulcanAnkihouRolling";

	case 0x140ac0570:
		return "uShotVulcanHenkyouKi";

	case 0x140ac09c0:
		return "uShotVulcanTenraiha";

	case 0x140ac0e20:
		return "uShotVulcanZireitou";


		//Felicia.

	case 0x140aafdc0:
		return "uShotVulcanPleaseHelpMe";

	case 0x140ab0270:
		return "uShotVulcanSandSplash";

		//Crimson Viper.

	case 0x140aa03b0:
		return "uShotLaserOpticBlast";

	case 0x140aa0830:
		return "uShotVulcanBurningKick";

	case 0x140aa0c80:
		return "uShotVulcanSeismoHammer";

		//Haggar.

	case 0x140ab4ee0:
		return "uShotVulcanBodyPressFinish";

	case 0x140ab5350:
		return "uShotVulcanIronPipeRolling";

		//Jill.
	case 0x140abee70:
		return "uShotVulcanJillMachineGun";


		//Strider Hiryu.

	case 0x140ab9110:
		return "uShotShieldFormationD";

	case 0x140ab95c0:
		return "uShotShieldOuroboros";

	case 0x140ab9a70:
		return "uShotShieldOuroborosExit";

	case 0x140ab9ec0:
		return "uShotVulcanFormationATiger";

	case 0x140aba350:
		return "uShotVulcanFormationBHawk";

	case 0x140aba7c0:
		return "uShotVulcanFormationCBom";

	case 0x140abac50:
		return "uShotVulcanFormationCExplode";

	case 0x140abb0c0:
		return "uShotVulcanFormationCSpread";

	case 0x140abb550:
		return "uShotVulcanFormationDSpread";

	case 0x140abb9c0:
		return "uShotVulcanLegionHawk";

	case 0x140abbe10:
		return "uShotVulcanLegionTiger";

	case 0x140abc260:
		return "uShotVulcanOuroborosShot";

		//Vergil Shots.
	case 0x140ae33f0:
		return "uShotShieldSpiralSword";

	case 0x140ae3840:
		return "uShotShieldStormSword";

	case 0x140ae2f90:
		return "uShotShieldRaidSword";

	case 0x140ae4540:
		return "uShotVulcanStormSwordSpread";

	case 0x140ae2b00:
		return "uShotOptionRoundTrip";

	case 0x140ae3ca0:
		return "uShotVulcanJigenZan";// AKA Judgment Cut.

	case 0x140ae40f0:
		return "uShotVulcanRapidSlash";


		//Mr. Wright.


		//Red Arremer AKA Firebrand.


		//Nemesis.


		//Spider-Man.


		//Captain America's Shield Slash.
	case 0x140a9aba0:
		return "uShotOptionShieldSlash";

		//Wolverine does not have any shot files.


		//Magneto Shots.
	case 0x140ac1b30:
		return "uShotMissileGravitySqueeze";

	case 0x140ac1f90:
		return "uShotVulcanHyperGravitation";

	case 0x140ac23f0:
		return "uShotVulcanMagneticBlast";

	case 0x140ac2840:
		return "uShotVulcanMagneticTempst";

	case 0x140ac2ca0:
		return "uShotVulcanMagnetoAtkSitM";



		//Taskmaster Shots.
	case 0x140add7c0:
		return "uShotVulcanArrowRain";

	case 0x140addc30:
		return "uShotVulcanArrowShot";

	case 0x140ade080:
		return "uShotVulcanBullet";








		//case "":
		//	return "";


	default:
		return "?????";
	}

}

static void GetCharacterHurtboxData(std::vector<Hurtbox> PlayerHurtboxes, int HurtboxCount, uint64_t PlayerPtr)
{

	uint64_t t = 0;
	uint64_t tt = 0;
	uint64_t ttt = 0;
	uint64_t tttt = 0;
	uint64_t v = 0;
	uint64_t w = 0;
	uint64_t ww = 0;
	uint64_t g = 0;
	uint64_t gg = 0;
	uint64_t pp = 0;
	uint64_t ppp = 0;
	uint64_t qq = 0;
	HurtboxCount = 0;
	//P1ProjectileCount = 0;
	//P2ProjectileCount = 0;

	t = *(uint64_t*)_addr(PlayerPtr + 0x4E10);
	tt = *(uint64_t*)_addr(t + 0x30);
	tttt = tt;
	/*
	ReadProcessMemory(hProcess, (LPVOID*)(P1Character1Data + 0x4E10), &t, sizeof(uint64_t), 0);
	ReadProcessMemory(hProcess, (LPVOID*)(t + 0x30), &tt, sizeof(uint64_t), 0);
	tttt = tt;
	*/

	if (tt) {
		//This is for getting the hurtbox count.
		for (size_t i = 0; i < 100; i++)
		{
			ttt = *(uint64_t*)_addr(tt);
			if (ttt == 0) {
				break;
			}
			//tt++;;
			tt = tt + 8;
			HurtboxCount++;
		}

		PlayerHurtboxes.clear();
		PlayerHurtboxes.resize(HurtboxCount);

		uint64_t* HurtboxPointers = new uint64_t[HurtboxCount];
		tt = tttt;

		//Once More, but this time for the Hurtbox pointers.
		for (int j = 0; j < HurtboxCount; j++)
		{
			v = *(uint64_t*)_addr(tt);
			HurtboxPointers[j] = v;
			//Stuff to get the relevant data.
			//PlayerHurtboxes[j]->CollData;
			if (v) {
				PlayerHurtboxes[j].PointerIdentifier = *(uint64_t*)_addr(v);
				PlayerHurtboxes[j].PointerToMoreData = *(uint64_t*)_addr(v + 0x10);

				if (PlayerHurtboxes[j].PointerToMoreData) {

					PlayerHurtboxes[j].SecondaryX = *((float*)(v + 0x20));
					PlayerHurtboxes[j].SecondaryY = *((float*)(v + 0x24));
					PlayerHurtboxes[j].SecondaryZ = *((float*)(v + 0x28));

					PlayerHurtboxes[j].CollData.Coordinates.X = *((float*)(PlayerHurtboxes[j].PointerToMoreData + 0x20));
					PlayerHurtboxes[j].CollData.Coordinates.Y = *((float*)(PlayerHurtboxes[j].PointerToMoreData + 0x24));
					PlayerHurtboxes[j].CollData.Coordinates.Z = *((float*)(PlayerHurtboxes[j].PointerToMoreData + 0x28));
					PlayerHurtboxes[j].CollData.Radius = *((float*)(PlayerHurtboxes[j].PointerToMoreData + 0x2C));

					tt = tt + 8;
				}
				else
				{
					//break;
				}
			}
		}
	}

	if (PlayerPtr == P1Character1Data)
	{
		P1C1Hurtboxes = PlayerHurtboxes;
		P1C1HurtboxCount = HurtboxCount;
	}
	else if (PlayerPtr == P1Character2Data)
	{
		P1C2Hurtboxes = PlayerHurtboxes;
		P1C2HurtboxCount = HurtboxCount;
	}
	else if (PlayerPtr == P1Character3Data)
	{
		P1C3Hurtboxes = PlayerHurtboxes;
		P1C3HurtboxCount = HurtboxCount;
	}
	else if (PlayerPtr == P2Character1Data)
	{
		P2C1Hurtboxes = PlayerHurtboxes;
		P2C1HurtboxCount = HurtboxCount;
	}
	else if (PlayerPtr == P2Character2Data)
	{
		P2C2Hurtboxes = PlayerHurtboxes;
		P2C2HurtboxCount = HurtboxCount;

	}
	else if (PlayerPtr == P2Character3Data)
	{
		P2C3Hurtboxes = PlayerHurtboxes;
		P2C3HurtboxCount = HurtboxCount;
	}


}

void GetHurtboxData()
{
	//The Hurtboxes aren't really stored in the same way as the character data stuff I'm used to working with normally.
	//Have to use this funky looking method to get the characters' hurtboxes during runtime.
	uint64_t t;
	uint64_t tt;
	uint64_t ttt;
	uint64_t tttt;
	uint64_t v;
	uint64_t w = 0;
	uint64_t ww;
	uint64_t g = 0;
	uint64_t gg;
	uint64_t pp = 0;
	uint64_t ppp;
	uint64_t qq;
	P1C1HurtboxCount = 0;
	P1C2HurtboxCount = 0;
	P1C3HurtboxCount = 0;
	P2C1HurtboxCount = 0;
	P2C2HurtboxCount = 0;
	P2C3HurtboxCount = 0;
	P1ProjectileCount = 0;
	P2ProjectileCount = 0;

	GetCharacterHurtboxData(P1C1Hurtboxes, P1C1HurtboxCount, P1Character1Data);
	GetCharacterHurtboxData(P1C2Hurtboxes, P1C2HurtboxCount, P1Character2Data);
	GetCharacterHurtboxData(P1C3Hurtboxes, P1C3HurtboxCount, P1Character3Data);
	GetCharacterHurtboxData(P2C1Hurtboxes, P2C1HurtboxCount, P2Character1Data);
	GetCharacterHurtboxData(P2C2Hurtboxes, P2C2HurtboxCount, P2Character2Data);
	GetCharacterHurtboxData(P2C3Hurtboxes, P2C3HurtboxCount, P2Character3Data);

	w = 0;
	g = 0;


	ww = 0x140D47F98;
	while (w != -1 && w != 0x140D47F98)
	{
		w = *(uint64_t*)_addr(ww + 0x8);
		//ReadProcessMemory(hProcess, (LPVOID*)((ww + 0x8)), &w, sizeof(uint64_t), 0);
		if (w != -1)
		{
			ww = w;
		}
		if (w != -1 && w != 0x140D47F98)
		{
			P1ProjectileCount++;
		}

	}

	//Player 2 Shots. Let's try to iterate through this properly.
	gg = 0x140D47F98;
	while (g != -1 && g != 0x140d47fc0)
	{
		g = *(uint64_t*)_addr(gg + 0x30);
		//ReadProcessMemory(hProcess, (LPVOID*)((gg + 0x30)), &g, sizeof(uint64_t), 0);
		if (g != -1)
		{
			gg = g;
		}
		if (g != -1 && g != 0x140d47fc0)
		{
			P2ProjectileCount++;
		}

	}

	pp = 0;

	ActiveShots.clear();
	//ActiveShots.resize((P1ProjectileCount + P2ProjectileCount));
	ActiveShots.resize((static_cast<std::vector<ProjectileData, std::allocator<ProjectileData>>::size_type>(P1ProjectileCount) + P2ProjectileCount));


	ppp = 0x140D47F98;
	for (int j = 0; j < P1ProjectileCount; j++)
	{
		if (pp != -1 && pp != 0x140D47F98)
		{
			pp = *(uint64_t*)_addr(ppp + 0x8);
			//ReadProcessMemory(hProcess, (LPVOID*)((ppp + 0x8)), &pp, sizeof(uint64_t), 0);
			if (pp != -1)
			{
				ppp = pp;
			}
			qq = (pp - 0x1450);
			ActiveShots[j].ShotVTAddress = *(uint64_t*)_addr(qq);
			//ReadProcessMemory(hProcess, (LPVOID*)(qq), &ActiveShots[j].ShotVTAddress, sizeof(uint64_t), 0);
			ActiveShots[j].ProjName = HashToTypeName(ActiveShots[j].ShotVTAddress);

			ActiveShots[j].PossibleAbsPos.X = *((float*)(qq + 0x50));
			ActiveShots[j].PossibleAbsPos.Y = *((float*)(qq + 0x54));
			ActiveShots[j].PossibleAbsPos.Z = *((float*)(qq + 0x58));

			ActiveShots[j].PossibleQuat.X = *((float*)(qq + 0x60));
			ActiveShots[j].PossibleQuat.Y = *((float*)(qq + 0x64));
			ActiveShots[j].PossibleQuat.Z = *((float*)(qq + 0x68));
			ActiveShots[j].PossibleQuat.W = *((float*)(qq + 0x6C));

			ActiveShots[j].PossibleScale.X = *((float*)(qq + 0x70));
			ActiveShots[j].PossibleScale.Y = *((float*)(qq + 0x74));
			ActiveShots[j].PossibleScale.Z = *((float*)(qq + 0x78));

		}
	}


	//for (int j = 0; j < P2ProjectileCount; j++)
	//{

	//}


}

static void GetCharacterHitboxData(std::vector<Hitbox> PlayerHitboxes, int HitboxCount, uint64_t PlayerPtr)
{


	uint64_t u;
	uint64_t uu;
	uint64_t uuu = 0;
	uint64_t uuuu = 0;
	uint64_t w = 0;
	uint64_t pp = 0;
	uint64_t ppp;



	u = *(uint64_t*)_addr(P1Character1Data + 0x4200);
	uu = *(uint64_t*)_addr(u + 0x30);
	uuuu = uu;

	//Active Hitbox Count.
	HitboxCount = *((int*)(u + 0x20));

	PlayerHitboxes.clear();
	PlayerHitboxes.resize(HitboxCount);

	uint64_t* HurtboxPointers = new uint64_t[HitboxCount];
	uu = uuuu;

	for (int j = 0; j < HitboxCount; j++)
	{
		w = *(uint64_t*)_addr(uu);
		//ReadProcessMemory(hProcess, (LPVOID*)(uu), &w, sizeof(uint64_t), 0);;

		PlayerHitboxes[j].GlobalX = *(float*)(w + 0x20);
		PlayerHitboxes[j].GlobalY = *(float*)(w + 0x24);
		PlayerHitboxes[j].GlobalZ = *(float*)(w + 0x28);
		PlayerHitboxes[j].Radius = *(float*)(w + 0x38);


		uu = uu + 8;

	}


	if (PlayerPtr == P1Character1Data)
	{
		P1C1Hitboxes = PlayerHitboxes;
		P1C1HitboxCount = HitboxCount;
	}
	else if (PlayerPtr == P1Character2Data)
	{
		P1C2Hitboxes = PlayerHitboxes;
		P1C2HitboxCount = HitboxCount;
	}
	else if (PlayerPtr == P1Character3Data)
	{
		P1C3Hitboxes = PlayerHitboxes;
		P1C3HitboxCount = HitboxCount;
	}
	else if (PlayerPtr == P2Character1Data)
	{
		P2C1Hitboxes = PlayerHitboxes;
		P2C1HitboxCount = HitboxCount;
	}
	else if (PlayerPtr == P2Character2Data)
	{
		P2C2Hitboxes = PlayerHitboxes;
		P2C2HitboxCount = HitboxCount;

	}
	else if (PlayerPtr == P2Character3Data)
	{
		P2C3Hitboxes = PlayerHitboxes;
		P2C3HitboxCount = HitboxCount;
	}

}

void GetHitboxDataPart1()
{

	uint64_t u;
	uint64_t uu;
	uint64_t uuu;
	uint64_t uuuu;
	uint64_t w;
	uint64_t pp = 0;
	uint64_t ppp;
	P1C1HitboxCount = 0;
	P1C2HitboxCount = 0;
	P1C3HitboxCount = 0;
	P2C1HitboxCount = 0;
	P2C2HitboxCount = 0;
	P2C3HitboxCount = 0;


	GetCharacterHitboxData(P1C1Hitboxes, P1C1HitboxCount, P1Character1Data);
	GetCharacterHitboxData(P1C2Hitboxes, P1C2HitboxCount, P1Character2Data);
	GetCharacterHitboxData(P1C3Hitboxes, P1C3HitboxCount, P1Character3Data);
	GetCharacterHitboxData(P2C1Hitboxes, P2C1HitboxCount, P2Character1Data);
	GetCharacterHitboxData(P2C2Hitboxes, P2C2HitboxCount, P2Character2Data);
	GetCharacterHitboxData(P2C3Hitboxes, P2C3HitboxCount, P2Character3Data);

}

void RemoveAllInstalls()
{

	//Player 1 Character 1.
	*((FighterInstall*)(P1Character1Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character1Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P1Character1Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character1Data + 0x1770)) = EmptyInstall;

	*((FighterInstall*)(P1Character2Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character2Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P1Character2Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character2Data + 0x1770)) = EmptyInstall;

	*((FighterInstall*)(P1Character3Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character3Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P1Character3Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P1Character3Data + 0x1770)) = EmptyInstall;

	*((FighterInstall*)(P2Character1Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character1Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P2Character1Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character1Data + 0x1770)) = EmptyInstall;

	*((FighterInstall*)(P2Character2Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character2Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P2Character2Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character2Data + 0x1770)) = EmptyInstall;

	*((FighterInstall*)(P2Character3Data + 0x15F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character3Data + 0x1670)) = EmptyInstall;
	*((FighterInstall*)(P2Character3Data + 0x16F0)) = EmptyInstall;
	*((FighterInstall*)(P2Character3Data + 0x1770)) = EmptyInstall;


}

bool CheckIfDead(uint64_t PlayerPtr)
{

	uint64_t YHP = 0;
	uint64_t RHP = 0;

	YHP = *(float*)(PlayerPtr + 0x1550);
	RHP = *(float*)(PlayerPtr + 0x1558);

	if (YHP == 0 && RHP == 0) { return true; }
	else { return false; }
}

static void ForJean(uint64_t PlayerPtr)
{
	int DPOnA = 1;
	int DPOnB = 0;

	*(FighterInstall*)(P1Character1Data + 0x15F0) = DarkPhoenixInstall;
	*(int*)(P1Character1Data + 0x6930) = DPOnA;
	*(int*)(P1Character1Data + 0x1548) = DPOnA;
	*(int*)(P1Character1Data + 0x1588) = DPOnB;

	Sleep(16.67);
}

void TheReapersScythe(uint64_t PlayerPtr)
{
	int FlagA = 89;
	int FlagB = 0;
	int FlagC = 1050672;
	int FlagD = 85;
	int FlagDGr = 0x50;
	int FlagE = 87;
	int FlagEGr = 0x42;
	int FlagF = 131104;//0x20020 AIR
	int FlagFGr = 131073;//0x20020 Ground
	int FlagG = 73728;
	int FlagGGr = 65536;
	int FlagH = 525313;
	int FlagHGr = 81922;
	int FlagI = 131104;
	int FlagJ = 73404422;
	int FlagJGr = 100663298;

	char PrevAGState = 0;
	char PrevTagState = 0;
	//Air/Ground State.

	PrevAGState = *(char*)(PlayerPtr + 0x14F4);
	PrevTagState = *(char*)(PlayerPtr + 0x14F0);

	if (PrevAGState == 20)
	{

		*(int*)(PlayerPtr + 0x14F4) = FlagF;

		//Something Part 1.
		*(int*)(PlayerPtr + 0x1504) = FlagG;

		//Something Part 2.
		*(int*)(PlayerPtr + 0x1508) = FlagH;

		Sleep(15);

		//Sets Health and Red Health to 0.
		*(int*)(PlayerPtr + 0x1550) = FlagB;
		*(int*)(PlayerPtr + 0x1558) = FlagB;

		//Action/Anm thing.
		*(int*)(PlayerPtr + 0x1310) = FlagD;

		//if (!WriteProcessMemory(hProcess, (LPVOID*)(PlayerPtr + 0x1314), &FlagE, sizeof(int), NULL))
		*(int*)(PlayerPtr + 0x1314) = FlagE;

		Sleep(15);

		//TagState Flag Thing.
		*(int*)(PlayerPtr + 0x14F0) = FlagC;

		//I dunno what this is.
		*(int*)(PlayerPtr + 0x14F8) = FlagJ;
	}
	else
	{
		*(int*)(PlayerPtr + 0x14F4) = FlagFGr;

		//Something Part 1.
		*(int*)(PlayerPtr + 0x1504) = FlagGGr;

		//Something Part 2.
		*(int*)(PlayerPtr + 0x1508) = FlagHGr;


		Sleep(15);

		//Sets Health and Red Health to 0.
		*(int*)(PlayerPtr + 0x1550) = FlagB;
		*(int*)(PlayerPtr + 0x1558) = FlagB;

		//Action/Anm thing.
		*(int*)(PlayerPtr + 0x1310) = FlagDGr;
		*(int*)(PlayerPtr + 0x1314) = FlagEGr;

		Sleep(15);

		if (PrevTagState == 01) {
			//TagState Flag Thing.
			*(int*)(PlayerPtr + 0x14F0) = FlagC;

			//I dunno what this is.
			*(int*)(PlayerPtr + 0x14F8) = FlagJGr;
		}
		else
		{
			//TagState Flag Thing.
			*(int*)(PlayerPtr + 0x14F0) = FlagC;

			//I dunno what this is.
			*(int*)(PlayerPtr + 0x14F8) = FlagJ;

		}
	}

}

void TheKillingFloor()
{
	GetPlayerData();
	int FlagA = 89;
	int FlagB = 0;
	int FlagC = 1050672;
	int FlagD = 85;
	int FlagE = 87;
	int FlagF = 131104;
	int FlagG = 73728;
	int FlagH = 525313;
	int FlagI = 131104;
	int FlagJ = 73404422;
	//char FlagK = 131104;

	if (DeathSiteY > 0)
	{
		if (KOActiveCharacterAtStart)
		{
			//Checks for Jean and activates Dark Phoenix before KOing.
			GetCharacterIDs();
			if (P1Character1ID == 36)
			{

				int DPOnA = 1;
				int DPOnB = 0;



				*(FighterInstall*)(P1Character1Data + 0x15F0) = DarkPhoenixInstall;
				*(int*)(P1Character1Data + 0x6930) = DPOnA;
				*(int*)(P1Character1Data + 0x1548) = DPOnA;
				*(int*)(P1Character1Data + 0x1588) = DPOnB;

				Sleep(16.67);
			}


			*(float*)(P1Character1Data + 0x50) = DeathSiteX;
			*(float*)(P1Character1Data + 0x54) = DeathSiteY;

			//Air/Ground State.


			//Something Part 1.


			//Something Part 2.


			*(int*)(P1Character1Data + 0x14F4) = FlagF;
			*(int*)(P1Character1Data + 0x1504) = FlagG;
			*(int*)(P1Character1Data + 0x1508) = FlagH;

			Sleep(15);
			//Sets Health and Red Health to 0.


			*(int*)(P1Character1Data + 0x1550) = FlagB;
			*(int*)(P1Character1Data + 0x1558) = FlagB;

			Sleep(15);

			//Action/Anm thing.

			*(int*)(P1Character1Data + 0x1310) = FlagD;
			*(int*)(P1Character1Data + 0x1314) = FlagE;


			//TagState Flag Thing.

			//I dunno what this is.


			*(int*)(P1Character1Data + 0x14F0) = FlagC;
			*(int*)(P1Character1Data + 0x14F8) = FlagJ;

		}
		if (KOActiveOpponentAtStart)
		{
			//Checks for Jean and activates Dark Phoenix before KOing.
			GetCharacterIDs();
			if (P2Character1ID == 36)
			{

				int DPOnA = 1;
				int DPOnB = 0;


				*(FighterInstall*)(P2Character1Data + 0x15F0) = DarkPhoenixInstall;
				*(int*)(P2Character1Data + 0x6930) = DPOnA;
				*(int*)(P2Character1Data + 0x1548) = DPOnA;
				*(int*)(P2Character1Data + 0x1588) = DPOnB;

				Sleep(16.67);
			}

			//X Coordinate.

			//Y Coordinate.

			*(float*)(P2Character1Data + 0x50) = DeathSiteX;
			*(float*)(P2Character1Data + 0x54) = DeathSiteY;

			//Air/Ground State.


			//Something Part 1.


			//Something Part 2.


			*(int*)(P2Character1Data + 0x14F4) = FlagF;
			*(int*)(P2Character1Data + 0x1504) = FlagG;
			*(int*)(P2Character1Data + 0x1508) = FlagH;

			Sleep(15);
			//Sets Health and Red Health to 0.


			*(int*)(P2Character1Data + 0x1550) = FlagB;
			*(int*)(P2Character1Data + 0x1558) = FlagB;

			Sleep(15);

			//Action/Anm thing.

			*(int*)(P2Character1Data + 0x1310) = FlagD;
			*(int*)(P2Character1Data + 0x1314) = FlagE;


			//TagState Flag Thing.


			//I dunno what this is.


			*(int*)(P2Character1Data + 0x14F0) = FlagC;
			*(int*)(P2Character1Data + 0x14F8) = FlagJ;

		}
	}
	else
	{
		if (KOActiveCharacterAtStart)
		{

			//Checks for Jean and activates Dark Phoenix before KOing.
			GetCharacterIDs();
			if (P1Character1ID == 36)
			{

				int DPOnA = 1;
				int DPOnB = 0;


				*(FighterInstall*)(P1Character1Data + 0x15F0) = DarkPhoenixInstall;
				*(int*)(P1Character1Data + 0x6930) = DPOnA;
				*(int*)(P1Character1Data + 0x1548) = DPOnA;
				*(int*)(P1Character1Data + 0x1588) = DPOnB;
				Sleep(16.67);
			}


			//Sets Health and Red Health to 0.


			*(int*)(P1Character1Data + 0x1550) = FlagB;
			*(int*)(P1Character1Data + 0x1558) = FlagB;

			Sleep(16.67);

			//X Coordinate.


			*(float*)(P1Character1Data + 0x50) = DeathSiteX;

			//Action/Anm thing.


			*(int*)(P1Character1Data + 0x1310) = FlagA;
			*(int*)(P1Character1Data + 0x1314) = FlagA;


			//TagState Flag Thing.


			*(int*)(P1Character1Data + 0x14F0) = FlagC;

		}
		if (KOActiveOpponentAtStart)
		{

			//Checks for Jean and activates Dark Phoenix before KOing.
			GetCharacterIDs();
			if (P2Character1ID == 36)
			{

				int DPOnA = 1;
				int DPOnB = 0;


				*(FighterInstall*)(P2Character1Data + 0x15F0) = DarkPhoenixInstall;
				*(int*)(P2Character1Data + 0x6930) = DPOnA;
				*(int*)(P2Character1Data + 0x1548) = DPOnA;
				*(int*)(P2Character1Data + 0x1588) = DPOnB;
				Sleep(16.67);
			}


			//Sets Health and Red Health to 0.


			*(int*)(P2Character1Data + 0x1550) = FlagB;
			*(int*)(P2Character1Data + 0x1558) = FlagB;

			Sleep(16.67);

			//X Coordinate.


			*(float*)(P2Character1Data + 0x50) = DeathSiteX;

			//Action/Anm thing.


			*(int*)(P2Character1Data + 0x1310) = FlagA;
			*(int*)(P2Character1Data + 0x1314) = FlagA;


			//TagState Flag Thing.


			*(int*)(P2Character1Data + 0x14F0) = FlagC;

		}
	}

}

void DeathDelay()
{



	if (FrameDelayofDeath > 0)
	{
		Sleep(FrameDelayofDeath * 16.67);
		TheKillingFloor();
	}
	else
	{
		TheKillingFloor();
	}



}

void KOToggles()
{
	int FlagB = 0;
	int FlagC = 1050672;
	int FlagD = 85;
	int FlagE = 87;
	int FlagF = 131104;
	int FlagG = 73728;
	int FlagH = 525313;
	int FlagJ = 73404422;

	GetPlayerData();

	if (Player1Character1Dead == true)
	{
		//Checks if character is already dead.
		if (CheckIfDead(P1Character1Data))
		{

		}
		else
		{
			GetCharacterIDs();
			if (P1Character1ID == 36)
			{
				ForJean(P1Character1Data);
			}
			TheReapersScythe(P1Character1Data);
		}


	}
	else {}

	if (Player1Character2Dead == true)
	{
		if (CheckIfDead(P1Character2Data))
		{

		}
		else
		{
			GetCharacterIDs();
			if (P1Character2ID == 36)
			{
				ForJean(P1Character2Data);
			}
			TheReapersScythe(P1Character2Data);
		}
	}
	else {}

	if (Player1Character3Dead == true)
	{
		if (CheckIfDead(P1Character3Data))
		{

		}
		else
		{
			GetCharacterIDs();
			if (P1Character3ID == 36)
			{
				ForJean(P1Character3Data);
			}
			TheReapersScythe(P1Character3Data);
		}
	}
	else {}

	if (Player2Character1Dead == true)
	{
		if (CheckIfDead(P2Character1Data))
		{

		}
		else
		{
			GetCharacterIDs();
			if (P2Character1ID == 36)
			{
				ForJean(P2Character1Data);
			}
			TheReapersScythe(P2Character1Data);
		}
	}
	else {}

	if (Player2Character2Dead == true)
	{
		if (CheckIfDead(P2Character2Data))
		{

		}
		else {
			GetCharacterIDs();
			if (P2Character2ID == 36)
			{
				ForJean(P2Character2Data);
			}
			TheReapersScythe(P2Character2Data);
		}
	}
	else {}

	if (Player2Character3Dead == true)
	{
		if (CheckIfDead(P2Character3Data))
		{

		}
		else {
			GetCharacterIDs();
			if (P2Character3ID == 36)
			{
				ForJean(P2Character3Data);
			}
			TheReapersScythe(P2Character3Data);
		}
	}
	else {}

}

void GetHitstunTimers()
{

	//First get the Hitstun Timers and update the Max values if needed.
	P1C1GroundHitstunTimer = *(float*)(P1Character1Data + 0x63EC);
	P1C1AirHitstunTimer = *(float*)(P1Character1Data + 0x63F0);

	P1C2GroundHitstunTimer = *(float*)(P1Character2Data + 0x63EC);
	P1C2AirHitstunTimer = *(float*)(P1Character2Data + 0x63F0);

	P1C3GroundHitstunTimer = *(float*)(P1Character3Data + 0x63EC);
	P1C3AirHitstunTimer = *(float*)(P1Character3Data + 0x63F0);

	P2C1GroundHitstunTimer = *(float*)(P2Character1Data + 0x63EC);
	P2C1AirHitstunTimer = *(float*)(P2Character1Data + 0x63F0);

	P2C2GroundHitstunTimer = *(float*)(P2Character2Data + 0x63EC);
	P2C2AirHitstunTimer = *(float*)(P2Character2Data + 0x63F0);

	P2C3GroundHitstunTimer = *(float*)(P2Character3Data + 0x63EC);
	P2C2AirHitstunTimer = *(float*)(P2Character3Data + 0x63F0);

	if (P1C1GroundHitstunTimerMAX < P1C1GroundHitstunTimer)P1C1GroundHitstunTimerMAX = P1C1GroundHitstunTimer;
	if (P1C1AirHitstunTimerMAX < P1C1AirHitstunTimer)P1C1AirHitstunTimerMAX = P1C1AirHitstunTimer;

	if (P1C2GroundHitstunTimerMAX < P1C2GroundHitstunTimer)P1C2GroundHitstunTimerMAX = P1C2GroundHitstunTimer;
	if (P1C2AirHitstunTimerMAX < P1C2AirHitstunTimer)P1C2AirHitstunTimerMAX = P1C2AirHitstunTimer;

	if (P1C3GroundHitstunTimerMAX < P1C3GroundHitstunTimer)P1C3GroundHitstunTimerMAX = P1C3GroundHitstunTimer;
	if (P1C3AirHitstunTimerMAX < P1C3AirHitstunTimer)P1C3AirHitstunTimerMAX = P1C3AirHitstunTimer;

	if (P2C1GroundHitstunTimerMAX < P2C1GroundHitstunTimer)P2C1GroundHitstunTimerMAX = P2C1GroundHitstunTimer;
	if (P2C1AirHitstunTimerMAX < P2C1AirHitstunTimer)P2C1AirHitstunTimerMAX = P2C1AirHitstunTimer;

	if (P2C2GroundHitstunTimerMAX < P2C2GroundHitstunTimer)P2C2GroundHitstunTimerMAX = P2C2GroundHitstunTimer;
	if (P2C2AirHitstunTimerMAX < P2C2AirHitstunTimer)P2C2AirHitstunTimerMAX = P2C2AirHitstunTimer;

	if (P2C3GroundHitstunTimerMAX < P2C3GroundHitstunTimer)P2C3GroundHitstunTimerMAX = P2C3GroundHitstunTimer;
	if (P2C3AirHitstunTimerMAX < P2C3AirHitstunTimer)P2C3AirHitstunTimerMAX = P2C3AirHitstunTimer;

	//The Air/Ground States.
	P1C1AirGroundState = *(char*)(P1Character1Data + 0x14F4);
	P1C2AirGroundState = *(char*)(P1Character2Data + 0x14F4);
	P1C3AirGroundState = *(char*)(P1Character3Data + 0x14F4);
	P2C1AirGroundState = *(char*)(P2Character1Data + 0x14F4);
	P2C2AirGroundState = *(char*)(P2Character2Data + 0x14F4);
	P2C3AirGroundState = *(char*)(P2Character3Data + 0x14F4);

	//And then the Remaining hitstun frames (in floating point for some reason).
	P1C1GroundHitstunRelatedFlag = *(int*)(P1Character1Data + 0x4150);
	P1C1AirHitstunRelatedFlag = *(int*)(P1Character1Data + 0x414C);
	P1C1GroundRemaingHitstun = *(float*)(P1Character1Data + 0x4154);
	P1C1RemaingBlockstun = *(float*)(P1Character1Data + 0x4158);
	P1C1AirRemaingHitstun = *(float*)(P1Character1Data + 0x415C);

	P1C2GroundHitstunRelatedFlag = *(int*)(P1Character2Data + 0x4150);
	P1C2AirHitstunRelatedFlag = *(int*)(P1Character2Data + 0x414C);
	P1C2GroundRemaingHitstun = *(float*)(P1Character2Data + 0x4154);
	P1C2RemaingBlockstun = *(float*)(P1Character2Data + 0x4158);
	P1C2AirRemaingHitstun = *(float*)(P1Character2Data + 0x415C);

	P1C3GroundHitstunRelatedFlag = *(int*)(P1Character3Data + 0x4150);
	P1C3AirHitstunRelatedFlag = *(int*)(P1Character3Data + 0x414C);
	P1C3GroundRemaingHitstun = *(float*)(P1Character3Data + 0x4154);
	P1C3RemaingBlockstun = *(float*)(P1Character3Data + 0x4158);
	P1C3AirRemaingHitstun = *(float*)(P1Character3Data + 0x415C);

	P2C1GroundHitstunRelatedFlag = *(int*)(P2Character1Data + 0x4150);
	P2C1AirHitstunRelatedFlag = *(int*)(P2Character1Data + 0x414C);
	P2C1GroundRemaingHitstun = *(float*)(P2Character1Data + 0x4154);
	P2C1RemaingBlockstun = *(float*)(P2Character1Data + 0x4158);
	P2C1AirRemaingHitstun = *(float*)(P2Character1Data + 0x415C);

	P2C2GroundHitstunRelatedFlag = *(int*)(P2Character2Data + 0x4150);
	P2C2AirHitstunRelatedFlag = *(int*)(P2Character2Data + 0x414C);
	P2C2RemaingBlockstun = *(float*)(P2Character2Data + 0x4158);
	P2C2GroundRemaingHitstun = *(float*)(P2Character2Data + 0x4154);
	P2C2AirRemaingHitstun = *(float*)(P2Character2Data + 0x415C);


	P2C3GroundHitstunRelatedFlag = *(int*)(P2Character3Data + 0x4150);
	P2C3AirHitstunRelatedFlag = *(int*)(P2Character3Data + 0x414C);
	P2C3GroundRemaingHitstun = *(float*)(P2Character3Data + 0x4154);
	P2C3RemaingBlockstun = *(float*)(P2Character3Data + 0x4158);
	P2C3AirRemaingHitstun = *(float*)(P2Character3Data + 0x415C);

	//Pushblock timers.
	 P1C1PushblockTimer = *(float*)(P1Character1Data + 0x41a8);
	 P1C2PushblockTimer = *(float*)(P1Character2Data + 0x41a8);
	 P1C3PushblockTimer = *(float*)(P1Character3Data + 0x41a8);
	 P2C1PushblockTimer = *(float*)(P2Character1Data + 0x41a8);
	 P2C2PushblockTimer = *(float*)(P2Character2Data + 0x41a8);
	 P2C3PushblockTimer = *(float*)(P2Character3Data + 0x41a8);

}

void WackyStuff()
{
	uint64_t LayerA = 0;
	uint64_t LayerB = 0;
	//ReadProcessMemory(hProcess, (LPVOID*)0x140E17698, &LayerA, sizeof(uint64_t), 0);

	LayerA = *(uint64_t*)_addr(0x140E17698);

	//ReadProcessMemory(hProcess, (LPVOID*)(LayerA + 0x88), &LayerB, sizeof(uint64_t), 0);
	//ReadProcessMemory(hProcess, (LPVOID*)(LayerB), &DebugPointerOfSorts, sizeof(uint64_t), 0);
	LayerB = *(uint64_t*)_addr(LayerA + 0x88);
	DebugPointerOfSorts = *(uint64_t*)_addr(LayerB);

	if (DebugPointerOfSorts == 0x140b1f450)
	{
		float NoTime = 0;
		*(float*)(LayerB + 0x40) = NoTime;
		//if (!WriteProcessMemory(hProcess, (LPVOID*)(LayerB + 0x40), &NoTime, sizeof(float), NULL))
		//{

		//}
	}

}

//Reset Hitstun Max Timers.
static void ResetMaxTimers()
{
	P1C1GroundHitstunTimerMAX = 0.0;
	P1C1AirHitstunTimerMAX = 0.0;
	P1C2GroundHitstunTimerMAX = 0.0;
	P1C2AirHitstunTimerMAX = 0.0;
	P1C3GroundHitstunTimerMAX = 0.0;
	P1C3AirHitstunTimerMAX = 0.0;
	P2C1GroundHitstunTimerMAX = 0.0;
	P2C1AirHitstunTimerMAX = 0.0;
	P2C2GroundHitstunTimerMAX = 0.0;
	P2C2AirHitstunTimerMAX = 0.0;
	P2C3GroundHitstunTimerMAX = 0.0;
	P2C3AirHitstunTimerMAX = 0.0;

	P1C1GroundRemaingHitstunMAX = 0.0;
	P1C1AirRemaingHitstunMAX = 0.0;
	P1C2GroundRemaingHitstunMAX = 0.0;
	P1C2AirRemaingHitstunMAX = 0.0;
	P1C3GroundRemaingHitstunMAX = 0.0;
	P1C3AirRemaingHitstunMAX = 0.0;
	P2C1GroundRemaingHitstunMAX = 0.0;
	P2C1AirRemaingHitstunMAX = 0.0;
	P2C2GroundRemaingHitstunMAX = 0.0;
	P2C2AirRemaingHitstunMAX = 0.0;
	P2C3GroundRemaingHitstunMAX = 0.0;
	P2C3AirRemaingHitstunMAX = 0.0;

}

//Carries over changes To restart.
void RestartWithChanges()
{
	ChangeFrankLevel(FrankLevel);
	ResetMaxTimers();
	if (Turnabout == true)
	{
		Objection();
	}
	if (DarkPhoenix == true)
	{
		PopTheBird();
	}
	if (LockEvidence == true)
	{
		ChangeWrightEvidence();
	}
	ChangeMODOKUnderstanding(MODOKLOU);
	SetDormSpellLevels();
	SetGameSpeed(1);
	SetGlobalPlayerSpeed();
	EndlessInstallBoolUpdate();
	SetDeadpoolTeleport();
	JammingToggleRestart();
	if (BreakGlassesAtRestart == true)
	{
		BreakWeskerGlasses();
	}
}

//Updates things every frame.
void TickUpdates()
{
	if (EndlessXFactorP1 == true || EndlessXFactorP2 == true)
	{
		EndlessXFactorUpdate();
	}

	if (DormSpellSet == true)
	{
		if (CheckTheMode() == true)
		{
			if (LockDormSpells)
			{
				SetDormSpellLevels();
			}
		}
	}

	if (EndlessInstalls == true)
	{
		if (CheckTheMode() == true)
		{
			EndlessInstallBoolUpdate();
		}
	}

	if (FreezeDeadpoolTPCounter == true)
	{
		if (CheckTheMode() == true)
		{
			SetDeadpoolTeleport();
		}
	}

	if (DarkPhoenix == true)
	{
		PopTheBird();
	}

	if (Turnabout == true)
	{
		Objection();
	}

	if (VergilSpiralSwordsForever == true)
	{
		VergilSpiralSwords();
	}

	if (LockMODOKLOU == true)
	{
		ChangeMODOKUnderstanding(MODOKLOU);
	}

	if (LockP1Meter == true)
	{
		float P1MeterToFloat = P1Meter;
		*(float*)(team1ptr + 0x78) = P1MeterToFloat;
		//if (!WriteProcessMemory(hProcess, (LPVOID*)(team1ptr + 0x78), &P1MeterToFloat, sizeof(P1MeterToFloat), NULL))
		//{

		//}
	}

	if (LockP2Meter == true)
	{
		float P2MeterToFloat = P2Meter;
		*(float*)(team2ptr + 0x78) = P2MeterToFloat;
		//if (!WriteProcessMemory(hProcess, (LPVOID*)(team2ptr + 0x78), &P2MeterToFloat, sizeof(P2MeterToFloat), NULL))
		//{

		//}
	}

	if (P1C1Jammed == true || P1C2Jammed == true || P1C3Jammed == true || P2C1Jammed == true || P2C2Jammed == true || P2C3Jammed == true)
	{
		JammingToggle();
	}

	if (LockEvidence == true)
	{
		ChangeWrightEvidence();
	}

	LeftSideInputDisplay();
}

void ResetSettings()
{
	SetTrainingInputDelay(0);
	if (GameMode == 5)
	{
		if (Player1CharNodeTree == 0 && Player2CharNodeTree == 0)
		{
			GetMainPointers();
			GetPlayerData();
			GetCharacterIDs();
			p1Pos = -125.0f;
			p2Pos = 125.0f;
			MODOKLOU = 1;
			FrankLevel = 1;
			PrestigePoints = 0.0;
			WrightEvidenceA = -1;
			WrightEvidenceB = -1;
			WrightEvidenceC = -1;
			SaveStateSlot = 0;
			DormRed = 0;
			DormBlue = 0;
			DormSpellSet = false;
			EndlessInstalls = false;
			DeadpoolTeleportCount = 0;
			FreezeDeadpoolTPCounter = false;
			P1Character1Dead = false;
			P1Character2Dead = false;
			P1Character3Dead = false;
			P2Character1Dead = false;
			P2Character2Dead = false;
			P2Character3Dead = false;
			EndlessXFactor = false;
			EndlessXFactorP1 = false;
			EndlessXFactorP2 = false;
			SpecialFeature = false;
			HitboxDisplay = false;
			SetIndividualHP = false;
			AlsoSetRedHealth = false;
			P1Char1Health = 1.0;
			P1Char1RedHealth = 1.0;
			P1Char2Health = 1.0;
			P1Char2RedHealth = 1.0;
			P1Char3Health = 1.0;
			P1Char3RedHealth = 1.0;
			P2Char1Health = 1.0;
			P2Char1RedHealth = 1.0;
			P2Char2Health = 1.0;
			P2Char2RedHealth = 1.0;
			P2Char3Health = 1.0;
			P2Char3RedHealth = 1.0;
			P1Char1HealthNew = 1.0;
			P1Char2HealthNew = 1.0;
			P1Char3HealthNew = 1.0;
			P2Char1HealthNew = 1.0;
			P2Char2HealthNew = 1.0;
			P2Char3HealthNew = 1.0;
			P1Char1Slow = false;
			P1Char2Slow = false;
			P1Char3Slow = false;
			P2Char1Slow = false;
			P2Char2Slow = false;
			P2Char3Slow = false;
			DarkPhoenix = false;
			Turnabout = false;
			LockMODOKLOU = false;
			P1C1MaxHP = 0;
			P1C2MaxHP = 0;
			P1C3MaxHP = 0;
			P2C1MaxHP = 0;
			P2C2MaxHP = 0;
			P2C3MaxHP = 0;
			CharacterSpeed = 1.0;
			ModifyGameSpeed = false;
			GameSpeed = 1.0;
			QuickRestartType = 3;
			selected_item = "Nothing";
			selected_itemTwo = "Nothing";
			selected_itemThree = "Nothing";
			P1C1Slot2Free = false;
			P1C1Slot3Free = false;
			P1C1Slot4Free = false;
			P1C1Slot5Free = false;
			P1C2Slot2Free = false;
			P1C2Slot3Free = false;
			P1C2Slot4Free = false;
			P1C2Slot5Free = false;
			P1C3Slot2Free = false;
			P1C3Slot3Free = false;
			P1C3Slot4Free = false;
			P1C3Slot5Free = false;
			P2C1Slot2Free = false;
			P2C1Slot3Free = false;
			P2C1Slot4Free = false;
			P2C1Slot5Free = false;
			P2C2Slot2Free = false;
			P2C2Slot3Free = false;
			P2C2Slot4Free = false;
			P2C2Slot5Free = false;
			P2C3Slot2Free = false;
			P2C3Slot3Free = false;
			P2C3Slot4Free = false;
			P2C3Slot5Free = false;
			P1C1Jammed = false;
			P1C2Jammed = false;
			P1C3Jammed = false;
			P2C1Jammed = false;
			P2C2Jammed = false;
			P2C3Jammed = false;
			P1C1JammedAlready = false;
			P1C2JammedAlready = false;
			P1C3JammedAlready = false;
			P2C1JammedAlready = false;
			P2C2JammedAlready = false;
			P2C3JammedAlready = false;
			P1Meter = 10000;
			P2Meter = 10000;
			P1C1JammedSlot = 0;
			P1C2JammedSlot = 0;
			P1C3JammedSlot = 0;
			P2C1JammedSlot = 0;
			P2C2JammedSlot = 0;
			P2C3JammedSlot = 0;
			KOActiveCharacterAtStart = false;
			KOActiveOpponentAtStart = false;
			FrameDelayofDeath = 0;
			DeathSiteX = 0.0;
			DeathSiteY = 0.0;
			Player1Character1Dead = false;
			Player1Character2Dead = false;
			Player1Character3Dead = false;
			Player2Character1Dead = false;
			Player2Character2Dead = false;
			Player2Character3Dead = false;
			P1Char1Speed = 1.0;
			P1Char2Speed = 1.0;
			P1Char3Speed = 1.0;
			P2Char1Speed = 1.0;
			P2Char2Speed = 1.0;
			P2Char3Speed = 1.0;
			MoveInputDisplay = false;
			LockEvidence = false;
			LockP1Meter = false;
			LockP2Meter = false;
			AlsoSetRedHealthP1 = false;
			AlsoSetRedHealthP2 = false;
			VergilSpiralSwordsForever = false;
			LockDormSpells = false;
		}


		ResetGameSpeed();
		SetGlobalPlayerSpeed();
		RemoveAllInstalls();
	}

}

//Saves Raw Replay Data
void SaveReplayP1()
{

	uint64_t block3 = *(uint64_t*)_addr(0x140D510A0);
	uint64_t P1RecordingData = *(uint64_t*)_addr(block3 + 0x90);
	//int P1RecordingFrameTotal = *(uintptr_t*)_addr(P1RecordingData + 0x40);
	uint64_t P1RecordingRawInput = *(uint64_t*)_addr(P1RecordingData + 0x44);

	Recording P1Recording = {
	*(uint64_t*)_addr(P1RecordingData + 0x40),

	};
	//*P1Recording.FrameCount = *(uintptr_t*)_addr(P1RecordingData + 0x40);



}

//Based on the hook by SanHKHaan. Modified for use with multiple slots.
namespace
{
	struct DummyRecording
	{
		uint8_t (*frames)[ReplayBufferSize];
		bool& available;
		int& length;
	};

	const DummyRecording DummyRecordings[] = {
		{ replayBuffer2, replayAvailableP2, recordedLengthP2 },
		{ replayBuffer4, replayAvailable2P2, recordedLength2P2 },
		{ replayBuffer6, replayAvailable3P2, recordedLength3P2 },
		{ replayBuffer8, replayAvailable4P2, recordedLength4P2 },
		{ replayBuffer10, replayAvailable5P2, recordedLength5P2 },
	};

	struct ReplayPositions
	{
		const int& p1;
		int& p2;
		const int& p1Length;
	};

	const ReplayPositions RecordingPositions[] = {
		{ recordReplayIndexP1, recordReplayIndexP2, recordedLengthP1 },
		{ recordReplayIndex2P1, recordReplayIndex2P2, recordedLength2P1 },
		{ recordReplayIndex3P1, recordReplayIndex3P2, recordedLength3P1 },
		{ recordReplayIndex4P1, recordReplayIndex4P2, recordedLength4P1 },
		{ recordReplayIndex5P1, recordReplayIndex5P2, recordedLength5P1 },
	};

	constexpr size_t PlayerInputStride = 0x2c0;
	constexpr uintptr_t FightInputConversionFunction = 0x14002da30;
	constexpr uintptr_t ControllerManagerAddress = 0x140d510a0;
	constexpr uintptr_t GetControllerForPlayer = 0x14025ac40;
	constexpr uintptr_t ReadControllerButtons = 0x1402b3700;
	constexpr uintptr_t BattleFrameOffset = 0xf0;
	// Tagged frames share the existing .dat frame size and travel through the same slots.
	constexpr uint8_t DummyControllerFrameTag[] = { 'U', 'M', 'V', 'C', '3', 'P', '2', 1 };
	bool dummyControllerInputHookInstalled = false;
	std::atomic<bool> dummyCaptureGameFocused{ false };
	std::atomic<int> trainingInputDelay{ 0 };
	std::atomic<bool> clearTrainingInputDelay{ false };
	bool playingBackP1Input = false;

	uint32_t DelayPlayerInput(uint32_t input, bool liveInput)
	{
		struct History
		{
			uintptr_t action = 0;
			uint32_t frame = 0;
			int delay = 0;
			int samples = 0;
			size_t next = 0;
			uint32_t output = 0;
			std::array<uint32_t, MaxTrainingInputDelay> inputs{};
		};
		static History history;
		const int delay = trainingInputDelay.load(std::memory_order_relaxed);
		const bool focused = dummyCaptureGameFocused.load(std::memory_order_relaxed);
		const auto action = delay && focused && liveInput
			? TrainingTeamEditor::GetFightingAction() : 0;
		const bool clear = clearTrainingInputDelay.exchange(false, std::memory_order_relaxed);
		if (!action)
		{
			history.action = 0;
			return input;
		}

		const auto frame = *reinterpret_cast<const uint32_t*>(action + BattleFrameOffset);
		if (clear || action != history.action || delay != history.delay
			|| frame < history.frame || frame - history.frame > 1)
		{
			history.action = action;
			history.delay = delay;
			history.samples = 0;
			history.next = 0;
		}
		else if (frame == history.frame)
		{
			return history.output;
		}

		// The fight input can be read several times without advancing the battle frame.
		history.frame = frame;
		history.output = history.samples == delay ? history.inputs[history.next] : 0;
		history.inputs[history.next] = input;
		history.next = (history.next + 1) % delay;
		history.samples = (std::min)(history.samples + 1, delay);
		return history.output;
	}

	struct DummyControllerCapture
	{
		uintptr_t action = 0;
		int slot = 0;
		int length = 0;
		std::optional<uint32_t> lastFrame;
		std::array<uint32_t, ReplayLength> buttons{};
		bool seenNeutral = false;
		bool loggedDelivery = false;
	};

	DummyControllerCapture dummyControllerCapture;
	std::optional<uint32_t> liveDummyButtons;
	std::optional<uint32_t> playbackP1Buttons;
	std::optional<uint32_t> playbackP2Buttons;
	std::optional<uint32_t> presetP2Buttons;

	constexpr const char* DummyMoveGrid[DummyMoveGridSide * DummyMoveGridSide] = {
		"5L",   "5M",   "5H",   "5S",   "44",     "66",
		"2L",   "2M",   "2H",   "2S",   "1",      "4",
		"6L",   "6M",   "6H",   "6S",   "8",      "9",
		"236L", "236M", "236H", "236S", "236L+M", "236M+H",
		"214L", "214M", "214H", "214S", "214L+M", "214M+H",
		"623L", "623M", "623H", "623S", "22L",    "22M",
	};
	constexpr uint32_t InputRight = 0x1;
	constexpr uint32_t InputLeft = 0x2;
	constexpr uint32_t InputUp = 0x4;
	constexpr uint32_t InputDown = 0x8;
	constexpr uint32_t InputLight = 0x10;
	constexpr uint32_t InputMedium = 0x20;
	constexpr uint32_t InputHeavy = 0x40;
	constexpr uint32_t InputSpecial = 0x80;
	constexpr uint32_t InputAssist1 = 0x100;
	constexpr uint32_t InputAssist2 = 0x200;
	constexpr uint32_t MoveButtonMask = InputLight | InputMedium | InputHeavy | InputSpecial | InputAssist1 | InputAssist2;
	constexpr uint32_t FighterFacingLeft = 0x200000;
	constexpr int MoveStepFrames = 2;
	constexpr size_t MaxMoveDirections = 12;

	struct DummyMoveSequence
	{
		// A repeated direction needs a neutral step to register as a second press.
		std::array<uint32_t, MaxMoveDirections * MoveStepFrames * 2 + 1> frames{};
		int length = 0;
	};

	const char* ReactionMoveInput(const DummyReaction& reaction)
	{
		if (reaction.move == CustomDummyMove)
			return reaction.customInput.data();
		if (reaction.move >= 0 && reaction.move < static_cast<int>(std::size(DummyMoveGrid)))
			return DummyMoveGrid[reaction.move];
		return "";
	}

	uint32_t MoveButton(char button)
	{
		switch (button)
		{
		case 'L': case 'l': return InputLight;
		case 'M': case 'm': return InputMedium;
		case 'H': case 'h': return InputHeavy;
		case 'S': case 's': return InputSpecial;
		default: return 0;
		}
	}

	std::optional<DummyMoveSequence> ParseDummyMove(std::string_view notation)
	{
		std::array<char, DummyInputCapacity> compact{};
		size_t size = 0;
		for (const char ch : notation)
		{
			if (ch == ' ' || ch == '\t')
				continue;
			if (size == compact.size())
				return std::nullopt;
			compact[size++] = ch;
		}
		notation = std::string_view(compact.data(), size);

		constexpr uint32_t directions[] = {
			InputDown | InputLeft, InputDown, InputDown | InputRight,
			InputLeft, 0, InputRight,
			InputUp | InputLeft, InputUp, InputUp | InputRight,
		};
		std::array<uint32_t, MaxMoveDirections> motion{};
		size_t count = 0;
		while (!notation.empty() && notation.front() >= '1' && notation.front() <= '9')
		{
			if (count == motion.size())
				return std::nullopt;
			motion[count++] = directions[notation.front() - '1'];
			notation.remove_prefix(1);
		}

		uint32_t buttons = 0;
		while (!notation.empty())
		{
			uint32_t button = MoveButton(notation.front());
			if (notation.size() >= 2 && (notation.front() == 'A' || notation.front() == 'a'))
			{
				if (notation[1] == '1' || notation[1] == '2')
				{
					button = notation[1] == '1' ? InputAssist1 : InputAssist2;
					notation.remove_prefix(1);
				}
			}
			if (!button || (buttons & button))
				return std::nullopt;
			buttons |= button;
			notation.remove_prefix(1);
			if (notation.empty())
				break;
			if (notation.front() != '+' || notation.size() == 1)
				return std::nullopt;
			notation.remove_prefix(1);
		}
		if (!count && !buttons)
			return std::nullopt;
		if (!count)
			count = 1;

		DummyMoveSequence sequence;
		for (size_t step = 0; step < count; ++step)
		{
			const auto direction = motion[step];
			if (step && direction && direction == motion[step - 1])
				sequence.length += MoveStepFrames;
			const auto input = direction | (step + 1 == count ? buttons : 0);
			for (int frame = 0; frame < MoveStepFrames; ++frame)
				sequence.frames[sequence.length++] = input;
		}
		++sequence.length; // Release directions and buttons before handing control back.
		return sequence;
	}

	uint32_t FaceDummyInput(uint32_t input, uint32_t fighterFlags)
	{
		if (!(fighterFlags & FighterFacingLeft))
			return input;
		return (input & ~(InputLeft | InputRight)) | ((input & InputRight) << 1) | ((input & InputLeft) >> 1);
	}

	int GetP1Controller()
	{
		const auto manager = *reinterpret_cast<const uintptr_t*>(_addr(ControllerManagerAddress));
		return manager ? reinterpret_cast<int (*)(uintptr_t, int)>(_addr(GetControllerForPlayer))(manager, 0) : -1;
	}

	void StoreDummyControllerFrame(uint8_t* frame, uint32_t buttons)
	{
		memset(frame, 0, ReplayBufferSize);
		memcpy(frame, DummyControllerFrameTag, sizeof(DummyControllerFrameTag));
		memcpy(frame + sizeof(DummyControllerFrameTag), &buttons, sizeof(buttons));
	}

	void ApplyRecordingFrame(uint8_t* input, const uint8_t* frame, std::optional<uint32_t>& playbackButtons)
	{
		if (memcmp(frame, DummyControllerFrameTag, sizeof(DummyControllerFrameTag)) == 0)
		{
			uint32_t buttons;
			memcpy(&buttons, frame + sizeof(DummyControllerFrameTag), sizeof(buttons));
			playbackButtons = buttons;
			return;
		}
		playbackButtons.reset();
		memcpy(input, frame, ReplayBufferSize);
	}

	void FinishDummyControllerCapture(bool keep, const char* reason)
	{
		auto& capture = dummyControllerCapture;
		if (!capture.action)
			return;
		if (keep && capture.length)
		{
			const auto& recording = DummyRecordings[capture.slot - 1];
			for (int frame = 0; frame < capture.length; ++frame)
				StoreDummyControllerFrame(recording.frames[frame], capture.buttons[frame]);
			recording.length = capture.length;
			recording.available = true;
			RecordingPositions[capture.slot - 1].p2 = capture.length;
		}
		TrainingTeamEditor::TraceRecording(
			"dummy controller capture ended slot=%d frames=%d saved=%d delivered_to_p2=%d reason=%s",
			capture.slot, capture.length, keep && capture.length, capture.loggedDelivery, reason);
		capture.action = 0;
		recordingP2 = false;
		liveDummyButtons.reset();
	}

	void UpdateDummyControllerCapture(const uint8_t* input)
	{
		auto& capture = dummyControllerCapture;
		const auto action = TrainingTeamEditor::GetFightingAction();
		const auto controller = GetP1Controller();
		if (action != capture.action || controller < 0 || controller >= XUSER_MAX_COUNT)
		{
			FinishDummyControllerCapture(false, action != capture.action ? "combat_context_changed" : "p1_controller_unavailable");
			return;
		}

		const auto frame = *reinterpret_cast<const uint32_t*>(action + BattleFrameOffset);
		if (capture.lastFrame && frame < *capture.lastFrame)
		{
			FinishDummyControllerCapture(false, "battle_frame_reset");
			return;
		}
		if (!dummyCaptureGameFocused.load(std::memory_order_relaxed))
			return;

		if (capture.lastFrame == frame)
		{
			liveDummyButtons = capture.buttons[capture.length - 1];
			return;
		}
		const auto buttons = reinterpret_cast<uint32_t (*)(const uint8_t*, int)>(_addr(ReadControllerButtons))(input, controller);
		if (!capture.seenNeutral)
		{
			capture.seenNeutral = buttons == 0;
			liveDummyButtons = 0;
			return;
		}
		liveDummyButtons = buttons;
		if (!capture.length && !buttons)
			return;
		capture.lastFrame = frame;
		capture.buttons[capture.length++] = buttons;
		if (capture.length == 1)
			TrainingTeamEditor::TraceRecording("dummy controller first input slot=%d frame=%u port=%d",
				capture.slot, frame, controller);
		// Let the last recorded frame reach the fighter before returning control.
	}

	struct RecordingTrace
	{
		int slot = 0;
		unsigned players = 0;
		unsigned samples = 0;
		std::array<unsigned, 2> bufferChanges{};
		std::array<unsigned, 2> firstBufferChange{};
		std::array<std::array<uint8_t, ReplayBufferSize>, 2> previousInput{};
		std::array<TrainingPad::InputCounts, XUSER_MAX_COUNT> initialPads{};
	};

	RecordingTrace recordingTrace;

	unsigned PlayerMask(bool p1, bool p2)
	{
		return (p1 ? 1u : 0u) | (p2 ? 2u : 0u);
	}

	void TraceRecordingEnd(int slot, const char* reason)
	{
		const auto& trace = recordingTrace;
		const auto& positions = RecordingPositions[slot - 1];
		TrainingTeamEditor::TraceRecording(
			"capture ended slot=%d players=%u reason=%s samples=%u p1_buffer_changes=%u p2_buffer_changes=%u p1_first_change=%u p2_first_change=%u p1_index=%d p2_index=%d p1_length=%d p2_length=%d",
			slot, trace.players, reason, trace.samples, trace.bufferChanges[0], trace.bufferChanges[1],
			trace.firstBufferChange[0], trace.firstBufferChange[1], positions.p1, positions.p2,
			positions.p1Length, DummyRecordings[slot - 1].length);

		const auto pads = TrainingPad::ReadInputCounts();
		for (size_t index = 0; index < pads.size(); ++index)
		{
			const auto& first = trace.initialPads[index];
			const auto& last = pads[index];
			TrainingTeamEditor::TraceRecording("capture XInput index=%zu successful_polls=%u active_polls=%u suppressed_active_polls=%u",
				index, last.polls - first.polls, last.active - first.active, last.suppressed - first.suppressed);
		}
	}

	void TraceRecordingInput(int slot, unsigned players, const uint8_t* input)
	{
		auto& trace = recordingTrace;
		if (slot != trace.slot || players != trace.players)
		{
			if (trace.players)
				TraceRecordingEnd(trace.slot, slot == trace.slot ? "stopped" : "slot_changed");
			trace = {};
			trace.slot = slot;
			trace.players = players;
			if (players)
			{
				trace.initialPads = TrainingPad::ReadInputCounts();
				TrainingTeamEditor::TraceRecording("capture started slot=%d players=%u", slot, players);
			}
		}
		if (!players)
			return;

		for (size_t side = 0; side < trace.previousInput.size(); ++side)
		{
			const auto native = input + side * PlayerInputStride;
			auto& previous = trace.previousInput[side];
			if (trace.samples && memcmp(previous.data(), native, previous.size()) != 0)
			{
				if (trace.bufferChanges[side] == 0)
					trace.firstBufferChange[side] = trace.samples + 1;
				++trace.bufferChanges[side];
			}
			memcpy(previous.data(), native, previous.size());
		}
		++trace.samples;
	}

	enum class DummyRecovery { None, Hit, Block, Wakeup, Incoming };
	enum class FighterRecoveryTimer : uint32_t { GroundHit = 0, AirHit = 2 };
	constexpr uintptr_t RecoveryTimerOffset = 0x414c;
	constexpr uintptr_t GroundHitstunOffset = 0x4154;
	constexpr uintptr_t BlockstunOffset = 0x4158;
	constexpr uintptr_t AirHitstunOffset = 0x415c;
	constexpr uintptr_t FighterActionOffset = 0x1310;
	constexpr uintptr_t FighterActionFlagsOffset = 0x14f4;
	constexpr uintptr_t HitStateFlagsOffset = 0x14f8;
	constexpr uintptr_t HitRecoveryFlagsOffset = 0x14fc;
	constexpr uintptr_t FighterMotionFlagsOffset = 0x1504;
	constexpr uint32_t AirHitActive = 0x4;
	constexpr uint32_t AirHitLandingPending = 0x8;
	constexpr uint32_t AirHitRecoverySuppressed = 0x800000;
	constexpr uint32_t AirHitMotionSuppressed = 0x8000;
	constexpr uint32_t WakeupInProgress = 0x80000;
	constexpr uint32_t IncomingInProgress = 0x8000000;
	constexpr uint32_t IncomingInitialRestrictions = 0xa0000;
	constexpr uint32_t FighterAirborne = 0x20;
	constexpr uintptr_t P2MeterOffset = 0x610 + 0x78;
	constexpr uint32_t ChordObservationFrames = 8;

	struct DummyChordObservation
	{
		uint32_t frame;
		uint32_t action;
		float meter;
	};

	struct DummyReactionState
	{
		uintptr_t action = 0;
		uintptr_t fighter = 0;
		bool trackingIncoming = false;
		uint32_t frame = 0;
		DummyRecovery recovery = DummyRecovery::None;
		DummyRecovery event = DummyRecovery::None;
		DummyReaction reaction;
		DummyMoveSequence moveSequence;
		uint32_t recoveryFrame = 0;
		int playbackFrame = 0;
		const uint8_t* lastInput = nullptr;
		std::optional<uint32_t> lastMoveInput;
		std::optional<uint32_t> incomingPlaybackAction;
		std::optional<DummyChordObservation> chordObservation;
		bool chordSent = false;
	};

	DummyReactionState dummyReaction;

	const char* RecoveryName(DummyRecovery recovery)
	{
		switch (recovery)
		{
		case DummyRecovery::Hit: return "hit";
		case DummyRecovery::Block: return "block";
		case DummyRecovery::Wakeup: return "wakeup";
		case DummyRecovery::Incoming: return "incoming";
		default: return "none";
		}
	}

	const DummyReaction& ReactionSettings(DummyRecovery event)
	{
		switch (event)
		{
		case DummyRecovery::Hit: return DummyOnHit;
		case DummyRecovery::Block: return DummyOnBlock;
		case DummyRecovery::Wakeup: return DummyOnWakeup;
		case DummyRecovery::Incoming: return DummyOnIncoming;
		default:
			static constexpr DummyReaction disabled{};
			return disabled;
		}
	}

	void TraceDummyEnd(const char* reason, uint32_t frame)
	{
		const auto& state = dummyReaction;
		if (state.event != DummyRecovery::None)
			TrainingTeamEditor::TraceRecording("reaction ended event=%s slot=%d frame=%u played=%d reason=%s",
				RecoveryName(state.event), state.reaction.slot, frame, state.playbackFrame, reason);
	}

	std::array<uintptr_t, 3> GetDummyTeam()
	{
		const auto characters = *reinterpret_cast<const uintptr_t*>(_addr(0x140d44a70));
		const auto chain = characters ? *reinterpret_cast<const uintptr_t*>(characters + 0x328) : 0;
		const auto next = chain ? *reinterpret_cast<const uintptr_t*>(chain + 0x10) : 0;
		if (!next)
			return {};

		const auto second = *reinterpret_cast<const uintptr_t*>(next + 0x8);
		return {
			*reinterpret_cast<const uintptr_t*>(chain + 0x8),
			second,
			second ? *reinterpret_cast<const uintptr_t*>(second + 0x18) : 0,
		};
	}

	uintptr_t GetActiveDummy(const std::array<uintptr_t, 3>& fighters)
	{
		for (const auto fighter : fighters)
		{
			if (!fighter)
				continue;
			const auto tag = reinterpret_cast<const Fighter*>(fighter)->tagState;
			if (tag == Active || tag == Active2)
				return fighter;
		}
		return 0;
	}

	DummyRecovery ReadDummyRecovery(uintptr_t fighter, DummyRecovery previous, bool onWakeupEnabled)
	{
		if (onWakeupEnabled && (*reinterpret_cast<const uint32_t*>(fighter + FighterActionFlagsOffset) & WakeupInProgress))
			return DummyRecovery::Wakeup;

		// The native recovery update selects one timer and can leave inactive timers positive.
		const auto timer = *reinterpret_cast<const FighterRecoveryTimer*>(fighter + RecoveryTimerOffset);
		if (timer == FighterRecoveryTimer::GroundHit
			&& *reinterpret_cast<const float*>(fighter + GroundHitstunOffset) > 0.0f)
			return DummyRecovery::Hit;

		const auto hitFlags = *reinterpret_cast<const uint32_t*>(fighter + HitStateFlagsOffset);
		// Air hitstun can end just before the game enters wakeup on ground contact.
		const bool landingPending = onWakeupEnabled && previous == DummyRecovery::Hit
			&& (hitFlags & AirHitLandingPending);
		if (timer == FighterRecoveryTimer::AirHit
			&& ((hitFlags & AirHitActive) || landingPending)
			&& !(*reinterpret_cast<const uint32_t*>(fighter + HitRecoveryFlagsOffset) & AirHitRecoverySuppressed)
			&& !(*reinterpret_cast<const uint32_t*>(fighter + FighterMotionFlagsOffset) & AirHitMotionSuppressed)
			&& *reinterpret_cast<const float*>(fighter + AirHitstunOffset) > 0.0f)
			return DummyRecovery::Hit;
		return *reinterpret_cast<const float*>(fighter + BlockstunOffset) > 0.0f
			? DummyRecovery::Block : DummyRecovery::None;
	}

	void ApplyDummyReaction(uint8_t* p2Input, bool manualP2PlaybackOrRecording)
	{
		auto& state = dummyReaction;
		if (manualP2PlaybackOrRecording || (!DummyOnHit.IsConfigured() && !DummyOnBlock.IsConfigured()
			&& !DummyOnWakeup.IsConfigured() && !DummyOnIncoming.IsConfigured()))
		{
			TraceDummyEnd(manualP2PlaybackOrRecording ? "manual_p2" : "disabled", state.frame);
			state = {};
			return;
		}

		const auto action = TrainingTeamEditor::GetFightingAction();
		if (!action)
		{
			TraceDummyEnd("training_inactive", state.frame);
			state = {};
			return;
		}

		// The input hook can be used without advancing the battle frame.
		const auto frame = *reinterpret_cast<const uint32_t*>(action + BattleFrameOffset);
		if (action != state.action || frame < state.frame)
		{
			TraceDummyEnd("combat_context_changed", frame);
			state = {};
			state.action = action;
		}

		const auto team = GetDummyTeam();
		const auto fighter = GetActiveDummy(team);
		if (!fighter || *reinterpret_cast<const float*>(fighter + 0x1550) <= 0.0f)
		{
			// Keep the outgoing fighter until the replacement becomes active.
			if (fighter && DummyOnIncoming.IsConfigured() && CheckIfDead(fighter))
				state.fighter = fighter;
			TraceDummyEnd("p2_unavailable", frame);
			state.frame = frame;
			state.recovery = DummyRecovery::None;
			state.event = DummyRecovery::None;
			state.lastInput = nullptr;
			state.trackingIncoming = false;
			return;
		}

		const auto actionFlags = *reinterpret_cast<const uint32_t*>(fighter + FighterActionFlagsOffset);
		const auto recoveryFlags = *reinterpret_cast<const uint32_t*>(fighter + HitRecoveryFlagsOffset);
		const bool entering = (actionFlags & IncomingInProgress) != 0;
		if (fighter != state.fighter)
		{
			const auto outgoing = state.fighter;
			const bool afterKO = DummyOnIncoming.IsConfigured() && entering && outgoing
				&& std::find(team.begin(), team.end(), outgoing) != team.end() && CheckIfDead(outgoing);
			TraceDummyEnd("combat_context_changed", frame);
			state = {};
			state.action = action;
			state.fighter = fighter;
			state.frame = frame;
			state.trackingIncoming = afterKO;
			state.recovery = afterKO ? DummyRecovery::Incoming
				: ReadDummyRecovery(fighter, DummyRecovery::None, DummyOnWakeup.IsConfigured());
			TrainingTeamEditor::TraceRecording("reaction tracking frame=%u fighter=%p recovery=%s",
				frame, reinterpret_cast<const void*>(fighter), RecoveryName(state.recovery));
			if (!afterKO)
				return;
			TrainingTeamEditor::TraceRecording("incoming after KO frame=%u outgoing=%p entrant=%p recovery_flags=%08X",
				frame, reinterpret_cast<const void*>(outgoing), reinterpret_cast<const void*>(fighter), recoveryFlags);
		}

		// The entry animation continues after its initial restrictions clear.
		state.trackingIncoming = state.trackingIncoming && DummyOnIncoming.IsConfigured() && entering
			&& (recoveryFlags & IncomingInitialRestrictions);
		const auto previous = state.recovery;
		const auto recovery = state.trackingIncoming ? DummyRecovery::Incoming
			: ReadDummyRecovery(fighter, previous, DummyOnWakeup.IsConfigured());
		const bool newFrame = frame != state.frame;
		state.frame = frame;
		if (newFrame)
		{
			state.lastInput = nullptr;
			state.lastMoveInput.reset();
		}

		if (newFrame && state.incomingPlaybackAction)
		{
			const auto fighterAction = *reinterpret_cast<const uint32_t*>(fighter + FighterActionOffset);
			if (fighterAction != *state.incomingPlaybackAction || !entering)
			{
				TrainingTeamEditor::TraceRecording(
					"incoming action observed frame=%u action=%u from=%u airborne=%d entering=%d recovery=%s",
					frame, fighterAction, *state.incomingPlaybackAction, (actionFlags & FighterAirborne) != 0,
					entering, RecoveryName(recovery));
				state.incomingPlaybackAction.reset();
			}
		}
		if (newFrame && state.chordObservation)
		{
			const auto first = *state.chordObservation;
			const auto fighterAction = *reinterpret_cast<const uint32_t*>(fighter + FighterActionOffset);
			const auto meter = *reinterpret_cast<const float*>(action + P2MeterOffset);
			if (fighterAction != first.action || meter < first.meter || frame - first.frame >= ChordObservationFrames)
			{
				TrainingTeamEditor::TraceRecording(
					"p2 chord result frame=%u elapsed=%u action_before=%u action_now=%u meter_before=%.0f meter_now=%.0f",
					frame, frame - first.frame, first.action, fighterAction, first.meter, meter);
				state.chordObservation.reset();
			}
		}

		state.recovery = recovery;
		if (recovery != previous)
		{
			const auto timer = *reinterpret_cast<const uint32_t*>(fighter + RecoveryTimerOffset);
			const auto hitFlags = *reinterpret_cast<const uint32_t*>(fighter + HitStateFlagsOffset);
			TrainingTeamEditor::TraceRecording(
				"p2 recovery frame=%u from=%s to=%s timer=%u hit_flags=%08X action_flags=%08X recovery_flags=%08X ground=%.2f block=%.2f air=%.2f",
				frame, RecoveryName(previous), RecoveryName(recovery), timer, hitFlags, actionFlags, recoveryFlags,
				*reinterpret_cast<const float*>(fighter + GroundHitstunOffset),
				*reinterpret_cast<const float*>(fighter + BlockstunOffset),
				*reinterpret_cast<const float*>(fighter + AirHitstunOffset));
		}
		if (recovery != DummyRecovery::None)
		{
			TraceDummyEnd("new_recovery", frame);
			state.event = DummyRecovery::None;
			state.lastInput = nullptr;
			state.lastMoveInput.reset();
			return;
		}

		if (previous != DummyRecovery::None)
		{
			state.event = previous;
			state.reaction = ReactionSettings(state.event);
			const auto move = ParseDummyMove(ReactionMoveInput(state.reaction));
			state.moveSequence = move.value_or(DummyMoveSequence{});
			state.chordSent = false;
			state.recoveryFrame = frame;
			state.playbackFrame = 0;
			TrainingTeamEditor::TraceRecording("reaction scheduled event=%s slot=%d recovery_frame=%u delay=%d move=%s",
				RecoveryName(state.event), state.reaction.slot, frame, state.reaction.delay, ReactionMoveInput(state.reaction));
		}

		if (state.event == DummyRecovery::None)
			return;
		const auto& configured = ReactionSettings(state.event);
		const bool isMove = configured.move != NoDummyMove;
		const bool available = isMove ? dummyControllerInputHookInstalled && state.moveSequence.length > 0
			: HasDummyRecording(configured.slot);
		if (!(configured == state.reaction) || !available)
		{
			const char* reason = isMove ? "move_unavailable" : configured.slot ? "recording_unavailable" : "disabled";
			TraceDummyEnd(configured == state.reaction ? reason : "configuration_changed", frame);
			state.event = DummyRecovery::None;
			state.lastInput = nullptr;
			state.lastMoveInput.reset();
			return;
		}

		if (state.lastMoveInput)
		{
			presetP2Buttons = state.lastMoveInput;
			return;
		}
		if (state.lastInput)
		{
			ApplyRecordingFrame(p2Input, state.lastInput, playbackP2Buttons);
			return;
		}
		if (frame - state.recoveryFrame < static_cast<uint32_t>(configured.delay)
			|| (!newFrame && previous == DummyRecovery::None))
			return;
		const int length = isMove ? state.moveSequence.length : DummyRecordings[configured.slot - 1].length;
		if (state.playbackFrame >= length)
		{
			TraceDummyEnd("completed", frame);
			state.event = DummyRecovery::None;
			return;
		}
		if (state.playbackFrame == 0)
		{
			TrainingTeamEditor::TraceRecording(
				"reaction playback started event=%s slot=%d frame=%u elapsed=%u length=%d move=%s",
				RecoveryName(state.event), configured.slot, frame, frame - state.recoveryFrame, length,
				ReactionMoveInput(state.reaction));
			if (state.event == DummyRecovery::Incoming)
			{
				state.incomingPlaybackAction = *reinterpret_cast<const uint32_t*>(fighter + FighterActionOffset);
				TrainingTeamEditor::TraceRecording(
					"incoming playback context frame=%u action=%u airborne=%d entering=%d",
					frame, *state.incomingPlaybackAction, (actionFlags & FighterAirborne) != 0, entering);
			}
		}
		if (isMove)
		{
			state.lastMoveInput = state.moveSequence.frames[state.playbackFrame++];
			presetP2Buttons = state.lastMoveInput;
			const auto buttons = *state.lastMoveInput & MoveButtonMask;
			if (!state.chordSent && (buttons & (buttons - 1)))
			{
				state.chordSent = true;
				const auto fighterAction = *reinterpret_cast<const uint32_t*>(fighter + FighterActionOffset);
				const auto meter = *reinterpret_cast<const float*>(action + P2MeterOffset);
				state.chordObservation = DummyChordObservation{ frame, fighterAction, meter };
				TrainingTeamEditor::TraceRecording("p2 chord frame=%u move=%s buttons=%03X action=%u meter=%.0f",
					frame, ReactionMoveInput(state.reaction), buttons, fighterAction, meter);
			}
			return;
		}
		state.lastInput = DummyRecordings[configured.slot - 1].frames[state.playbackFrame++];
		ApplyRecordingFrame(p2Input, state.lastInput, playbackP2Buttons);
	}
}

bool HasDummyRecording(int slot)
{
	if (slot < 1 || slot > static_cast<int>(std::size(DummyRecordings)))
		return false;
	const auto& recording = DummyRecordings[slot - 1];
	return recording.available && recording.length > 0 && recording.length <= ReplayLength;
}

const char* DummyMoveLabel(int move)
{
	if (move < 0 || move >= static_cast<int>(std::size(DummyMoveGrid)))
		return "";
	return DummyMoveGrid[move];
}

bool IsDummyMoveValid(const DummyReaction& reaction)
{
	return ParseDummyMove(ReactionMoveInput(reaction)).has_value();
}

bool IsDummyMoveNotationValid(const char* notation)
{
	return ParseDummyMove(notation).has_value();
}

bool HasDummyControllerInputHook()
{
	return dummyControllerInputHookInstalled;
}

bool IsDummyControllerInputCallSupported()
{
	const auto call = _addr(DummyFightInputCall);
	int32_t displacement;
	memcpy(&displacement, reinterpret_cast<const void*>(call + 1), sizeof(displacement));
	return *reinterpret_cast<const uint8_t*>(call) == 0xe8
		&& call + 5 + displacement == _addr(FightInputConversionFunction);
}

void SetDummyControllerInputHookInstalled()
{
	dummyControllerInputHookInstalled = true;
}

bool StartDummyControllerRecording()
{
	if (!dummyControllerInputHookInstalled || recording || recordingP1 || recordingP2
		|| replaying || replayingP1 || replayingP2 || RecordingSlot < 1 || RecordingSlot > 5)
		return false;
	const auto action = TrainingTeamEditor::GetFightingAction();
	const int controller = GetP1Controller();
	if (!action || controller < 0 || controller >= XUSER_MAX_COUNT)
	{
		TrainingTeamEditor::TraceRecording("dummy controller capture unavailable fighting=%d p1_port=%d",
			action != 0, controller);
		return false;
	}
	dummyControllerCapture.action = action;
	dummyControllerCapture.slot = RecordingSlot;
	dummyControllerCapture.length = 0;
	dummyControllerCapture.lastFrame.reset();
	dummyControllerCapture.seenNeutral = false;
	dummyControllerCapture.loggedDelivery = false;
	dummyCaptureGameFocused.store(false, std::memory_order_relaxed);
	recordingP2 = true;
	TrainingTeamEditor::TraceRecording("dummy controller capture armed slot=%d p1_port=%d", RecordingSlot, controller);
	return true;
}

bool IsDummyControllerRecording()
{
	return dummyControllerCapture.action != 0;
}

void StopDummyControllerRecording()
{
	FinishDummyControllerCapture(true, "stopped");
}

void SetDummyCaptureGameFocus(bool focused)
{
	if (dummyCaptureGameFocused.exchange(focused, std::memory_order_relaxed) && !focused)
		clearTrainingInputDelay.store(true, std::memory_order_relaxed);
}

int GetTrainingInputDelay()
{
	return trainingInputDelay.load(std::memory_order_relaxed);
}

void SetTrainingInputDelay(int frames)
{
	const int delay = std::clamp(frames, 0, MaxTrainingInputDelay);
	if (trainingInputDelay.exchange(delay, std::memory_order_relaxed) != delay)
		clearTrainingInputDelay.store(true, std::memory_order_relaxed);
}

void FinishManualRecording(int p1Index, int& p1Length, int p2Index, int& p2Length)
{
	if (recordingP1)
		p1Length = p1Index;
	if (recordingP2)
		p2Length = p2Index;
	recordingP1 = false;
	recordingP2 = false;
}

uint32_t ConvertDummyFightInput(int player, uint32_t buttons, int alternateControls)
{
	{
		const std::lock_guard lock(RecordingMutex);
		if (liveDummyButtons && player == 0)
		{
			clearTrainingInputDelay.store(true, std::memory_order_relaxed);
			return 0;
		}
		if (liveDummyButtons && player == 1)
		{
			buttons = *liveDummyButtons;
			if (buttons && !dummyControllerCapture.loggedDelivery)
			{
				dummyControllerCapture.loggedDelivery = true;
				TrainingTeamEditor::TraceRecording("dummy controller input delivered to p2 slot=%d", dummyControllerCapture.slot);
			}
		}
		else if (player == 1 && presetP2Buttons)
		{
			const auto flags = *reinterpret_cast<const uint32_t*>(dummyReaction.fighter + HitStateFlagsOffset);
			return FaceDummyInput(*presetP2Buttons, flags);
		}
		else if (player == 1 && playbackP2Buttons)
		{
			buttons = *playbackP2Buttons;
		}
		else if (player == 0 && playbackP1Buttons)
		{
			buttons = *playbackP1Buttons;
		}
		const auto input = reinterpret_cast<uint32_t (*)(int, uint32_t, int)>(_addr(FightInputConversionFunction))(
			player, buttons, alternateControls);
		return player == 0
			? DelayPlayerInput(input, !playingBackP1Input && !IsDummyControllerRecording()) : input;
	}
}

void FUN_1402b41b0(longlong param_1)
{
	((void (*)(longlong))_addr(0x1402b41b0))(param_1);
	const std::lock_guard lock(RecordingMutex);
	liveDummyButtons.reset();
	playbackP1Buttons.reset();
	playbackP2Buttons.reset();
	presetP2Buttons.reset();
	const int traceSlot = RecordingSlot >= 1 && RecordingSlot <= 5 ? RecordingSlot : 1;
	const auto input = reinterpret_cast<uint8_t*>(param_1);
	const auto recordingPlayers = recording ? 3u : PlayerMask(recordingP1, recordingP2);
	const auto playbackPlayers = replaying ? 3u : PlayerMask(replayingP1, replayingP2);
	playingBackP1Input = (playbackPlayers & 1u) != 0;
	static unsigned lastPlaybackPlayers = 0;
	static int lastPlaybackSlot = 0;
	if (playbackPlayers != lastPlaybackPlayers || (playbackPlayers && traceSlot != lastPlaybackSlot))
	{
		const auto& positions = RecordingPositions[traceSlot - 1];
		TrainingTeamEditor::TraceRecording("manual playback slot=%d players=%u previous=%u p1_index=%d p2_index=%d",
			traceSlot, playbackPlayers, lastPlaybackPlayers, positions.p1, positions.p2);
		lastPlaybackPlayers = playbackPlayers;
		lastPlaybackSlot = traceSlot;
	}
	static uintptr_t lastInputRef = 0;
	if (lastInputRef != static_cast<uintptr_t>(param_1))
	{
		lastInputRef = static_cast<uintptr_t>(param_1);
		TrainingTeamEditor::TraceRecording("game input hook context=%p cached_context=%p",
			input, reinterpret_cast<const void*>(inputRef));
	}
	inputRef = static_cast<uintptr_t>(param_1);
	TraceRecordingInput(traceSlot, recordingPlayers, input);
	if (IsDummyControllerRecording())
	{
		if (dummyControllerCapture.length == ReplayLength)
			FinishDummyControllerCapture(true, "frame_limit");
		else
			UpdateDummyControllerCapture(input);
		ApplyDummyReaction(input + PlayerInputStride, true);
		return;
	}
	const bool manualP2PlaybackOrRecording = recording || recordingP2 || replaying || replayingP2;
	switch (RecordingSlot)
	{

	case 2:

		if (!inputRefSet) {
			inputRefSet = true;
			inputRef = (uintptr_t)param_1;
		}

		if (inputRefSet) {
			if (recording) {
				memcpy(&replayBuffer3[recordReplayIndex2], (uint8_t*)inputRef, ReplayBufferSize);
				memcpy(&replayBuffer4[recordReplayIndex2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex2++;
				recordReplayIndex2P1++;
				recordReplayIndex2P2++;
				replayAvailable3 = true;
				if (recordReplayIndex >= ReplayLength - 1) {
					recording = false;
					recordedLength2 = recordReplayIndex2 - 1;
				}
			}
			if (recordingP1) {
				memcpy(&replayBuffer3[recordReplayIndex2P1], (uint8_t*)inputRef, ReplayBufferSize);
				recordReplayIndex2P1++;
				replayAvailable3P1 = true;
				if (recordReplayIndex2P1 >= ReplayLength - 1) {
					recordingP1 = false;
					recordedLength2P1 = recordReplayIndex2P1 - 1;
				}
			}
			if (recordingP2) {
				memcpy(&replayBuffer4[recordReplayIndex2P2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex2P2++;
				replayAvailable3P2 = true;
				if (recordReplayIndex2P2 >= ReplayLength - 1) {
					recordingP2 = false;
					recordedLength2P2 = recordReplayIndex2P2 - 1;
				}
			}
			if (replaying) {
				ApplyRecordingFrame(input, replayBuffer3[recordReplayIndex2], playbackP1Buttons);
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer4[recordReplayIndex2], playbackP2Buttons);
				recordReplayIndex2P1++;
				recordReplayIndex2P2++;
				if (recordReplayIndex2 >= recordedLength2) {
					replaying = false;
				}
				if (recordReplayIndex2P1 >= recordedLength2) {
					replayingP1 = false;
				}
				if (recordReplayIndex2P2 >= recordedLength2) {
					replayingP2 = false;
				}
			}
			if (replayingP1) {
				ApplyRecordingFrame(input, replayBuffer3[recordReplayIndex2P1], playbackP1Buttons);
				recordReplayIndex2P1++;
				if (recordReplayIndex2P1 >= recordedLength2P1) {
					replayingP1 = false;
				}
			}
			if (replayingP2) {
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer4[recordReplayIndex2P2], playbackP2Buttons);
				recordReplayIndex2P2++;
				if (recordReplayIndex2P2 >= recordedLength2P2) {
					replayingP2 = false;
				}
			}

		}

		break;

	case 3:

		if (!inputRefSet) {
			inputRefSet = true;
			inputRef = (uintptr_t)param_1;
		}

		if (inputRefSet) {
			if (recording) {
				memcpy(&replayBuffer5[recordReplayIndex3], (uint8_t*)inputRef, ReplayBufferSize);
				memcpy(&replayBuffer6[recordReplayIndex3], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex3++;
				recordReplayIndex3P1++;
				recordReplayIndex3P2++;
				replayAvailable3 = true;
				if (recordReplayIndex >= ReplayLength - 1) {
					recording = false;
					recordedLength3 = recordReplayIndex3 - 1;
				}
			}
			if (recordingP1) {
				memcpy(&replayBuffer5[recordReplayIndex3P1], (uint8_t*)inputRef, ReplayBufferSize);
				recordReplayIndex3P1++;
				replayAvailable3P1 = true;
				if (recordReplayIndex3P1 >= ReplayLength - 1) {
					recordingP1 = false;
					recordedLength3P1 = recordReplayIndex3P1 - 1;
				}
			}
			if (recordingP2) {
				memcpy(&replayBuffer6[recordReplayIndex3P2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex3P2++;
				replayAvailable3P2 = true;
				if (recordReplayIndex3P2 >= ReplayLength - 1) {
					recordingP2 = false;
					recordedLength3P2 = recordReplayIndex3P2 - 1;
				}
			}
			if (replaying) {
				ApplyRecordingFrame(input, replayBuffer5[recordReplayIndex3], playbackP1Buttons);
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer6[recordReplayIndex3], playbackP2Buttons);
				recordReplayIndex3P1++;
				recordReplayIndex3P2++;
				if (recordReplayIndex3 >= recordedLength3) {
					replaying = false;
				}
				if (recordReplayIndex3P1 >= recordedLength3) {
					replayingP1 = false;
				}
				if (recordReplayIndex3P2 >= recordedLength3) {
					replayingP2 = false;
				}
			}
			if (replayingP1) {
				ApplyRecordingFrame(input, replayBuffer5[recordReplayIndex3P1], playbackP1Buttons);
				recordReplayIndex3P1++;
				if (recordReplayIndex3P1 >= recordedLength3P1) {
					replayingP1 = false;
				}
			}
			if (replayingP2) {
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer6[recordReplayIndex3P2], playbackP2Buttons);
				recordReplayIndex3P2++;
				if (recordReplayIndex3P2 >= recordedLength3P2) {
					replayingP2 = false;
				}
			}

		}

		break;

	case 4:

		if (!inputRefSet) {
			inputRefSet = true;
			inputRef = (uintptr_t)param_1;
		}

		if (inputRefSet) {
			if (recording) {
				memcpy(&replayBuffer7[recordReplayIndex4], (uint8_t*)inputRef, ReplayBufferSize);
				memcpy(&replayBuffer8[recordReplayIndex4], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex4++;
				recordReplayIndex4P1++;
				recordReplayIndex4P2++;
				replayAvailable4 = true;
				if (recordReplayIndex >= ReplayLength - 1) {
					recording = false;
					recordedLength4 = recordReplayIndex4 - 1;
				}
			}
			if (recordingP1) {
				memcpy(&replayBuffer7[recordReplayIndex4P1], (uint8_t*)inputRef, ReplayBufferSize);
				recordReplayIndex4P1++;
				replayAvailable4P1 = true;
				if (recordReplayIndex4P1 >= ReplayLength - 1) {
					recordingP1 = false;
					recordedLength4P1 = recordReplayIndex4P1 - 1;
				}
			}
			if (recordingP2) {
				memcpy(&replayBuffer8[recordReplayIndex4P2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex4P2++;
				replayAvailable4P2 = true;
				if (recordReplayIndex4P2 >= ReplayLength - 1) {
					recordingP2 = false;
					recordedLength4P2 = recordReplayIndex4P2 - 1;
				}
			}
			if (replaying) {
				ApplyRecordingFrame(input, replayBuffer7[recordReplayIndex4], playbackP1Buttons);
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer8[recordReplayIndex4], playbackP2Buttons);
				recordReplayIndex4P1++;
				recordReplayIndex4P2++;
				if (recordReplayIndex4 >= recordedLength4) {
					replaying = false;
				}
				if (recordReplayIndex4P1 >= recordedLength4) {
					replayingP1 = false;
				}
				if (recordReplayIndex4P2 >= recordedLength4) {
					replayingP2 = false;
				}
			}
			if (replayingP1) {
				ApplyRecordingFrame(input, replayBuffer7[recordReplayIndex4P1], playbackP1Buttons);
				recordReplayIndex4P1++;
				if (recordReplayIndex4P1 >= recordedLength4P1) {
					replayingP1 = false;
				}
			}
			if (replayingP2) {
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer8[recordReplayIndex4P2], playbackP2Buttons);
				recordReplayIndex4P2++;
				if (recordReplayIndex4P2 >= recordedLength4P2) {
					replayingP2 = false;
				}
			}

		}

		break;

	case 5:

		if (!inputRefSet) {
			inputRefSet = true;
			inputRef = (uintptr_t)param_1;
		}

		if (inputRefSet) {
			if (recording) {
				memcpy(&replayBuffer9[recordReplayIndex5], (uint8_t*)inputRef, ReplayBufferSize);
				memcpy(&replayBuffer10[recordReplayIndex5], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex5++;
				recordReplayIndex5P1++;
				recordReplayIndex5P2++;
				replayAvailable5 = true;
				if (recordReplayIndex >= ReplayLength - 1) {
					recording = false;
					recordedLength5 = recordReplayIndex5 - 1;
				}
			}
			if (recordingP1) {
				memcpy(&replayBuffer9[recordReplayIndex5P1], (uint8_t*)inputRef, ReplayBufferSize);
				recordReplayIndex5P1++;
				replayAvailable5P1 = true;
				if (recordReplayIndex5P1 >= ReplayLength - 1) {
					recordingP1 = false;
					recordedLength5P1 = recordReplayIndex5P1 - 1;
				}
			}
			if (recordingP2) {
				memcpy(&replayBuffer10[recordReplayIndex5P2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex5P2++;
				replayAvailable5P2 = true;
				if (recordReplayIndex5P2 >= ReplayLength - 1) {
					recordingP2 = false;
					recordedLength5P2 = recordReplayIndex5P2 - 1;
				}
			}
			if (replaying) {
				ApplyRecordingFrame(input, replayBuffer9[recordReplayIndex5], playbackP1Buttons);
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer10[recordReplayIndex5], playbackP2Buttons);
				//recordReplayIndex5++;
				recordReplayIndex5P1++;
				recordReplayIndex5P2++;
				if (recordReplayIndex5 >= recordedLength5) {
					replaying = false;
				}
				if (recordReplayIndex5P1 >= recordedLength5) {
					replayingP1 = false;
				}
				if (recordReplayIndex5P2 >= recordedLength5) {
					replayingP2 = false;
				}
			}
			if (replayingP1) {
				ApplyRecordingFrame(input, replayBuffer9[recordReplayIndex5P1], playbackP1Buttons);
				//recordReplayIndex5++;
				recordReplayIndex5P1++;
				if (recordReplayIndex5P1 >= recordedLength5P1) {
					replayingP1 = false;
				}
			}
			if (replayingP2) {
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer10[recordReplayIndex5P2], playbackP2Buttons);
				//recordReplayIndex5++;
				recordReplayIndex5P2++;
				if (recordReplayIndex5P2 >= recordedLength5P2) {
					replayingP2 = false;
				}
			}

		}

		break;

	case 1:
	default:

		if (!inputRefSet) {
			inputRefSet = true;
			inputRef = (uintptr_t)param_1;
		}

		if (inputRefSet) {
			if (recording) {
				memcpy(&replayBuffer[recordReplayIndex], (uint8_t*)inputRef, ReplayBufferSize);
				memcpy(&replayBuffer2[recordReplayIndex], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndex++;
				recordReplayIndexP1++;
				recordReplayIndexP2++;
				replayAvailable = true;
				if (recordReplayIndex >= ReplayLength - 1) {
					recording = false;
					recordedLength = recordReplayIndex - 1;
				}
			}
			if (recordingP1) {
				memcpy(&replayBuffer[recordReplayIndexP1], (uint8_t*)inputRef, ReplayBufferSize);
				recordReplayIndexP1++;
				replayAvailableP1 = true;
				if (recordReplayIndexP1 >= ReplayLength - 1) {
					recordingP1 = false;
					recordedLengthP1 = recordReplayIndexP1 - 1;
				}
			}
			if (recordingP2) {
				memcpy(&replayBuffer2[recordReplayIndexP2], (uint8_t*)inputRef + 0x2c0, ReplayBufferSize);
				recordReplayIndexP2++;
				replayAvailableP2 = true;
				if (recordReplayIndexP2 >= ReplayLength - 1) {
					recordingP2 = false;
					recordedLengthP2 = recordReplayIndexP2 - 1;
				}
			}
			if (replaying) {
				ApplyRecordingFrame(input, replayBuffer[recordReplayIndex], playbackP1Buttons);
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer2[recordReplayIndex], playbackP2Buttons);
				//recordReplayIndex++;
				recordReplayIndexP1++;
				recordReplayIndexP2++;
				if (recordReplayIndex >= recordedLength) {
					replaying = false;
				}
				if (recordReplayIndexP1 >= recordedLength) {
					replayingP1 = false;
				}
				if (recordReplayIndexP2 >= recordedLength) {
					replayingP2 = false;
				}
			}
			if (replayingP1) {
				ApplyRecordingFrame(input, replayBuffer[recordReplayIndexP1], playbackP1Buttons);
				//recordReplayIndex++;
				recordReplayIndexP1++;
				if (recordReplayIndexP1 >= recordedLengthP1) {
					replayingP1 = false;
				}
			}
			if (replayingP2) {
				ApplyRecordingFrame(input + PlayerInputStride, replayBuffer2[recordReplayIndexP2], playbackP2Buttons);
				//recordReplayIndex++;
				recordReplayIndexP2++;
				if (recordReplayIndexP2 >= recordedLengthP2) {
					replayingP2 = false;
				}
			}

		}
		break;
	}

	ApplyDummyReaction(input + PlayerInputStride, manualP2PlaybackOrRecording);
}
