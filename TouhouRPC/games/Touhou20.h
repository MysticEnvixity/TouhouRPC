#pragma once

#include "TouhouMainGameBase.h"

#include <array>
#include <cstddef>
#include <cstdint>

class Touhou20 : public TouhouMainGameBase
{
public:
	Touhou20(PROCESSENTRY32W const& pe32);

	int64_t getClientId() const override { return 1410229815122071724; }
	const char* getGameName() const override { return "Touhou 20 - Fossilized Wonders"; }
	void readDataFromGameProcess() override;
	bool stateHasChangedSinceLastCheck() override;

	std::string getMidbossName() const override;
	std::string getBossName() const override;
	std::string const& getSpellCardName() const override;
	std::string const& getBGMName() const override;
	std::string getCustomResources() const override;
	void setLargeImageInfo(std::string& icon, std::string& text) const override;

private:
	bool readMemory(uintptr_t offset, void* buffer, size_t size) const;
	bool readAbsoluteMemory(uintptr_t address, void* buffer, size_t size) const;
	bool readInt(uintptr_t offset, int& value) const;

	uintptr_t moduleBase{ 0 };
	bool memoryReadFailureLogged{ false };
	std::array<int, 4> stoneIds{};
	std::array<int, 4> previousStoneIds{};
	Character previousCharacter{ Character::Reimu };
	bool activitySnapshotInitialized{ false };
	int spellCardId{ -1 };
	int previousSpellCardId{ -1 };
	int bgmId{ 1 };
	int previousBgmId{ 1 };

	enum address : uintptr_t
	{
		CHARACTER = 0x001BA5F8,
		STONE_SLOTS = 0x001BA5FC,
		DIFFICULTY = 0x001BA7D0,
		STAGE = 0x001BA7E4,
		MENU_POINTER = 0x001C6124,
		BGM_STRING = 0x001BCC7C,
		STAGE_STATE = 0x001BA7EC,
		SPELL_CARD_ID = 0x001BA7F4,
		LIVES = 0x001BA6A8,
		BOMBS = 0x001BA6BC,
		SCORE = 0x001BA5F0,
		GAMEOVERS = 0x001BA7D8,
		GAME_MODE = 0x001C6128,
		PRACTICE_SELECT_FLAG = 0x001BA5D8,
	};
};
