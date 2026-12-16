#include "Touhou19.h"

#include <TlHelp32.h>

#include "../Log.h"

namespace Touhou19
{

namespace
{

struct MemoryOffsets
{
	uintptr_t character;
	uintptr_t difficulty;
	uintptr_t stage;
	uintptr_t gameScreen;
	uintptr_t score;
	uintptr_t p1Lives;
	uintptr_t p2Lives;
	uintptr_t p1Wins;
	uintptr_t p2Wins;
	uintptr_t p2Character;
	uintptr_t pvpTimerStart;
	uintptr_t menuPointer;
	uintptr_t p1Bombs;
	uintptr_t p2Bombs;
};

constexpr MemoryOffsets offsetsV100a{
	0x0020791C, 0x00207A90, 0x002082C0, 0x00208C8C,
	0x00207910, 0x00207960,
	0x00207A20, 0x002079C8, 0x00207A88, 0x002079DC,
	0,
	0x001AE628, // MainMenu object pointer, same layout as v1.10c
	0x00207974, 0x00207A34
};

constexpr MemoryOffsets offsetsV110c{
	0x0022B0CC, 0x0022B250, 0x0022BA80, 0x0022C44C,
	0x0022B0C0, 0x0022B114,
	0x0022B1DC, 0x0022B17C, 0x0022B244, 0x0022B194,
	0x0022BB1C,
	0x001D1C18,
	0x0022B128, 0x0022B1F0
};

uintptr_t findModuleBase(DWORD processId)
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
			if (_wcsicmp(moduleEntry.szModule, L"th19.exe") == 0)
			{
				baseAddress = reinterpret_cast<uintptr_t>(moduleEntry.modBaseAddr);
				break;
			}
		} while (Module32NextW(snapshot, &moduleEntry));
	}

	CloseHandle(snapshot);
	return baseAddress;
}

const char* getCharacterIcon(int character)
{
	static const char* const characterIcons[19] = {
		"th19reimu", "th19marisa", "th19sanae", "th19ran", "th19aunn",
		"th19nazrin", "th19seiran", "th19rin", "th19tsukasa", "th19mamizou",
		"th19yachie", "th19saki", "th19yuuma", "th19suika", "th19biten",
		"th19enoko", "th19chiyari", "th19hisami", "th19zanmu"
	};
	if (character < 0 || character >= 19)
	{
		return nullptr;
	}
	return characterIcons[character];
}

MemoryOffsets const* getOffsets(uint32_t timestamp)
{
	switch (timestamp)
	{
	case 0x64C47C44: return &offsetsV100a;
	case 0x668BAC2A: return &offsetsV110c;
	default: return nullptr;
	}
}

}

Touhou19::Touhou19(PROCESSENTRY32W const& pe32) : TouhouMainGameBase(pe32)
{
	moduleBase = findModuleBase(pe32.th32ProcessID);
	if (moduleBase == 0)
	{
		logSystem->print(Log::LOG_WARNING, "Could not find the th19.exe module base. Touhou 19 memory data will be unavailable.");
		return;
	}

	uint32_t peHeaderOffset = 0;
	if (!readMemory(0x3C, &peHeaderOffset, sizeof(peHeaderOffset))
		|| peHeaderOffset > 0x100000
		|| !readMemory(static_cast<uintptr_t>(peHeaderOffset) + 8, &executableTimestamp, sizeof(executableTimestamp)))
	{
		logSystem->print(Log::LOG_WARNING, "Could not identify the Touhou 19 executable version. Memory data will be unavailable.");
		memoryReadFailureLogged = true;
		return;
	}

	if (getOffsets(executableTimestamp) == nullptr)
	{
		logSystem->print(Log::LOG_WARNING, "Touhou 19 memory data supports v1.00a and v1.10c only.");
		memoryReadFailureLogged = true;
	}
}

bool Touhou19::readMemory(uintptr_t offset, void* buffer, size_t size) const
{
	if (moduleBase == 0)
	{
		return false;
	}

	return readAbsoluteMemory(moduleBase + offset, buffer, size);
}

bool Touhou19::readAbsoluteMemory(uintptr_t address, void* buffer, size_t size) const
{
	if (processHandle == nullptr)
	{
		return false;
	}

	SIZE_T bytesRead = 0;
	LPCVOID memoryAddress = reinterpret_cast<LPCVOID>(address);
	return ReadProcessMemory(processHandle, memoryAddress, buffer, size, &bytesRead) && bytesRead == size;
}

bool Touhou19::readInt(uintptr_t offset, int& value) const
{
	return readMemory(offset, &value, sizeof(value));
}

