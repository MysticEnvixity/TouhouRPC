#include "Touhou20.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <TlHelp32.h>

#include "../Log.h"

namespace
{

uintptr_t findModuleBase(DWORD processId, const wchar_t* moduleName)
{
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
	if (snapshot == INVALID_HANDLE_VALUE)
	{
		return 0;
	}

	uintptr_t baseAddress = 0;
	MODULEENTRY32W moduleEntry{};
	moduleEntry.dwSize = sizeof(moduleEntry);

	if (Module32FirstW(snapshot, &moduleEntry))
	{
		do
		{
			if (_wcsicmp(moduleEntry.szModule, moduleName) == 0)
			{
				baseAddress = reinterpret_cast<uintptr_t>(moduleEntry.modBaseAddr);
				break;
			}
		} while (Module32NextW(snapshot, &moduleEntry));
	}

	CloseHandle(snapshot);
	return baseAddress;
}

}

Touhou20::Touhou20(PROCESSENTRY32W const& pe32) : TouhouMainGameBase(pe32)
{
	moduleBase = findModuleBase(pe32.th32ProcessID, L"th20.exe");
	if (moduleBase == 0)
	{
		logSystem->print(Log::LOG_WARNING, "Could not find the th20.exe module base. Touhou 20 memory data will be unavailable.");
	}
}

bool Touhou20::readMemory(uintptr_t offset, void* buffer, size_t size) const
{
	if (moduleBase == 0)
	{
		return false;
	}

	return readAbsoluteMemory(moduleBase + offset, buffer, size);
}

bool Touhou20::readAbsoluteMemory(uintptr_t address, void* buffer, size_t size) const
{
	if (processHandle == nullptr)
	{
		return false;
	}

	SIZE_T bytesRead = 0;
	LPCVOID memoryAddress = reinterpret_cast<LPCVOID>(address);
	return ReadProcessMemory(processHandle, memoryAddress, buffer, size, &bytesRead) && bytesRead == size;
}

bool Touhou20::readInt(uintptr_t offset, int& value) const
{
	return readMemory(offset, &value, sizeof(value));
}

bool Touhou20::stateHasChangedSinceLastCheck()
{
	bool activityChanged = !activitySnapshotInitialized
		|| previousCharacter != state.character
		|| previousStoneIds != stoneIds
		|| previousSpellCardId != spellCardId
		|| previousBgmId != bgmId;
	previousCharacter = state.character;
	previousStoneIds = stoneIds;
	previousSpellCardId = spellCardId;
	previousBgmId = bgmId;
	activitySnapshotInitialized = true;

	return TouhouMainGameBase::stateHasChangedSinceLastCheck() || activityChanged;
}

namespace
{

std::string getStoneName(int stoneId)
{
	switch (stoneId)
	{
	case 0: return "R1";
	case 1: return "B1";
	case 2: return "R2";
	case 3: return "B2";
	case 4: return "Y1";
	case 5: return "Y2";
	case 6: return "G1";
	case 7: return "G2";
	default: return "Stone " + std::to_string(stoneId);
	}
}

}

