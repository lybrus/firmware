#pragma once
#include "SinglePortModule.h"

/**
 * Rock-Paper-Scissors game module! 🎮
 * 
 * Send "!rps rock", "!rps paper", or "!rps scissors" to play!
 * The node will respond with its choice and the result.
 * 
 * Also supports Russian: "!rps камень", "!rps бумага", "!rps ножницы"
 * And short forms: "!rps r", "!rps p", "!rps s"
 */
class RockPaperScissorsModule : public SinglePortModule
{
  public:
    RockPaperScissorsModule() : SinglePortModule("RPS", meshtastic_PortNum_TEXT_MESSAGE_APP) {}

  protected:
    virtual ProcessMessage handleReceived(const meshtastic_MeshPacket &mp) override;

  private:
    enum Choice { ROCK = 0, PAPER = 1, SCISSORS = 2, INVALID = -1 };
    enum Result { WIN, LOSE, DRAW };

    Choice parsePlayerChoice(const char *message);
    Choice getRandomChoice();
    Result determineWinner(Choice player, Choice computer);
    void sendReply(NodeNum to, Choice playerChoice, Choice computerChoice, Result result);
    
    const char* choiceToString(Choice c);
    const char* choiceToEmoji(Choice c);
    const char* resultToString(Result r);
};

extern RockPaperScissorsModule *rockPaperScissorsModule;

