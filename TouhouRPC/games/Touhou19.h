#pragma once
#include "TouhouMainGameBase.h"

#include <cstdint>

namespace Touhou19
{
	enum class GameMode
	{
		Story,
		Match,
	};

	class Touhou19 : public TouhouMainGameBase
	{
	public:
		Touhou19(PROCESSENTRY32W const& pe32);

		int64_t getClientId() const override { return 1579204445554614365LL; }
		const char* getGameName() const override { return "Touhou 19 - Unfinished Dream of All Living Ghost"; }
		const char* getDiscordActivityName() const override { return "Touhou 19 - Unfinished Dream of All Living Ghost"; }
		void readDataFromGameProcess() override;
		bool stateHasChangedSinceLastCheck() override;

		void setGameName(std::string& name) const override;
		void setGameInfo(std::string& info) const override;
		void setLargeImageInfo(std::string& icon, std::string& text) const override;

		std::string getMidbossName() const override { return notSupported; }
		std::string getBossName() const override { return notSupported; }
		std::string getStageName() const override;
		std::string const& getBGMName() const override;
		std::string const& getCharacterName(int character) const;

	private:
		struct PlayerData
		{
			int character{ 0 };
			int lives{ 0 };
			int bombs{ 0 };
			int wins{ 0 };
		};

		bool readMemory(uintptr_t offset, void* buffer, size_t size) const;
		bool readAbsoluteMemory(uintptr_t address, void* buffer, size_t size) const;
		bool readInt(uintptr_t offset, int& value) const;

		uintptr_t moduleBase{ 0 };
		uint32_t executableTimestamp{ 0 };
		bool memoryReadFailureLogged{ false };

		GameMode gameMode{ GameMode::Story };
		int gameScreen{ 4 };
		int difficultyValue{ 0 };
		int score{ 0 };
		int menuScreen{ 1 };
		int musicRoomTrack{ 0 };
		bool matchOver{ false };
		PlayerData p1;
		PlayerData p2;

		bool activitySnapshotInitialized{ false };
		GameMode previousGameMode{ GameMode::Story };
		int previousP1Character{ 0 };
		int previousP2Character{ 0 };
		int previousDifficulty{ 0 };
		int previousGameScreen{ 4 };
		int previousP1Lives{ 0 };
		int previousP2Lives{ 0 };
		int previousP1Bombs{ 0 };
		int previousP2Bombs{ 0 };
		int previousP1Wins{ 0 };
		int previousP2Wins{ 0 };
		int previousMenuScreen{ 1 };
		int previousMusicRoomTrack{ 0 };
		bool previousMatchOver{ false };
	};
}