void Touhou20::readDataFromGameProcess()
{
	char bgmBuffer[20]{};
	DWORD menuPointer = 0;
	std::array<int, 4> newStoneIds{};
	int newDifficulty = 0;
	int newStage = 0;
	int stageState = 0;
	int newCharacter = 0;
	int newLives = 0;
	int newBombs = 0;
	int newScore = 0;
	int newGameOvers = 0;
	int newGameMode = 0;
	int newSpellCardId = -1;

	if (!readMemory(BGM_STRING - 0x08, bgmBuffer, sizeof(bgmBuffer))
		|| !readInt(DIFFICULTY, newDifficulty)
		|| !readInt(STAGE, newStage)
		|| !readMemory(MENU_POINTER, &menuPointer, sizeof(menuPointer))
		|| !readMemory(STONE_SLOTS, newStoneIds.data(), sizeof(newStoneIds))
		|| !readInt(STAGE_STATE, stageState)
		|| !readInt(CHARACTER, newCharacter)
		|| !readInt(LIVES, newLives)
		|| !readInt(BOMBS, newBombs)
		|| !readInt(SCORE, newScore)
		|| !readInt(GAMEOVERS, newGameOvers)
		|| !readInt(GAME_MODE, newGameMode)
		|| !readInt(SPELL_CARD_ID, newSpellCardId))
	{
		if (!memoryReadFailureLogged)
		{
			logSystem->print(Log::LOG_WARNING, "Could not read Touhou 20 v1.00a memory data. Check the game version and run TouhouRPC with permission to read the game.");
			memoryReadFailureLogged = true;
		}
		return;
	}

	int menuDisplayState = -1;
	if (menuPointer != 0
		&& !readAbsoluteMemory(static_cast<uintptr_t>(menuPointer) + 0x18, &menuDisplayState, sizeof(menuDisplayState)))
	{
		if (!memoryReadFailureLogged)
		{
			logSystem->print(Log::LOG_WARNING, "Could not read the Touhou 20 menu state.");
			memoryReadFailureLogged = true;
		}
		return;
	}

	int practiceFlag = 0;
	if ((menuDisplayState == 5 || menuDisplayState == 6 || menuDisplayState == 7)
		&& !readInt(PRACTICE_SELECT_FLAG, practiceFlag))
	{
		if (!memoryReadFailureLogged)
		{
			logSystem->print(Log::LOG_WARNING, "Could not read the Touhou 20 practice mode flag.");
			memoryReadFailureLogged = true;
		}
		return;
	}

	memoryReadFailureLogged = false;
	stage = newStage;
	difficulty = newDifficulty;
	character = newCharacter;
	stoneIds = newStoneIds;
	spellCardId = newSpellCardId;
	state.gameState = GameState::Playing;
	state.stageState = StageState::Stage;

	std::string bgm(bgmBuffer, std::find(bgmBuffer, bgmBuffer + sizeof(bgmBuffer), '\0'));
	int newBgmId = 1;
	size_t bgmIdStart = bgm.empty() || bgm[0] != 'b' ? 5 : 9;
	if (bgm.size() > bgmIdStart + 1)
	{
		char bgmIdString[3]{ bgm[bgmIdStart], bgm[bgmIdStart + 1], '\0' };
		char* end = nullptr;
		long parsedBgmId = std::strtol(bgmIdString, &end, 10);
		if (end != bgmIdString && *end == '\0')
		{
			newBgmId = static_cast<int>(parsedBgmId);
		}
	}
	bgmId = newBgmId;

	switch (difficulty)
	{
	default:
	case 0: state.difficulty = Difficulty::Easy; break;
	case 1: state.difficulty = Difficulty::Normal; break;
	case 2: state.difficulty = Difficulty::Hard; break;
	case 3: state.difficulty = Difficulty::Lunatic; break;
	case 4: state.difficulty = Difficulty::Extra; break;
	}

	if (menuPointer != 0)
	{
		switch (menuDisplayState)
		{
		case 5:
		case 6:
		case 7:
			state.mainMenuState = difficulty == 4
				? MainMenuState::ExtraStart
				: (practiceFlag != 0 ? MainMenuState::StagePractice : MainMenuState::GameStart);
			break;
		case 8: state.mainMenuState = MainMenuState::StagePractice; break;
		case 18:
		case 19:
		case 20: state.mainMenuState = MainMenuState::SpellPractice; break;
		case 12: state.mainMenuState = MainMenuState::Replays; break;
		case 10:
		case 11: state.mainMenuState = MainMenuState::PlayerData; break;
		case 23: state.mainMenuState = MainMenuState::Achievements; break;
		case 24: state.mainMenuState = MainMenuState::AbilityCards; break;
		case 14: state.mainMenuState = MainMenuState::MusicRoom; break;
		case 3: state.mainMenuState = MainMenuState::Options; break;
		case 17: state.mainMenuState = MainMenuState::Manual; break;
		default: state.mainMenuState = MainMenuState::TitleScreen; break;
		}
		state.gameState = GameState::MainMenu;
	}
	else
	{
		switch (newBgmId)
		{
		case 0:
		case 1:
			state.mainMenuState = MainMenuState::TitleScreen;
			state.gameState = GameState::MainMenu;
			break;
		case 15: state.gameState = GameState::Ending; break;
		case 16: state.gameState = GameState::StaffRoll; break;
		}
	}

	if (bgm == "th128_08.wav")
	{
		state.gameState = GameState::GameOver;
	}

	if (stageState == 43)
	{
		state.stageState = StageState::Boss;
	}

	switch (character)
	{
	default:
	case 0: state.character = Character::Reimu; break;
	case 1: state.character = Character::Marisa; break;
	}

	state.lives = newLives;
	state.bombs = newBombs;
	state.score = newScore;
	state.gameOvers = newGameOvers;

	switch (newGameMode)
	{
	case 2: state.gameState = GameState::WatchingReplay; break;
	case 3: state.gameState = GameState::StaffRoll; break;
	case 4: state.gameState = GameState::StagePractice; break;
	case 5: state.gameState = GameState::SpellPractice; break;
	}

	if (state.gameState == GameState::Playing)
	{
		state.gameState = GameState::Playing_CustomResources;
	}
}

std::string Touhou20::getMidbossName() const
{
	switch (stage)
	{
	case 1: return "Ubame Chirizuka";
	case 2: return "Chimi Houjuu";
	case 3: return "Nareko Michigami";
	case 4: return "Giant Wonder Stone";
	case 5: return "Giant Rainbow Wonder Stone";
	case 6:
	case 7: return "Yuiman Asama";
	default: return "";
	}
}

std::string Touhou20::getBossName() const
{
	switch (stage)
	{
	case 1: return "Ubame Chirizuka";
	case 2: return "Chimi Houjuu";
	case 3: return "Nareko Michigami";
	case 4: return "Yuiman Asama";
	case 5: return "Watatsuki no Toyohime";
	case 6: return "Ariya Iwanaga";
	case 7: return "Nina Watari";
	default: return "";
	}
}