void Touhou19::readDataFromGameProcess()
{
	MemoryOffsets const* offsets = getOffsets(executableTimestamp);
	if (offsets == nullptr)
	{
		return;
	}

	int newCharacter = 0;
	int newDifficulty = 0;
	int newStage = 0;
	int newGameScreen = 0;
	int newScore = 0;
	int newPvpTimerStart = 0;
	int newMenuScreen = 1;
	int newMusicRoomTrack = 0;
	bool menuRead = false;
	PlayerData newP1;
	PlayerData newP2;

	if (!readInt(offsets->character, newCharacter)
		|| !readInt(offsets->difficulty, newDifficulty)
		|| !readInt(offsets->stage, newStage)
		|| !readInt(offsets->gameScreen, newGameScreen)
		|| !readInt(offsets->score, newScore)
		|| !readInt(offsets->p1Lives, newP1.lives)
		|| !readInt(offsets->p2Lives, newP2.lives)
		|| !readInt(offsets->p1Bombs, newP1.bombs)
		|| !readInt(offsets->p2Bombs, newP2.bombs)
		|| !readInt(offsets->p1Wins, newP1.wins)
		|| !readInt(offsets->p2Wins, newP2.wins)
		|| !readInt(offsets->p2Character, newP2.character)
		|| (offsets->pvpTimerStart != 0 && !readInt(offsets->pvpTimerStart, newPvpTimerStart)))
	{
		if (!memoryReadFailureLogged)
		{
			logSystem->print(Log::LOG_WARNING, "Could not read Touhou 19 memory data. Check the game version and run TouhouRPC with permission to read the game.");
			memoryReadFailureLogged = true;
		}
		return;
	}

	if (newCharacter < 0 || newCharacter >= 19)
	{
		if (!memoryReadFailureLogged)
		{
			logSystem->print(Log::LOG_WARNING, "Touhou 19 returned an unsupported player character value.");
			memoryReadFailureLogged = true;
		}
		return;
	}

	if (offsets->menuPointer != 0)
	{
		uint32_t menuObject = 0;
		if (readMemory(offsets->menuPointer, &menuObject, sizeof(menuObject))
			&& menuObject != 0
			&& readAbsoluteMemory(menuObject + 0x18, &newMenuScreen, sizeof(newMenuScreen))
			&& readAbsoluteMemory(menuObject + 0x2c, &newMusicRoomTrack, sizeof(newMusicRoomTrack)))
		{
			menuRead = true;
		}
	}
	menuScreen = menuRead ? newMenuScreen : 1;
	musicRoomTrack = menuRead ? newMusicRoomTrack : 0;

	p1.character = newCharacter;
	p2.character = newP2.character;
	// The game uses -1 when a side has no lives left.
	p1.lives = newP1.lives < 0 ? 0 : newP1.lives;
	p2.lives = newP2.lives < 0 ? 0 : newP2.lives;
	p1.bombs = newP1.bombs < 0 ? 0 : newP1.bombs;
	p2.bombs = newP2.bombs < 0 ? 0 : newP2.bombs;
	p1.wins = newP1.wins;
	p2.wins = newP2.wins;
	gameScreen = newGameScreen;
	difficultyValue = newDifficulty;
	score = newScore;
	stage = newStage;
	// Versus sets a round timer; story mode leaves it at zero.
	// v1.00a has no known timer offset, so it keeps the old stage check.
	bool isMatch = offsets->pvpTimerStart != 0 ? newPvpTimerStart > 0 : stage == 0;
	gameMode = isMatch ? GameMode::Match : GameMode::Story;
	// A versus match ends when a player gets two round wins.
	matchOver = isMatch && (newP1.wins >= 2 || newP2.wins >= 2);

	state.score = score;
	state.lives = p1.lives;
	state.bombs = p1.bombs;
	if (gameMode == GameMode::Match)
	{
		state.difficulty = Difficulty::NoDifficultySettings;
	}
	else
	{
		switch (difficultyValue)
		{
		case 0: state.difficulty = Difficulty::Easy; break;
		case 1: state.difficulty = Difficulty::Normal; break;
		case 2: state.difficulty = Difficulty::Hard; break;
		case 3: state.difficulty = Difficulty::Lunatic; break;
		default: state.difficulty = Difficulty::NoDifficultySettings; break;
		}
	}
	state.stageState = StageState::Stage;
	state.mainMenuState = MainMenuState::TitleScreen;
	switch (p1.character)
	{
	case 0: state.character = Character::Reimu; break;
	case 1: state.character = Character::Marisa; break;
	case 2: state.character = Character::Sanae; break;
	case 3: state.character = Character::Ran; break;
	case 4: state.character = Character::Aunn; break;
	case 5: state.character = Character::Nazrin; break;
	case 6: state.character = Character::Seiran; break;
	case 7: state.character = Character::Rin; break;
	case 8: state.character = Character::Tsukasa; break;
	case 9: state.character = Character::Mamizou; break;
	case 10: state.character = Character::Yachie; break;
	case 11: state.character = Character::Saki; break;
	case 12: state.character = Character::Yuuma; break;
	case 13: state.character = Character::Suika; break;
	case 14: state.character = Character::Biten; break;
	case 15: state.character = Character::Enoko; break;
	case 16: state.character = Character::Chiyari; break;
	case 17: state.character = Character::Hisami; break;
	case 18: state.character = Character::Zanmu; break;
	}

	switch (gameScreen)
	{
	case 7:
		// The game over screen keeps game screen 7. In story mode, the
		// player is out of lives when the game over screen is shown.
		if (gameMode == GameMode::Story && p1.lives == 0)
		{
			state.gameState = GameState::GameOver;
		}
		else
		{
			state.gameState = GameState::Playing;
		}
		break;
	case 15: state.gameState = GameState::StaffRoll; break;
	default:
	{
		state.gameState = GameState::MainMenu;
		if (menuRead)
		{
			switch (menuScreen)
			{
			case 3: state.mainMenuState = MainMenuState::Options; break;
			case 17: state.mainMenuState = MainMenuState::MusicRoom; break;
			case 22: state.mainMenuState = MainMenuState::Achievements; break;
			case 20: state.mainMenuState = MainMenuState::Manual; break;
			case 8:
			case 9:
			case 10:
			case 11: state.mainMenuState = MainMenuState::GameStart; break;
			default: state.mainMenuState = MainMenuState::TitleScreen; break;
			}
		}
		break;
	}
	}
}