std::string const& Touhou20::getSpellCardName() const
{
	static const std::map<int, std::string> spellNames{
		{ 0, "Dust Sign \"Cosmic Dust\"" },
		{ 2, "Dust Sign \"Space Dust\"" },
		{ 4, "Dust Sign \"Karabitsu Upheaval\"" },
		{ 6, "Dust Sign \"Great Karabitsu Upheaval\"" },
		{ 8, "Dust Sign \"Dwelling of Dust\"" },
		{ 12, "Bewitching Sign \"Qi of an Unruly Swamp\"" },
		{ 14, "Bewitching Sign \"Qi of an Abusive Swamp\"" },
		{ 16, "Bewitching Sign \"Qi of a Restless Forest\"" },
		{ 18, "Bewitching Sign \"Qi of a Suffocating Forest\"" },
		{ 20, "Mountain Spirit Sign \"Qi of a Savage Mountain\"" },
		{ 22, "Mountain Spirit Sign \"Qi of a Furious Mountain\"" },
		{ 24, "Riddle Sign \"Pyramidal Labyrinth\"" },
		{ 26, "Riddle Sign \"Hexagonal Labyrinth\"" },
		{ 28, "Obstructing Sign \"Logical Wall\"" },
		{ 30, "Obstructing Sign \"Logical Great Wall\"" },
		{ 32, "Riddle Sign \"Ancient Trap\"" },
		{ 36, "Gold Sign \"Danmaku Pyramid\"" },
		{ 40, "Void Sign \"Streaming Doll\"" },
		{ 42, "Void Sign \"Streaming Marionette\"" },
		{ 44, "Group Sign \"Rubble Data\"" },
		{ 46, "Group Sign \"Rubble Big Data\"" },
		{ 48, "\"Beautiful Memories of Simply Hunting Deer\"" },
		{ 52, "Fiction \"Discommunication\"" },
		{ 56, "Precious Gem \"Tide-Flowing Jewel\"" },
		{ 60, "Disaster \"Landslide\"" },
		{ 62, "Disaster \"Prolonged Landslide\"" },
		{ 63, "Disaster \"Endless Landslide\"" },
		{ 64, "Precious Gem \"Tide-Ebbing Jewel\"" },
		{ 68, "\"Moon Dragon\"" },
		{ 72, "Stone God \"Pebbles Forming a Boulder\"" },
		{ 76, "Death Sign \"Eternal Winter\"" },
		{ 78, "Death Sign \"Perpetual Winter\"" },
		{ 80, "Life Sign \"Chaotic Winter\"" },
		{ 84, "\"Danmaku Fossil\"" },
		{ 88, "Land Sign \"Illusionary Reliquiae\"" },
		{ 92, "Moon Sign \"Imaginary Atop Magnificence\"" },
		{ 96, "\"Stone Goddess\"" },
		{ 98, "\"Unborn and Undying Stone Goddess\"" },
		{ 100, "Deer Sign \"Deer Genocider\"" },
		{ 101, "Snake Princess \"Snakelander\"" },
		{ 102, "\"Zoltax Communication\"" },
		{ 103, "Truth \"Tetra Mono-Eye\"" },
		{ 104, "Truth \"Old Illuminati\"" },
		{ 105, "Truth \"Chemtrail Cloud\"" },
		{ 106, "Truth \"Reptilian Intelligence\"" },
		{ 107, "Truth \"Flat Earther\"" },
		{ 108, "Truth \"Artificial Disaster\"" },
		{ 109, "Truth \"New World Order\"" },
		{ 110, "Truth \"Tartarian Rhapsody\"" },
		{ 111, "\"Chocolate River\"" },
		{ 112, "\"Great King of Angolmois\"" },
	};

	int spellNameId = spellCardId;
	if (stage == 6)
	{
		switch (spellCardId)
		{
		case 99: spellNameId = 98; break;
		}
	}

	auto spellName = spellNames.find(spellNameId);
	if (spellName == spellNames.end() && spellCardId >= 0)
	{
		spellName = spellNames.find(spellCardId - difficulty);
	}
	return spellName == spellNames.end() ? notSupported : spellName->second;
}

std::string const& Touhou20::getBGMName() const
{
	if (bgmId < 1 || bgmId >= 19)
	{
		return notSupported;
	}

	return th20_musicNames[bgmId];
}

std::string Touhou20::getCustomResources() const
{
	return std::to_string(state.lives) + "/" + std::to_string(state.bombs);
}

void Touhou20::setLargeImageInfo(std::string& icon, std::string& text) const
{
	TouhouMainGameBase::setLargeImageInfo(icon, text);
	if (text.compare(0, 6, "Shot: ") != 0)
	{
		return;
	}

	std::array<size_t, 4> slotOrder{ 0, 1, 2, 3 };
	if (state.character == Character::Marisa)
	{
		std::swap(slotOrder[2], slotOrder[3]);
	}

	text += " (";
	for (size_t i = 0; i < slotOrder.size(); ++i)
	{
		if (i != 0)
		{
			text += " ";
		}
		text += getStoneName(stoneIds[slotOrder[i]]);
	}
	text += ")";
}