bool Touhou19::stateHasChangedSinceLastCheck()
{
	bool activityChanged = !activitySnapshotInitialized
		|| previousGameMode != gameMode
		|| previousP1Character != p1.character
		|| previousP2Character != p2.character
		|| previousDifficulty != difficultyValue
		|| previousGameScreen != gameScreen
		|| previousP1Lives != p1.lives
		|| previousP2Lives != p2.lives
		|| previousP1Bombs != p1.bombs
		|| previousP2Bombs != p2.bombs
		|| previousP1Wins != p1.wins
		|| previousP2Wins != p2.wins
		|| previousMenuScreen != menuScreen
		|| previousMusicRoomTrack != musicRoomTrack
		|| previousMatchOver != matchOver;

	previousGameMode = gameMode;
	previousP1Character = p1.character;
	previousP2Character = p2.character;
	previousDifficulty = difficultyValue;
	previousGameScreen = gameScreen;
	previousP1Lives = p1.lives;
	previousP2Lives = p2.lives;
	previousP1Bombs = p1.bombs;
	previousP2Bombs = p2.bombs;
	previousP1Wins = p1.wins;
	previousP2Wins = p2.wins;
	previousMenuScreen = menuScreen;
	previousMusicRoomTrack = musicRoomTrack;
	previousMatchOver = matchOver;
	activitySnapshotInitialized = true;

	return TouhouMainGameBase::stateHasChangedSinceLastCheck() || activityChanged;
}

void Touhou19::setGameName(std::string& name) const
{
	if (state.gameState == GameState::Playing)
	{
		if (gameMode == GameMode::Match && matchOver)
		{
			name = p1.wins > p2.wins ? "Versus - Victory" : "Versus - Defeat";
			return;
		}
		name = gameMode == GameMode::Match ? "Versus - " : "Story - ";
		name.append(getStageName());
		return;
	}

	TouhouMainGameBase::setGameName(name);
}

void Touhou19::setGameInfo(std::string& info) const
{
	if (state.gameState != GameState::Playing)
	{
		TouhouMainGameBase::setGameInfo(info);
		return;
	}

	info.append(getCharacterName(p1.character));
	if (gameMode == GameMode::Match)
	{
		info.append(" ");
		info.append(std::to_string(p1.wins));
		info.append(" - ");
		info.append(std::to_string(p2.wins));
		info.append(" ");
		info.append(getCharacterName(p2.character));
		info.append(" (");
		info.append(std::to_string(p1.lives));
		info.append("/");
		info.append(std::to_string(p1.bombs));
		info.append(" vs ");
		info.append(std::to_string(p2.lives));
		info.append("/");
		info.append(std::to_string(p2.bombs));
		info.append(")");
		return;
	}

	info.append(" (");
	info.append(std::to_string(p1.lives));
	info.append("/");
	info.append(std::to_string(p1.bombs));
	info.append(") vs ");
	info.append(getCharacterName(p2.character));
	info.append(" (");
	info.append(std::to_string(p2.lives));
	info.append("/");
	info.append(std::to_string(p2.bombs));
	info.append(")");
}

void Touhou19::setLargeImageInfo(std::string& icon, std::string& text) const
{
	TouhouMainGameBase::setLargeImageInfo(icon, text);
	if (state.gameState == GameState::Playing)
	{
		const char* characterIcon = getCharacterIcon(p1.character);
		if (characterIcon != nullptr)
		{
			icon = characterIcon;
		}
		text = "Shot: " + getCharacterName(p1.character);
	}
}


std::string Touhou19::getStageName() const
{
	if (gameMode == GameMode::Match)
	{
		if (stage >= 0)
		{
			return "Round " + std::to_string(stage + 1);
		}
		return "Round " + std::to_string(p1.wins + p2.wins + 1);
	}

	return "Stage " + std::to_string(stage);
}

std::string const& Touhou19::getBGMName() const
{
	if (musicRoomTrack < 0 || musicRoomTrack >= 22)
	{
		return notSupported;
	}

	return th19_musicNames[musicRoomTrack];
}

std::string const& Touhou19::getCharacterName(int character) const
{
	static const std::string unknownCharacter = "Unknown";
	if (character < 0 || character >= 19)
	{
		return unknownCharacter;
	}

	return th19_characterNames[character];
}

}
